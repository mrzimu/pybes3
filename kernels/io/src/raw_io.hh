#pragma once

#include <pybind11/numpy.h>
#include <pybind11/pybind11.h>
#include <pybind11/pytypes.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "root_io.hh"

namespace py = pybind11;
using namespace std;

class RawBinaryParser {
    enum RawFlag : uint32_t {
        FILE_START      = 0x1234AAAA,
        FILE_NAME       = 0x1234AABB,
        RUN_PARAMS      = 0x1234BBBB,
        DATA_SEPERATOR  = 0x1234CCCC,
        FILE_END_HEADER = 0x1234DDDD,
        FILE_END_TAIL   = 0x1234EEEE,

        FULL_EVENT   = 0xAA1234AA,
        SUB_DETECTOR = 0xBB1234BB,
        ROS          = 0xCC1234CC,
        ROB          = 0xDD1234DD,
        ROD          = 0xEE1234EE,
    };

    enum FieldID : uint32_t {
        MDC        = 0xA1,
        TOF        = 0xA2,
        EMC        = 0xA3,
        MUC        = 0xA4,
        TrigGTD    = 0xA5,
        ZDD        = 0xA6,
        MRPC       = 0xA7,
        CGEM       = 0xA8,
        HLT        = 0x7C,
        McParticle = 0xF1,
    };

    const set<uint32_t> field_ids = {
        FieldID::MDC,  FieldID::TOF,  FieldID::EMC, FieldID::MUC, FieldID::TrigGTD,
        FieldID::MRPC, FieldID::CGEM, FieldID::ZDD, FieldID::HLT, FieldID::McParticle,
    };

    map<string, const uint32_t> field_name_to_id = {
        { "cgem", FieldID::CGEM },       { "mdc", FieldID::MDC }, { "tof", FieldID::TOF },
        { "lumi", FieldID::TOF },        { "emc", FieldID::EMC }, { "muc", FieldID::MUC },
        { "trigGTD", FieldID::TrigGTD }, { "hlt", FieldID::HLT }, { "zdd", FieldID::ZDD },
        { "mc", FieldID::McParticle },
    };

    // (21 x 8 + 4) x 64 for 21 fully used gemrocs, 8 tigers per gemroc, 64 channels per tiger,
    // plus 4 extra tigers for partial used gemroc.
    static constexpr size_t CGEM_N_ELEC_STRIPS = 11008;

  public:
    RawBinaryParser( vector<string> fields, map<string, py::array> info_tables,
                     uint64_t ets_t2 = 0 )
        : m_data_start( nullptr )
        , m_data_end( nullptr )
        , m_cursor( nullptr )
        , m_ets_t2( ets_t2 ) {

        // The table pointers below refer to buffers owned by these arrays, so the
        // parser holds its own references for as long as it lives.
        m_info_tables = info_tables;

        /* Initialize CGEM table */
        auto np_layer      = info_tables["cgem_layer"].cast<py::array_t<uint8_t>>();
        auto np_sheet      = info_tables["cgem_sheet"].cast<py::array_t<uint8_t>>();
        auto np_strip_type = info_tables["cgem_strip_type"].cast<py::array_t<uint8_t>>();
        auto np_strip      = info_tables["cgem_strip"].cast<py::array_t<uint16_t>>();
        auto np_const      = info_tables["cgem_constant"].cast<py::array_t<double>>();
        auto np_slope      = info_tables["cgem_slope"].cast<py::array_t<double>>();
        auto np_digi_id    = info_tables["cgem_digi_id"].cast<py::array_t<uint32_t>>();

        // check shape
        bool check_shape = true;

        check_shape = check_shape && np_layer.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_sheet.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_strip_type.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_strip.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_const.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_slope.size() == CGEM_N_ELEC_STRIPS;
        check_shape = check_shape && np_digi_id.size() == CGEM_N_ELEC_STRIPS;
        if ( !check_shape )
        {
            throw runtime_error(
                "Invalid CGEM table: expecting arrays of size " +
                to_string( CGEM_N_ELEC_STRIPS ) + ", get: " + to_string( np_layer.size() ) +
                ", " + to_string( np_sheet.size() ) + ", " +
                to_string( np_strip_type.size() ) + ", " + to_string( np_strip.size() ) +
                ", " + to_string( np_const.size() ) + ", " + to_string( np_slope.size() ) +
                ", " + to_string( np_digi_id.size() ) );
        }

        // assign to table
        m_cgem_table.idx_to_layer      = static_cast<uint8_t*>( np_layer.request().ptr );
        m_cgem_table.idx_to_sheet      = static_cast<uint8_t*>( np_sheet.request().ptr );
        m_cgem_table.idx_to_strip_type = static_cast<uint8_t*>( np_strip_type.request().ptr );
        m_cgem_table.idx_to_strip      = static_cast<uint16_t*>( np_strip.request().ptr );
        m_cgem_table.idx_to_const      = static_cast<double*>( np_const.request().ptr );
        m_cgem_table.idx_to_slope      = static_cast<double*>( np_slope.request().ptr );
        m_cgem_table.idx_to_digi_id    = static_cast<uint32_t*>( np_digi_id.request().ptr );

        /* Initialize REID to TEID tables */
        auto np_mdc_reid_to_teid = info_tables["mdc_re2te"].cast<py::array_t<uint32_t>>();
        auto np_tof_reid_to_teid = info_tables["tof_re2te"].cast<py::array_t<uint32_t>>();
        auto np_emc_reid_to_teid = info_tables["emc_re2te"].cast<py::array_t<uint32_t>>();
        auto np_muc_reid_to_teid = info_tables["muc_re2te"].cast<py::array_t<uint32_t>>();
        auto np_muc_strsqc       = info_tables["muc_strsqc"].cast<py::array_t<uint32_t>>();

        // check shape
        check_shape = true;
        check_shape = check_shape && np_mdc_reid_to_teid.size() == 16384;
        check_shape = check_shape && np_tof_reid_to_teid.size() == 16384;
        check_shape = check_shape && np_emc_reid_to_teid.size() == 8192;
        check_shape = check_shape && np_muc_reid_to_teid.size() == 1024;
        check_shape = check_shape && np_muc_strsqc.size() == 1024;
        if ( !check_shape )
        {
            throw runtime_error(
                "Invalid REID to TEID table: expecting arrays of size 16384, get: " +
                to_string( np_mdc_reid_to_teid.size() ) );
        }

        // assign to table
        m_re2te.mdc  = static_cast<uint32_t*>( np_mdc_reid_to_teid.request().ptr );
        m_re2te.tof  = static_cast<uint32_t*>( np_tof_reid_to_teid.request().ptr );
        m_re2te.emc  = static_cast<uint32_t*>( np_emc_reid_to_teid.request().ptr );
        m_re2te.muc  = static_cast<uint32_t*>( np_muc_reid_to_teid.request().ptr );
        m_muc_strsqc = static_cast<uint32_t*>( np_muc_strsqc.request().ptr );

        /* set target fields */
        for ( auto& field_name : fields )
        {
            // The event header belongs to the event fragment header, not to a
            // sub-detector, so it has neither a field id nor an offset.
            if ( field_name == "header" )
            {
                m_emit_header = true;
                m_requested_fields.insert( field_name );
                continue;
            }

            if ( field_name_to_id.find( field_name ) == field_name_to_id.end() )
                throw runtime_error( "Invalid field name: " + field_name );

            auto field_id = field_name_to_id[field_name];
            m_active_field_ids.insert( field_id );
            m_requested_fields.insert( field_name );

            if ( field_name == "tof" ) m_active_field_ids.insert( FieldID::MRPC );
        }
    }

    RawBinaryParser( py::array_t<uint32_t> data, vector<string> fields,
                     map<string, py::array> info_tables, uint64_t ets_t2 = 0 )
        : RawBinaryParser( std::move( fields ), std::move( info_tables ), ets_t2 ) {
        auto* begin = static_cast<const uint32_t*>( data.request().ptr );
        set_range( begin, begin + data.size() );
    }

    /**
     * T2 of the last decoded ETS block, kept across events like BOSS does.
     */
    uint64_t ets_t2() const { return m_ets_t2; }

    /**
     * Point the parser at one event and reset its cursor.
     */
    void set_range( const uint32_t* begin, const uint32_t* end ) {
        m_data_start = begin;
        m_data_end   = end;
        m_cursor     = begin;
    }

    /**
     * Record the initial offsets of every active field.
     *
     * Must be called once before the first read_one(), so that the offset arrays
     * hold one more entry than there are parsed events.
     */
    void begin() { fill_offsets(); }

    /**
     * Parse one event from the current range into the output buffers.
     */
    void read_one();

    /**
     * Parse every event of the current range.
     */
    void parse_all();

    py::dict arrays();

  private:
    uint32_t read();
    void read( size_t n, uint32_t* data );

    void skip();
    void skip( size_t n );

    void fill_offsets();

    uint32_t read_field();
    vector<uint32_t>& get_field_data( const uint32_t field_id );

    uint32_t read_ROS( const uint32_t field_id );
    uint32_t read_ROB( const uint32_t field_id );

    void read_data_from_buffers();
    void read_mdc_buffer();
    void read_tof_buffer();
    void read_emc_buffer();
    void read_muc_buffer();
    void read_trg_buffer();
    void read_cgem_buffer();
    void read_ets_buffer();
    void read_hlt_buffer();
    void read_zdd_buffer();
    void read_mc_particle_buffer();

    // lookup tables whose buffers the pointers below refer into
    map<string, py::array> m_info_tables;

    // binary data
    const uint32_t* m_data_start;
    const uint32_t* m_data_end;
    const uint32_t* m_cursor;

    // parsed data
    set<uint32_t> m_active_field_ids;
    set<string> m_requested_fields;

    // HV status of the current event, same encoding as EventHeader::flag1()
    uint32_t m_flag1{ 0 };

    // Run number of the current event, used by the MDC fixes and the ETS decode
    uint32_t m_run_no{ 0 };

    // Whether the event header is requested; when it is not, the header buffers
    // are left empty.
    bool m_emit_header{ false };

    // ETS T2 persists across events, like the function-local static in BOSS
    uint64_t m_ets_t2{ 0 };

    // reid to teid tables
    struct {
        uint32_t* mdc{ nullptr };
        uint32_t* tof{ nullptr };
        uint32_t* emc{ nullptr };
        uint32_t* muc{ nullptr };
    } m_re2te;

    // buffers for current event
    struct {
        vector<uint32_t> mdc{};
        vector<uint32_t> tof{};
        vector<uint32_t> emc{};
        vector<uint32_t> muc{};
        vector<vector<uint32_t>> trg{};
        vector<vector<uint32_t>> ets{};
        vector<uint32_t> mrpc{};
        vector<uint32_t> cgem{};
        vector<uint32_t> hlt{};
        vector<uint32_t> zdd{};
        vector<uint32_t> mcp{};

        void clear() {
            mdc.clear();
            tof.clear();
            emc.clear();
            muc.clear();
            trg.clear();
            ets.clear();
            mrpc.clear();
            cgem.clear();
            hlt.clear();
            zdd.clear();
            mcp.clear();
        }
    } m_buffers;

    /* Event Header*/
    struct {
        SharedVector<uint32_t> evt_time{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> evt_no{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> run_no{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> l1_id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> evt_tag1{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> evt_tag2{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> evt_tag3{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> evt_tag4{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> l1_trigger_type{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> l2_trigger_info{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> flag1{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> ef_event_type{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> ef_algorithm{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> ef_criteria{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> ef_version{ make_shared_vector<uint32_t>() };
        SharedVector<double> ef_energy{ make_shared_vector<double>() };
        SharedVector<uint64_t> ets_t1{ make_shared_vector<uint64_t>() };
        SharedVector<uint64_t> ets_t2{ make_shared_vector<uint64_t>() };
    } m_evt_header_data;

    /* MDC */
    SharedVector<uint32_t> m_mdc_offsets{ make_shared_vector<uint32_t>() };
    array<array<uint32_t, 4>, 16384> m_mdc_tags{};

    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> tdc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> adc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> overflow{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_mdc_data;

    inline void mdc_reverse_id( uint32_t& teid, array<uint32_t, 4>& tag, const uint32_t val1,
                                const uint32_t val2 ) {
        const uint32_t mask = 65528;
        if ( ( teid & mask ) == val1 )
        {
            teid = ( teid & ~mask ) | val2;
            tag[3] |= 0x10;
        }
        else if ( ( teid & mask ) == val2 )
        {
            teid = ( teid & ~mask ) | val1;
            tag[3] |= 0x10;
        }
    }

    /* TOF */
    SharedVector<uint32_t> m_tof_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> tdc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> adc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> overflow{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_tof_data;

    /* EMC */
    SharedVector<uint32_t> m_emc_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> tdc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> adc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> measure{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_emc_data;

    /* MUC */
    uint32_t* m_muc_strsqc{ nullptr };
    SharedVector<uint32_t> m_muc_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_muc_data;

    /* TrigGTD */
    SharedVector<uint32_t> m_trg_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> data_size{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> time_window{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> data_type{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_trg_data;

    /* LUMI */
    SharedVector<uint32_t> m_lumi_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> tdc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> adc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> overflow{ make_shared_vector<uint32_t>() };
        size_t size() const { return id->size(); }
    } m_lumi_data;

    /* CGEM */
    struct {
        uint8_t* idx_to_layer{ nullptr };
        uint8_t* idx_to_sheet{ nullptr };
        uint8_t* idx_to_strip_type{ nullptr };
        uint16_t* idx_to_strip{ nullptr };
        double* idx_to_const{ nullptr };
        double* idx_to_slope{ nullptr };
        uint32_t* idx_to_digi_id{ nullptr };
    } m_cgem_table;

    SharedVector<uint32_t> m_cgem_offsets{ make_shared_vector<uint32_t>() };

    struct {
        SharedVector<uint32_t> id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> adc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> tdc{ make_shared_vector<uint32_t>() };
        SharedVector<double> charge{ make_shared_vector<double>() };
        SharedVector<double> time{ make_shared_vector<double>() };
        size_t size() const { return id->size(); }
    } m_cgem_data;

    /* HLT */
    SharedVector<uint32_t> m_hlt_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> n_mdc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> n_tof{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> n_emc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> n_muc{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> words{ make_shared_vector<uint32_t>() };
        size_t size() const { return n_mdc->size(); }
    } m_hlt_data;

    /* ZDD */
    SharedVector<uint32_t> m_zdd_offsets{ make_shared_vector<uint32_t>() };
    SharedVector<uint32_t> m_zdd_frag_offsets{ make_shared_vector<uint32_t>( 1, 0 ) };
    SharedVector<uint32_t> m_zdd_sample_offsets{ make_shared_vector<uint32_t>( 1, 0 ) };
    struct {
        SharedVector<uint32_t> board_id{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> counter{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> time_tag{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> ch_id{ make_shared_vector<uint32_t>() };
        SharedVector<int32_t> scan_code{ make_shared_vector<int32_t>() };
        SharedVector<uint32_t> start_index{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> length{ make_shared_vector<uint32_t>() };
        SharedVector<uint8_t> samples{ make_shared_vector<uint8_t>() };
        size_t size() const { return board_id->size(); }
    } m_zdd_data;

    /* McParticle */
    SharedVector<uint32_t> m_mcp_offsets{ make_shared_vector<uint32_t>() };
    struct {
        SharedVector<uint32_t> track_index{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> particle_property{ make_shared_vector<uint32_t>() };
        SharedVector<uint32_t> status_flags{ make_shared_vector<uint32_t>() };
        SharedVector<int32_t> vertex_index0{ make_shared_vector<int32_t>() };
        SharedVector<int32_t> vertex_index1{ make_shared_vector<int32_t>() };
        SharedVector<double> px{ make_shared_vector<double>() };
        SharedVector<double> py{ make_shared_vector<double>() };
        SharedVector<double> pz{ make_shared_vector<double>() };
        SharedVector<double> energy{ make_shared_vector<double>() };
        SharedVector<double> vx{ make_shared_vector<double>() };
        SharedVector<double> vy{ make_shared_vector<double>() };
        SharedVector<double> vz{ make_shared_vector<double>() };
        SharedVector<double> vt{ make_shared_vector<double>() };
        SharedVector<double> fvx{ make_shared_vector<double>() };
        SharedVector<double> fvy{ make_shared_vector<double>() };
        SharedVector<double> fvz{ make_shared_vector<double>() };
        SharedVector<double> fvt{ make_shared_vector<double>() };
        size_t size() const { return track_index->size(); }
    } m_mcp_data;
};

py::dict py_read_bes_raw( py::array_t<uint32_t> data, vector<string> fields,
                          map<string, py::array> info_tables, uint64_t ets_t2 = 0 );
