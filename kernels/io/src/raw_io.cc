#include <map>
#include <pybind11/cast.h>
#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>
#include <pyerrors.h>

#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#ifdef PRINT_DEBUG_INFO
#    include <iostream>
#endif

#include "raw_io.hh"

using uproot::make_array;

uint32_t RawBinaryParser::read() {
    if ( m_cursor >= m_data_end ) throw runtime_error( "Raw event overrun" );
    return *( m_cursor++ );
}

void RawBinaryParser::read( size_t n, uint32_t* data ) {
    for ( size_t i = 0; i < n; i++ ) { data[i] = read(); }
}

void RawBinaryParser::skip() {
    if ( m_cursor >= m_data_end ) throw runtime_error( "Raw event overrun" );
    m_cursor++;
}

void RawBinaryParser::skip( size_t n ) {
    if ( size_t( m_data_end - m_cursor ) < n ) throw runtime_error( "Raw event overrun" );
    m_cursor += n;
}

void RawBinaryParser::parse_all() {
    fill_offsets();
    while ( m_cursor < m_data_end ) { read_one(); }
}

void RawBinaryParser::read_one() {
    m_buffers.clear();
    m_flag1 = 0;

    auto flag = read();

    if ( flag == RawFlag::DATA_SEPERATOR )
    {
        skip( 3 ); // header_size, data_block_number, data_block_size
        flag = read();
    }

    if ( flag != RawFlag::FULL_EVENT ) { throw runtime_error( "Invalid event header flag" ); }

    // - event header
    auto total_size  = read();
    auto header_size = read();

    auto format_version = read();
    if ( format_version != 0x3000000 )
    {
        throw runtime_error( "Invalid event format version: expecting 0x3000000 but get " +
                             to_string( format_version ) );
    }

    skip(); // source_id

    auto n_status = read();
    skip( n_status );

    auto n_spec_units = read();
    if ( n_spec_units != 10 )
    {
        throw runtime_error( "Invalid number of special units: expecting 10 but get " +
                             to_string( n_spec_units ) );
    }

    // read event header; the words are always consumed to keep the cursor in step, but
    // only kept when the header is requested as an output field
    auto evt_time        = read();
    auto evt_no          = read();
    m_run_no             = read();
    auto l1_id           = read();
    auto l1_trigger_type = read();
    auto l2_trigger_info = read();

    auto ef0 = read();
    auto ef1 = read();
    auto ef2 = read();
    auto ef3 = read();

    if ( m_emit_header )
    {
        m_evt_header_data.evt_time->push_back( evt_time );
        m_evt_header_data.evt_no->push_back( evt_no );
        m_evt_header_data.run_no->push_back( m_run_no );
        m_evt_header_data.l1_id->push_back( l1_id );
        m_evt_header_data.l1_trigger_type->push_back( l1_trigger_type );
        m_evt_header_data.l2_trigger_info->push_back( l2_trigger_info );

        m_evt_header_data.evt_tag1->push_back( ef0 );
        m_evt_header_data.evt_tag2->push_back( ef1 );
        m_evt_header_data.evt_tag3->push_back( ef2 );
        m_evt_header_data.evt_tag4->push_back( ef3 );

        // decode the event filter words, refer to HltRaw / HltID
        m_evt_header_data.ef_event_type->push_back( ef0 );
        m_evt_header_data.ef_algorithm->push_back( ef1 & 0xFF );
        m_evt_header_data.ef_criteria->push_back( ef1 >> 8 );
        m_evt_header_data.ef_version->push_back( ef2 );
        m_evt_header_data.ef_energy->push_back( std::bit_cast<float>( ef3 ) );
    }

    // - read field
    auto n_left = total_size - header_size;
    while ( n_left > 0 ) { n_left -= read_field(); }
    if ( n_left != 0 ) throw runtime_error( "Invalid event size" );

    if ( m_emit_header ) { m_evt_header_data.flag1->push_back( m_flag1 ); }

    read_data_from_buffers();

    fill_offsets();
}

void RawBinaryParser::read_data_from_buffers() {
    if ( m_active_field_ids.find( FieldID::MDC ) != m_active_field_ids.end() )
        read_mdc_buffer();
    if ( m_active_field_ids.find( FieldID::TOF ) != m_active_field_ids.end() )
        read_tof_buffer();
    if ( m_active_field_ids.find( FieldID::EMC ) != m_active_field_ids.end() )
        read_emc_buffer();
    if ( m_active_field_ids.find( FieldID::MUC ) != m_active_field_ids.end() )
        read_muc_buffer();
    if ( m_active_field_ids.find( FieldID::TrigGTD ) != m_active_field_ids.end() )
        read_trg_buffer();
    if ( m_active_field_ids.find( FieldID::CGEM ) != m_active_field_ids.end() )
        read_cgem_buffer();
    if ( m_active_field_ids.find( FieldID::HLT ) != m_active_field_ids.end() )
        read_hlt_buffer();
    if ( m_active_field_ids.find( FieldID::ZDD ) != m_active_field_ids.end() )
        read_zdd_buffer();
    if ( m_active_field_ids.find( FieldID::McParticle ) != m_active_field_ids.end() )
        read_mc_particle_buffer();

    read_ets_buffer();
}

void RawBinaryParser::fill_offsets() {
    for ( auto field_id : m_active_field_ids )
    {
        switch ( field_id )
        {
        case FieldID::MDC: m_mdc_offsets->push_back( m_mdc_data.size() ); break;
        case FieldID::TOF:
            m_tof_offsets->push_back( m_tof_data.size() );
            m_lumi_offsets->push_back( m_lumi_data.size() );
            break;
        case FieldID::EMC: m_emc_offsets->push_back( m_emc_data.size() ); break;
        case FieldID::MUC: m_muc_offsets->push_back( m_muc_data.size() ); break;
        case FieldID::TrigGTD: m_trg_offsets->push_back( m_trg_data.size() ); break;
        case FieldID::CGEM: m_cgem_offsets->push_back( m_cgem_data.size() ); break;
        case FieldID::HLT: m_hlt_offsets->push_back( m_hlt_data.words->size() ); break;
        case FieldID::ZDD: m_zdd_offsets->push_back( m_zdd_data.size() ); break;
        case FieldID::McParticle: m_mcp_offsets->push_back( m_mcp_data.size() ); break;
        case FieldID::MRPC: break; // filled in TOF
        default: throw runtime_error( "Invalid field id: " + to_string( field_id ) );
        }
    }
}

uint32_t RawBinaryParser::read_field() {
    auto flag = read();
    if ( flag != RawFlag::SUB_DETECTOR ) { throw runtime_error( "Invalid field flag" ); }

    auto total_size  = read();
    auto header_size = read();
    skip(); // format-version
    auto source_identifier = read();

    auto field_id = ( source_identifier >> 16 ) & 0xFFFF;

    auto n_status = read();
    skip( n_status );

    auto n_spec_units = read();
    if ( n_spec_units > 0 )
    {
        // first specific word carries the HV status, refer to RawDataInputSvc
        auto spec = read();
        if ( field_id == FieldID::MDC ) m_flag1 |= ( 8 | ( spec & 0x7 ) ) << 8;
        else if ( field_id == FieldID::TOF ) m_flag1 |= ( 8 | ( spec & 0x7 ) ) << 4;
        else if ( field_id == FieldID::MUC ) m_flag1 |= ( 8 | ( spec & 0x7 ) );
        skip( n_spec_units - 1 );
    }

    // get data according to field_id; if not found, skip this field. The TRG
    // sub-detector is always parsed because it also carries the ETS data.
    bool is_active = m_active_field_ids.find( field_id ) != m_active_field_ids.end();
    bool is_needed = is_active || ( field_id == FieldID::TrigGTD );
    if ( !is_needed )
    {
        skip( total_size - header_size );
        return total_size;
    }

    auto n_left = total_size - header_size;
    while ( n_left > 0 )
    {
        auto n_read = read_ROS( field_id );
        n_left -= n_read;
#ifdef PRINT_DEBUG_INFO
        cout << "read_field(src: " << field_id << ") n_left: " << n_left
             << ", n_read: " << n_read << endl;
#endif
    }

    return total_size;
}

uint32_t RawBinaryParser::read_ROS( const uint32_t field_id ) {
    auto flag = read();
    if ( flag != RawFlag::ROS ) { throw runtime_error( "Invalid ROS flag" ); }

    auto total_size  = read();
    auto header_size = read();
    skip(); // format-version
    skip(); // source_idenfitier

    auto n_status = read();
    skip( n_status );

    auto n_spec_units = read();
    if ( n_spec_units != 3 )
    {
        throw runtime_error( "Invalid number of special units: expecting 3 but get " +
                             to_string( n_spec_units ) );
    }
    skip( 3 ); // run_no, space1, trigger_no

    auto n_left = total_size - header_size;
    while ( n_left > 0 )
    {
        auto n_read = read_ROB( field_id );
        n_left -= n_read;
#ifdef PRINT_DEBUG_INFO
        cout << "read_ROS(src: " << src_id << ") n_left: " << n_left << ", n_read: " << n_read
             << endl;
#endif
    }

    return total_size;
}

uint32_t RawBinaryParser::read_ROB( const uint32_t field_id ) {
    // ROB header
    auto flag = read();
    if ( flag != RawFlag::ROB ) { throw runtime_error( "Invalid ROB flag" ); }

    auto rob_total_size  = read();
    auto rob_header_size = read();
    skip(); // rob_format_version
    skip(); // rob_source_identifier

    auto rob_n_status = read();
    skip( rob_n_status );

    auto rob_n_spec_units = read();
    skip( rob_n_spec_units );

    // ROD header
    flag = read();
    if ( flag != RawFlag::ROD ) { throw runtime_error( "Invalid ROD flag" ); }

    auto rod_header_size = read();
    skip(); // rod format version
    skip(); // rod source identifier
    skip(); // run number
    skip(); // lvl1 identifier
    skip(); // bc identifier
    skip(); // lvl1 trigger type
    auto detev_type = read();

    auto data_length = rob_total_size - rob_header_size - rod_header_size - 3;

    auto status_and_data = m_cursor;
    m_cursor += data_length;

    auto rod_n_status   = read();
    auto rod_n_data     = read();
    auto rod_status_pos = read();

    const uint32_t* data_begin{ nullptr };
    const uint32_t* data_end{ nullptr };

    if ( rod_status_pos == 0 )
    {
        data_begin = status_and_data + rod_n_status;
        data_end   = status_and_data + data_length;
    }
    else
    {
        data_begin = status_and_data;
        data_end   = status_and_data + rod_n_data;
    }

    // BOSS treats detev_type bit 1 as ETS data (TRG) or bad data (others)
    if ( ( detev_type & 0x2 ) != 0 )
    {
        if ( field_id == FieldID::TrigGTD ) m_buffers.ets.emplace_back( data_begin, data_end );
        return rob_total_size;
    }

    vector<uint32_t>* target_buffer{ nullptr };
    if ( field_id == FieldID::MDC ) target_buffer = &m_buffers.mdc;
    else if ( field_id == FieldID::TOF ) target_buffer = &m_buffers.tof;
    else if ( field_id == FieldID::EMC ) target_buffer = &m_buffers.emc;
    else if ( field_id == FieldID::MUC ) target_buffer = &m_buffers.muc;
    else if ( field_id == FieldID::CGEM ) target_buffer = &m_buffers.cgem;
    else if ( field_id == FieldID::MRPC ) target_buffer = &m_buffers.mrpc;
    else if ( field_id == FieldID::HLT ) target_buffer = &m_buffers.hlt;
    else if ( field_id == FieldID::ZDD ) target_buffer = &m_buffers.zdd;
    else if ( field_id == FieldID::McParticle ) target_buffer = &m_buffers.mcp;
    else if ( field_id == FieldID::TrigGTD )
        m_buffers.trg.emplace_back( data_begin, data_end );

    if ( target_buffer ) target_buffer->insert( target_buffer->end(), data_begin, data_end );
    return rob_total_size;
}

void RawBinaryParser::read_mdc_buffer() {
    if ( m_buffers.mdc.empty() ) return;

    /* Refer to BOSS_Source/Event/RawDataCnv/MdcConverter */
    vector<uint32_t> hits;
    vector<pair<uint32_t, uint32_t>> vm_tdc;

    for ( auto digi : m_buffers.mdc )
    {
        uint32_t reid = ( digi & 0xFFFC0000 ) >> 18;
        if ( reid == 0 ) continue;

        auto teid = m_re2te.mdc[reid];
        if ( teid == 0xFFFFFFFF ) continue;

        uint32_t signal_value = digi & 0xFFFF;
        uint32_t overflow     = ( digi & 0x10000 ) >> 16;
        uint32_t t_or_q       = ( digi & 0x20000 ) >> 17;

        auto& tag = m_mdc_tags[reid];
        if ( tag[0] == 0 )
        {
            tag[1] = 0x7FFFFFFF;
            tag[2] = 0x7FFFFFFF;
            tag[3] = 0;

            /* Do fixing, refer to
             * BOSS_Source/Event/RawDataCnv/share/Config4Revise.json */

            auto cur_run_no = m_run_no;

            // Fix 1: exchange layer[20]wire[0-7] <=> layer[42]wire[0-7]
            if ( ( cur_run_no <= 83488 ) || ( cur_run_no >= 94300 && cur_run_no <= 94527 ) )
                mdc_reverse_id( teid, tag, 21504, 43008 );

            // Fix 2: exchange layer[13]wire[8-15] <=> layer[15]wire[8-15]
            if ( cur_run_no >= 94207 && cur_run_no <= 94527 )
                mdc_reverse_id( teid, tag, 6664, 7688 );

            // Fix 3: exchange layer[40]wire[200-207] <=> layer[40]wire[208-215]
            mdc_reverse_id( teid, tag, 20680, 20688 );

            if ( cur_run_no >= 66719 && cur_run_no <= 69292 )
            {
                // Fix 4: exchange layer[26]wire[8-15] <=> layer[28]wire[40-47]
                mdc_reverse_id( teid, tag, 46088, 47144 );

                // Fix 5: exchange layer[26]wire[16-23] <=> layer[30]wire[24-31]
                mdc_reverse_id( teid, tag, 46096, 48152 );
            }

            tag[0] = teid << 2;
            hits.push_back( reid );
        }

        if ( t_or_q == 0 )
        {
            if ( ( tag[0] & 1 ) == 0 )
            {
                tag[0] |= 1;
                tag[1] = signal_value;
                tag[3] |= overflow;
            }
            else
            {
                tag[3] |= 0xC;
                if ( signal_value >= tag[1] )
                {
                    if ( overflow ) signal_value |= ( 1 << 31 );
                    vm_tdc.push_back( { reid, signal_value } );
                }
                else
                {
                    if ( tag[3] & 1 ) tag[1] |= ( 1 << 31 );
                    vm_tdc.push_back( { reid, tag[1] } );
                    tag[1] = signal_value;
                    tag[3] &= ( 0xFFFFFFFF - 1 );
                    tag[3] |= overflow;
                }
            }
        }
        else
        {
            tag[0] |= 2;
            tag[2] = signal_value;
            if ( overflow ) tag[3] |= 2;
        }
    }

    // fill data
    for ( auto& [reid, data] : vm_tdc )
    {
        auto& tag = m_mdc_tags[reid];
        m_mdc_data.id->push_back( tag[0] >> 2 );
        m_mdc_data.tdc->push_back( data & 0x7FFFFFFF );
        m_mdc_data.adc->push_back( tag[2] );
        m_mdc_data.overflow->push_back( ( tag[3] & 0x16 ) | ( data >> 31 ) );
    }

    for ( auto& reid : hits )
    {
        auto& tag = m_mdc_tags[reid];
        m_mdc_data.id->push_back( tag[0] >> 2 );
        m_mdc_data.tdc->push_back( tag[1] );
        m_mdc_data.adc->push_back( tag[2] );
        m_mdc_data.overflow->push_back( tag[3] );
        tag[0] = 0;
    }
}

void RawBinaryParser::read_tof_buffer() {
    if ( m_buffers.tof.empty() && m_buffers.mrpc.empty() ) return;

    /* Refer to BOSS_Source/Event/RawDataCnv/TofConverter */
    auto n1buf = m_buffers.tof.size();
    auto n2buf = m_buffers.mrpc.size();
    auto nbuf  = n1buf + n2buf;

    struct TofDigi {
        uint32_t id;
        uint32_t adc;
        uint32_t tdc;
        uint32_t overflow;
    };

    multimap<uint32_t, TofDigi*> teid_to_digi;

    for ( uint32_t i = 0; i < nbuf; i++ )
    {
        bool is_tof      = i < n1buf;
        uint32_t buf_val = is_tof ? m_buffers.tof[i] : m_buffers.mrpc[i - n1buf];

        uint32_t teid, signal_value, overflow, t_or_q;

        if ( is_tof )
        {
            auto reid    = ( buf_val & 0x7FE00000 ) >> 21;
            signal_value = buf_val & 0x7FFFF;
            overflow     = ( buf_val & 0x80000 ) >> 19;
            t_or_q       = ( buf_val & 0x100000 ) >> 20;
            teid         = m_re2te.tof[reid];
        }
        else
        {
            if ( ( buf_val >> 25 ) == 0x7F ) teid = 0xFFFFFFFF;
            else
            {
                auto endcap = buf_val >> 31;
                auto module = ( buf_val >> 25 ) & 0x3F;
                auto strip  = ( buf_val >> 21 ) & 0xF;
                auto end    = ( buf_val >> 20 ) & 1;

                // refer to TofID::getIntID( int barrel_ec, int endcap, int module, int strip,
                // int end )
                teid = ( 0x20 << 24 ) | ( 3 << 14 ) | ( endcap << 11 ) | ( module << 5 ) |
                       ( strip << 1 ) | end;
                signal_value = buf_val & 0x7FFFF;
                overflow     = 0;
                t_or_q       = ( buf_val >> 19 ) & 1;
            }
        }

        if ( teid == 0xFFFFFFFF )
        {
            if ( ( buf_val >> 25 ) == 0x7F )
            {
                m_tof_data.id->push_back( 0xFFFFFFFF );
                m_tof_data.tdc->push_back( 0x7FFFFFFF );
                m_tof_data.adc->push_back( 0x7FFFFFFF );
                m_tof_data.overflow->push_back( buf_val );
            }
            continue;
        }

        auto count = teid_to_digi.count( teid );

        if ( count == 0 )
        {
            TofDigi* digi = new TofDigi{ .id       = teid,                               //
                                         .adc      = t_or_q ? signal_value : 0x7FFFFFFF, //
                                         .tdc      = t_or_q ? 0x7FFFFFFF : signal_value, //
                                         .overflow = t_or_q ? ( 0x10 | ( overflow << 1 ) )
                                                            : ( 0x20 | overflow ) };

            teid_to_digi.insert( { teid, digi } );
        }
        else
        {
            auto range = teid_to_digi.equal_range( teid );
            auto it    = range.first;
            auto digi  = it->second;
            if ( t_or_q ) // Q
            {
                if ( digi->adc == 0x7FFFFFFF ) // matched Q and T, first Q
                {
                    digi->adc      = signal_value;
                    digi->overflow = ( digi->overflow | ( overflow << 1 ) ) & 0xF;

                    while ( ++it != range.second ) // multiT
                    {
                        digi = it->second;
                        digi->overflow &= 0xF;
                    }
                }
                else // multiQ
                {
                    uint32_t flag = ( digi->overflow & 0x3C ) | 8;
                    while ( it != range.second )
                    {
                        digi           = ( it++ )->second;
                        digi->overflow = ( digi->overflow & 0x3 ) | flag;
                    }

                    digi = new TofDigi{ .id       = teid,
                                        .adc      = signal_value,
                                        .tdc      = 0x7FFFFFFF,
                                        .overflow = flag | ( overflow << 1 ) };

                    teid_to_digi.insert( { teid, digi } );
                }
            }
            else // T
            {
                if ( digi->tdc == 0x7FFFFFFF ) // matched T and Q, firstT
                {
                    digi->tdc      = signal_value;
                    digi->overflow = ( digi->overflow | overflow ) & 0xF;

                    while ( ++it != range.second ) // multiQ
                    {
                        digi = it->second;
                        digi->overflow &= 0xF;
                    }
                }
                else // multi T
                {
                    uint32_t flag = ( digi->overflow & 0x3C ) | 4;
                    while ( it != range.second )
                    {
                        digi           = ( it++ )->second;
                        digi->overflow = ( digi->overflow & 0x3 ) | flag;
                    }

                    digi = new TofDigi{ .id       = teid,
                                        .adc      = 0x7FFFFFFF,
                                        .tdc      = signal_value,
                                        .overflow = flag | overflow };

                    teid_to_digi.insert( { teid, digi } );
                }
            }
        }
    }

    // fill data
    for ( auto& [teid, digi] : teid_to_digi )
    {
        if ( ( teid & 0xFFFF7FFF ) != 0x20000060 )
        {
            m_tof_data.id->push_back( digi->id );
            m_tof_data.tdc->push_back( digi->tdc );
            m_tof_data.adc->push_back( digi->adc );
            m_tof_data.overflow->push_back( digi->overflow );
        }
        else
        {
            m_lumi_data.id->push_back( digi->id );
            m_lumi_data.tdc->push_back( digi->tdc );
            m_lumi_data.adc->push_back( digi->adc );
            m_lumi_data.overflow->push_back( digi->overflow );
        }

        delete digi;
    }
}

void RawBinaryParser::read_emc_buffer() {
    if ( m_buffers.emc.empty() ) return;

    /* Refer to BOSS_Source/Event/RawDataCnv/EmcConverter */
    for ( const auto& digi : m_buffers.emc )
    {
        auto reid = ( digi & 0xFFF80000 ) >> 19;
        auto teid = m_re2te.emc[reid];
        if ( teid == 0xFFFFFFFF ) continue;

        uint32_t adc     = digi & 0x7FF;
        uint32_t measure = ( digi & 0x1800 ) >> 11;
        uint32_t tdc     = ( digi & 0x7E000 ) >> 13;

        m_emc_data.id->push_back( teid );
        m_emc_data.adc->push_back( adc );
        m_emc_data.tdc->push_back( tdc );
        m_emc_data.measure->push_back( measure );
    }
}

void RawBinaryParser::read_muc_buffer() {
    if ( m_buffers.muc.empty() ) return;

    for ( const auto& digi : m_buffers.muc )
    {
        auto fec_addr = ( digi & 0xFFFF0000 ) >> 16;
        auto module   = ( fec_addr & 0xF800 ) >> 5;
        auto reid     = ( fec_addr & 0x07FF ) | module;
        auto fec_data = digi & 0xFFFF;

        auto strsqc = m_muc_strsqc[reid];
        auto teid   = m_re2te.muc[reid];
        if ( teid == 0xFFFFFFFF ) continue;

        auto teid_base = teid & 0xFF0FFFFF;
        uint32_t new_teid;
        for ( uint32_t k = 0; fec_data != 0 && k < 16; fec_data >>= 1, ++k )
        {
            if ( ( fec_data & 1 ) == 0 ) continue;
            if ( strsqc == 0 ) new_teid = teid_base + 15 - k;
            else new_teid = teid_base + k;
            m_muc_data.id->push_back( new_teid );
        }
    }
}

void RawBinaryParser::read_trg_buffer() {
    if ( m_buffers.trg.empty() ) return;

    /* Refer to BOSS_Source/Event/RawDataCnvSvc/RawDataTrigGTDCnv */
    for ( const auto& buf : m_buffers.trg )
    {
        uint32_t cursor = 0;
        while ( cursor < buf.size() - 1 )
        {
            auto word       = buf[cursor];
            auto block_size = ( word >> 14 ) & 0x3FF;
            auto id         = word >> 24;
            if ( block_size == 0 || ( cursor + block_size > buf.size() ) ) break;

            if ( ( id > 0xD1 && id < 0xD8 && id != 0xD5 ) || id == 0xDA ||
                 ( id > 0xE1 && id < 0xED ) )
            {
                m_trg_data.id->push_back( id );
                m_trg_data.data_size->push_back( block_size - 1 );
                m_trg_data.time_window->push_back( ( word >> 8 ) & 0x3F );
                m_trg_data.data_type->push_back( ( word >> 3 ) & 0x1F );
            }

            cursor += block_size;
        }
    }
}

void RawBinaryParser::read_cgem_buffer() {
    if ( m_buffers.cgem.empty() ) return;

    auto cursor = m_buffers.cgem.data();

    auto evt_size = *cursor;
    if ( evt_size != m_buffers.cgem.size() * 4 )
    {
        throw runtime_error( "Invalid CGEM data size: expecting " + to_string( evt_size ) +
                             " but get " + to_string( m_buffers.cgem.size() * 4 ) );
    }

    auto evt_start = cursor[1];
    if ( evt_start != 0xFFFFFFFF )
    {
        throw runtime_error( "Invalid CGEM event start: expecting 0xFFFFFFFF but get " +
                             to_string( evt_start ) );
    }

    cursor += 2;

    struct CgemDigi {
        uint32_t tiger;
        uint32_t last_trigger_frame;
        uint32_t tac;
        uint32_t channel;
        uint32_t t_coarse;
        uint32_t e_coarse;
        uint32_t t_fine;
        uint32_t e_fine;
    };

    vector<CgemDigi> digi_buffer;

    auto cursor_end = m_buffers.cgem.data() + m_buffers.cgem.size();
    while ( cursor < cursor_end )
    {
        auto pack_header = cursor[0] & 0xE0000000;
        if ( pack_header != 0xC0000000 )
        {
            throw runtime_error( "Invalid CGEM pack header: expecting 0xC0000000 but get " +
                                 to_string( pack_header ) );
        }

        auto local_l1_timestamp = cursor[1] & 0xFFFF;

        // hits
        cursor += 2;
        while ( true )
        {
            if ( ( cursor[0] & 0xC0000000 ) != 0 ) break;

            auto hit0 = cursor[0];
            auto hit1 = cursor[1];

            digi_buffer.emplace_back( CgemDigi{
                .tiger              = hit0 >> 27,
                .last_trigger_frame = ( hit0 >> 24 ) & 0x7,
                .tac                = ( hit0 >> 16 ) & 0x3,
                .channel            = ( hit0 >> 18 ) & 0x3F,
                .t_coarse           = hit0 & 0xFFFF,
                .e_coarse           = hit1 >> 20,
                .t_fine             = ( hit1 >> 10 ) & 0x3FF,
                .e_fine             = hit1 & 0x3FF,
            } );

            cursor += 2;
        }

        auto trailer0 = cursor[0];
        // auto trailer1 = cursor[1];
        auto trailer2 = cursor[2];
        auto trailer3 = cursor[3];
        cursor += 4;

        auto gemroc = trailer0 & 0x1F;
        // auto tiger  = trailer1 >> 27; // no need to read this

        if ( ( trailer2 & 0xF0000000 ) != 0x40000000 )
        {
            throw runtime_error(
                "Invalid CGEM UDPSeqCounter[0]: expecting 0x40000000 but get " +
                to_string( trailer2 & 0xF0000000 ) );
        }

        if ( ( trailer3 & 0xF0000000 ) != 0xA0000000 )
        {
            throw runtime_error(
                "Invalid CGEM UDPSeqCounter[1]: expecting 0xA0000000 but get " +
                to_string( trailer3 & 0xF0000000 ) );
        }

        if ( ( ( trailer2 >> 20 ) & 0x1F ) != gemroc )
        {
            throw runtime_error( "Invalid CGEM trailer gemroc: expecting " +
                                 to_string( gemroc ) + " but get " +
                                 to_string( ( trailer2 >> 20 ) & 0x1F ) );
        }

        // fill data
        for ( auto& digi : digi_buffer )
        {
            auto idx     = ( gemroc * 8 + digi.tiger ) * 64 + digi.channel;
            auto digi_id = m_cgem_table.idx_to_digi_id[idx];
            if ( digi_id == 0xFFFFFFFF ) continue; // invalid digi id, skip this hit

            auto constant = m_cgem_table.idx_to_const[idx];
            auto slope    = m_cgem_table.idx_to_slope[idx];

            m_cgem_data.id->push_back( digi_id );
            m_cgem_data.adc->push_back( digi.e_fine );
            m_cgem_data.tdc->push_back( digi.t_fine );

            // calculate time
            double t_l1 = local_l1_timestamp;
            if ( local_l1_timestamp < digi.t_coarse ) t_l1 += 65536;
            double time = ( t_l1 - digi.t_coarse ) * ( -1000. ) / 4. / 41.65;
            m_cgem_data.time->push_back( time );

            // calculate charge
            double e_fine_new = digi.e_fine;

            if ( ( ( constant == 0.0 ) && ( slope == 0.0 ) ) ||
                 ( ( constant == 1.0 ) && ( slope == 1.0 ) ) )
                m_cgem_data.charge->push_back( 9999. ); // invalid charge
            else
            {
                if ( digi.e_fine > 1007 ) e_fine_new -= 1024.;
                m_cgem_data.charge->push_back( ( e_fine_new - constant ) / slope );
            }
        }

        digi_buffer.clear();
    }
}

void RawBinaryParser::read_ets_buffer() {
    uint64_t t1 = 0;
    uint64_t t2 = 0;

    // BOSS decodes ETS only when the event carries exactly one ETS buffer
    if ( m_buffers.ets.size() == 1 )
    {
        const auto& w = m_buffers.ets[0];
        if ( w.size() > 11 && w[1] == 0xffffffff && ( w[10] >> 24 ) == 0xcf )
        {
            uint64_t round = m_run_no < 64876 ? 61 : 60;

            auto cal_ets = [round]( uint32_t d0, uint32_t d1 ) -> uint64_t {
                uint32_t tmp = d0 & 0xffffff;
                uint64_t val = uint64_t( tmp >> 16 ) * round * round;
                val += uint64_t( ( tmp >> 8 ) & 0xff ) * round;
                val += tmp & 0xff;
                val *= 2000000; // second -> 500 ns
                val += d1 & 0x3fffff;
                return val;
            };

            t1 = cal_ets( w[10], w[11] );

            if ( w.size() >= 14 && w[12] != 0xf0f0f0f0 )
            {
                if ( ( w[12] >> 24 ) == 0xd1 ) { m_ets_t2 = cal_ets( w[12], w[13] ); }
                else
                {
                    uint64_t cand     = cal_ets( w[10], w[12] );
                    int64_t diff      = int64_t( cand ) - int64_t( m_ets_t2 );
                    const int64_t win = 150 * 2000; // 150 ms in units of 500 ns
                    if ( std::llabs( diff ) < win ) { m_ets_t2 = cand; }
                    else if ( std::llabs( diff - 2000000 ) < win )
                    { m_ets_t2 = cand - 2000000; }
                    else if ( std::llabs( diff + 2000000 ) < win )
                    { m_ets_t2 = cand + 2000000; }
                }
            }

            t2 = m_ets_t2;
        }
    }

    if ( m_emit_header )
    {
        m_evt_header_data.ets_t1->push_back( t1 );
        m_evt_header_data.ets_t2->push_back( t2 );
    }
}

void RawBinaryParser::read_hlt_buffer() {
    if ( m_buffers.hlt.empty() )
    {
        m_hlt_data.n_mdc->push_back( 0 );
        m_hlt_data.n_tof->push_back( 0 );
        m_hlt_data.n_emc->push_back( 0 );
        m_hlt_data.n_muc->push_back( 0 );
        return;
    }

    // The first HLT word packs nmdc | ntof << 8 | nemc << 16 | nmuc << 24
    auto numsub = m_buffers.hlt[0];
    m_hlt_data.n_mdc->push_back( numsub & 0xFF );
    m_hlt_data.n_tof->push_back( ( numsub >> 8 ) & 0xFF );
    m_hlt_data.n_emc->push_back( ( numsub >> 16 ) & 0xFF );
    m_hlt_data.n_muc->push_back( ( numsub >> 24 ) & 0xFF );

    m_hlt_data.words->insert( m_hlt_data.words->end(), m_buffers.hlt.begin(),
                              m_buffers.hlt.end() );
}

void RawBinaryParser::read_zdd_buffer() {
    if ( m_buffers.zdd.empty() ) return;

    /* Refer to BOSS_Source/Event/RawDataCnv/ZddConverter */
    const uint32_t* p    = m_buffers.zdd.data();
    const uint32_t* pend = p + m_buffers.zdd.size();

    while ( p < pend )
    {
        if ( ( p[0] >> 28 ) != 10 ) break; // invalid board marker
        auto board_size = p[0] & 0xFFFFFFF;
        if ( board_size < 4 || p + board_size > pend ) break;

        auto board    = p[1] >> 27;
        auto ch_mask  = p[1] & 0xFF;
        auto counter  = p[2] & 0xFFFFFF;
        auto time_tag = p[3];

        const uint32_t* pboard_end = p + board_size;
        const uint32_t* pch        = p + 4;
        uint32_t ich               = 0;

        while ( pch < pboard_end )
        {
            auto ch_size = pch[0];
            if ( ch_size == 0 || pch + ch_size > pboard_end ) break;

            while ( ich < 8 && ( ch_mask & ( 1u << ich ) ) == 0 ) ++ich;
            if ( ich >= 8 ) break;

            auto ch_id              = board * 100 + ich;
            uint32_t index          = 0;
            const uint32_t* pch_end = pch + ch_size;
            const uint32_t* pfrag   = pch + 1;

            vector<uint32_t> frag_start;
            vector<uint32_t> frag_size;
            vector<uint8_t> frag_data;

            while ( pfrag < pch_end )
            {
                auto ctrl       = pfrag[0];
                auto size_bytes = ( ctrl & 0x1FFFFF ) * 4;

                if ( ( ctrl >> 31 ) != 0 )
                {
                    if ( ctrl == 0xFEFEFEFE ) break;
                    if ( pfrag + size_bytes / 4 + 1 > pch_end ) break;

                    frag_start.push_back( index );
                    frag_size.push_back( size_bytes );

                    auto* bytes = reinterpret_cast<const uint8_t*>( pfrag + 1 );
                    frag_data.insert( frag_data.end(), bytes, bytes + size_bytes );

                    pfrag += size_bytes / 4 + 1;
                }
                else { pfrag += 1; }

                index += size_bytes;
            }

            // commit the whole channel at once, so offsets and payload stay consistent
            uint32_t sample_offset = m_zdd_data.samples->size();
            m_zdd_data.samples->insert( m_zdd_data.samples->end(), frag_data.begin(),
                                        frag_data.end() );
            m_zdd_data.start_index->insert( m_zdd_data.start_index->end(), frag_start.begin(),
                                            frag_start.end() );
            m_zdd_data.length->insert( m_zdd_data.length->end(), frag_size.begin(),
                                       frag_size.end() );
            for ( auto size : frag_size )
            {
                sample_offset += size;
                m_zdd_sample_offsets->push_back( sample_offset );
            }

            m_zdd_data.board_id->push_back( board );
            m_zdd_data.counter->push_back( counter );
            m_zdd_data.time_tag->push_back( time_tag );
            m_zdd_data.ch_id->push_back( ch_id );
            m_zdd_data.scan_code->push_back( index < 800 ? -1 : 0 );
            m_zdd_frag_offsets->push_back( m_zdd_data.start_index->size() );

            pch = pch_end;
            ++ich;
        }

        p += board_size;
    }
}

void RawBinaryParser::read_mc_particle_buffer() {
    if ( m_buffers.mcp.empty() ) return;

    const auto& buf     = m_buffers.mcp;
    uint32_t n_particle = buf[0] >> 16;
    uint32_t n_vertex   = buf[0] & 0xFFFF;

    // The header is followed by 11 words per particle and 4 doubles (8 words) per
    // vertex. Both counts come from the file, so validate the whole buffer before
    // vbase is used to copy vertex positions.
    const size_t n_required = 1 + size_t( n_particle ) * 11 + size_t( n_vertex ) * 8;
    if ( buf.size() < n_required ) return;

    const char* vbase = reinterpret_cast<const char*>( buf.data() + n_particle * 11 + 1 );

    for ( uint32_t i = 0; i < n_particle; ++i )
    {
        const uint32_t* b = buf.data() + 1 + size_t( i ) * 11;

        auto vindex0 = int32_t( ( b[0] >> 8 ) & 0xFF );
        auto vindex1 = int32_t( b[0] & 0xFF );

        m_mcp_data.track_index->push_back( b[0] >> 16 );
        m_mcp_data.vertex_index0->push_back( vindex0 );
        m_mcp_data.vertex_index1->push_back( vindex1 == 0xFF ? -99 : vindex1 );
        m_mcp_data.particle_property->push_back( b[1] );
        m_mcp_data.status_flags->push_back( b[2] );

        double mom[4];
        std::memcpy( mom, b + 3, sizeof( mom ) );
        m_mcp_data.px->push_back( mom[0] );
        m_mcp_data.py->push_back( mom[1] );
        m_mcp_data.pz->push_back( mom[2] );
        m_mcp_data.energy->push_back( mom[3] );

        double pos[4]  = { NAN, NAN, NAN, NAN };
        double fpos[4] = { NAN, NAN, NAN, NAN };
        if ( vindex0 >= 0 && uint32_t( vindex0 ) < n_vertex )
            std::memcpy( pos, vbase + vindex0 * 4 * sizeof( double ), sizeof( pos ) );
        if ( vindex1 >= 0 && uint32_t( vindex1 ) < n_vertex )
            std::memcpy( fpos, vbase + vindex1 * 4 * sizeof( double ), sizeof( fpos ) );

        m_mcp_data.vx->push_back( pos[0] );
        m_mcp_data.vy->push_back( pos[1] );
        m_mcp_data.vz->push_back( pos[2] );
        m_mcp_data.vt->push_back( pos[3] );
        m_mcp_data.fvx->push_back( fpos[0] );
        m_mcp_data.fvy->push_back( fpos[1] );
        m_mcp_data.fvz->push_back( fpos[2] );
        m_mcp_data.fvt->push_back( fpos[3] );
    }
}

py::dict RawBinaryParser::arrays() {
    // - convert data to numpy array
    py::dict res;

    // event header, only when it was requested
    if ( m_emit_header )
    {
        py::dict header;
        header["evt_time"]        = make_array( m_evt_header_data.evt_time );
        header["evt_no"]          = make_array( m_evt_header_data.evt_no );
        header["run_no"]          = make_array( m_evt_header_data.run_no );
        header["l1_id"]           = make_array( m_evt_header_data.l1_id );
        header["evt_tag1"]        = make_array( m_evt_header_data.evt_tag1 );
        header["evt_tag2"]        = make_array( m_evt_header_data.evt_tag2 );
        header["evt_tag3"]        = make_array( m_evt_header_data.evt_tag3 );
        header["evt_tag4"]        = make_array( m_evt_header_data.evt_tag4 );
        header["l1_trigger_type"] = make_array( m_evt_header_data.l1_trigger_type );
        header["l2_trigger_info"] = make_array( m_evt_header_data.l2_trigger_info );
        header["flag1"]           = make_array( m_evt_header_data.flag1 );
        header["ef_event_type"]   = make_array( m_evt_header_data.ef_event_type );
        header["ef_algorithm"]    = make_array( m_evt_header_data.ef_algorithm );
        header["ef_criteria"]     = make_array( m_evt_header_data.ef_criteria );
        header["ef_version"]      = make_array( m_evt_header_data.ef_version );
        header["ef_energy"]       = make_array( m_evt_header_data.ef_energy );
        header["ets_t1"]          = make_array( m_evt_header_data.ets_t1 );
        header["ets_t2"]          = make_array( m_evt_header_data.ets_t2 );

        res["header"] = header;
    }

    // fields
    for ( auto& field_id : m_active_field_ids )
    {
        switch ( field_id )
        {
        case FieldID::MDC: {
            auto& [data_id, data_t, data_q, data_overflow] = m_mdc_data;

            py::dict mdc_data;
            mdc_data["m_intId"]         = make_array( data_id );
            mdc_data["m_chargeChannel"] = make_array( data_q );
            mdc_data["m_timeChannel"]   = make_array( data_t );
            mdc_data["m_overflow"]      = make_array( data_overflow );

            auto offsets = make_array( m_mdc_offsets );

            res["mdc"] = py::make_tuple( offsets, mdc_data );
            break;
        }

        case FieldID::TOF: {
            auto& [data_id, data_t, data_q, data_overflow] = m_tof_data;

            if ( m_requested_fields.find( "tof" ) != m_requested_fields.end() )
            {
                py::dict tof_data;
                tof_data["m_intId"]         = make_array( data_id );
                tof_data["m_chargeChannel"] = make_array( data_q );
                tof_data["m_timeChannel"]   = make_array( data_t );
                tof_data["m_overflow"]      = make_array( data_overflow );

                auto offsets = make_array( m_tof_offsets );

                res["tof"] = py::make_tuple( offsets, tof_data );
            }

            if ( m_requested_fields.find( "lumi" ) != m_requested_fields.end() )
            {
                py::dict lumi_data;
                lumi_data["m_intId"]         = make_array( m_lumi_data.id );
                lumi_data["m_chargeChannel"] = make_array( m_lumi_data.adc );
                lumi_data["m_timeChannel"]   = make_array( m_lumi_data.tdc );
                lumi_data["m_overflow"]      = make_array( m_lumi_data.overflow );

                res["lumi"] = py::make_tuple( make_array( m_lumi_offsets ), lumi_data );
            }
            break;
        }

        case FieldID::EMC: {
            auto& [data_id, data_t, data_q, data_measure] = m_emc_data;

            py::dict emc_data;
            emc_data["m_intId"]         = make_array( data_id );
            emc_data["m_chargeChannel"] = make_array( data_q );
            emc_data["m_timeChannel"]   = make_array( data_t );
            emc_data["m_measure"]       = make_array( data_measure );

            auto offsets = make_array( m_emc_offsets );

            res["emc"] = py::make_tuple( offsets, emc_data );
            break;
        }

        case FieldID::MUC: {
            auto& [data_id] = m_muc_data;

            py::dict muc_data;
            muc_data["m_intId"] = make_array( data_id );

            auto offsets = make_array( m_muc_offsets );

            res["muc"] = py::make_tuple( offsets, muc_data );
            break;
        }

        case FieldID::TrigGTD: {
            auto& [id, data_size, time_window, data_type] = m_trg_data;

            py::dict trg_data;
            trg_data["m_id"]         = make_array( id );
            trg_data["m_dataSize"]   = make_array( data_size );
            trg_data["m_timeWindow"] = make_array( time_window );
            trg_data["m_dataType"]   = make_array( data_type );

            auto trg_offsets = make_array( m_trg_offsets );
            res["trigGTD"]   = py::make_tuple( trg_offsets, trg_data );
            break;
        }

        case FieldID::CGEM: {
            py::dict cgem_data;
            cgem_data["m_intId"]         = make_array( m_cgem_data.id );
            cgem_data["m_chargeChannel"] = make_array( m_cgem_data.adc );
            cgem_data["m_timeChannel"]   = make_array( m_cgem_data.tdc );
            cgem_data["m_time_ns"]       = make_array( m_cgem_data.time );
            cgem_data["m_charge_fc"]     = make_array( m_cgem_data.charge );

            auto cgem_offsets = make_array( m_cgem_offsets );
            res["cgem"]       = py::make_tuple( cgem_offsets, cgem_data );
            break;
        }

        case FieldID::HLT: {
            py::dict hlt_data;
            hlt_data["m_offsets"] = make_array( m_hlt_offsets );
            hlt_data["m_nMdc"]    = make_array( m_hlt_data.n_mdc );
            hlt_data["m_nTof"]    = make_array( m_hlt_data.n_tof );
            hlt_data["m_nEmc"]    = make_array( m_hlt_data.n_emc );
            hlt_data["m_nMuc"]    = make_array( m_hlt_data.n_muc );
            hlt_data["m_words"]   = make_array( m_hlt_data.words );

            res["hlt"] = hlt_data;
            break;
        }

        case FieldID::ZDD: {
            py::dict zdd_data;
            zdd_data["m_channelOffsets"] = make_array( m_zdd_offsets );
            zdd_data["m_boardId"]        = make_array( m_zdd_data.board_id );
            zdd_data["m_counter"]        = make_array( m_zdd_data.counter );
            zdd_data["m_timeTag"]        = make_array( m_zdd_data.time_tag );
            zdd_data["m_chId"]           = make_array( m_zdd_data.ch_id );
            zdd_data["m_scanCode"]       = make_array( m_zdd_data.scan_code );
            zdd_data["m_fragOffsets"]    = make_array( m_zdd_frag_offsets );
            zdd_data["m_startIndex"]     = make_array( m_zdd_data.start_index );
            zdd_data["m_length"]         = make_array( m_zdd_data.length );
            zdd_data["m_sampleOffsets"]  = make_array( m_zdd_sample_offsets );
            zdd_data["m_samples"]        = make_array( m_zdd_data.samples );

            res["zdd"] = zdd_data;
            break;
        }

        case FieldID::McParticle: {
            py::dict mcp_data;
            mcp_data["m_trackIndex"]       = make_array( m_mcp_data.track_index );
            mcp_data["m_particleProperty"] = make_array( m_mcp_data.particle_property );
            mcp_data["m_statusFlags"]      = make_array( m_mcp_data.status_flags );
            mcp_data["m_vertexIndex0"]     = make_array( m_mcp_data.vertex_index0 );
            mcp_data["m_vertexIndex1"]     = make_array( m_mcp_data.vertex_index1 );
            mcp_data["m_px"]               = make_array( m_mcp_data.px );
            mcp_data["m_py"]               = make_array( m_mcp_data.py );
            mcp_data["m_pz"]               = make_array( m_mcp_data.pz );
            mcp_data["m_energy"]           = make_array( m_mcp_data.energy );
            mcp_data["m_vx"]               = make_array( m_mcp_data.vx );
            mcp_data["m_vy"]               = make_array( m_mcp_data.vy );
            mcp_data["m_vz"]               = make_array( m_mcp_data.vz );
            mcp_data["m_vt"]               = make_array( m_mcp_data.vt );
            mcp_data["m_fvx"]              = make_array( m_mcp_data.fvx );
            mcp_data["m_fvy"]              = make_array( m_mcp_data.fvy );
            mcp_data["m_fvz"]              = make_array( m_mcp_data.fvz );
            mcp_data["m_fvt"]              = make_array( m_mcp_data.fvt );

            res["mc"] = py::make_tuple( make_array( m_mcp_offsets ), mcp_data );
            break;
        }
        }
    }

    return res;
}

py::dict py_read_bes_raw( py::array_t<uint32_t> data, vector<string> fields,
                          map<string, py::array> info_tables, uint64_t ets_t2 ) {
    RawBinaryParser parser( data, fields, info_tables, ets_t2 );

    {
        py::gil_scoped_release release;
        parser.parse_all();
    }

    return parser.arrays();
}
