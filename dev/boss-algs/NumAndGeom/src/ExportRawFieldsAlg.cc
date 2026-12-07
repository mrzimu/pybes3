#include <GaudiKernel/Algorithm.h>
#include <GaudiKernel/NTuple.h>
#include <GaudiKernel/SmartDataPtr.h>

#include <EventModel/EventHeader.h>
#include <EventModel/EventModel.h>
#include <HltEvent/HltRaw.h>
#include <Identifier/HltID.h>
#include <LumiDigi/LumiDigi.h>
#include <McTruth/McParticle.h>
#include <MdcRawEvent/MdcDigi.h>
#include <TofRawEvent/TofDigi.h>
#include <ZddEvent/ZddBoard.h>
#include <ZddEvent/ZddChannel.h>
#include <ZddEvent/ZddEvent.h>

#include <cstdint>

/**
 * Export the raw-event fields that pybes3 decodes from a raw file, so that the
 * Python reader can be compared against BOSS on the same input.
 *
 * The detector digis and TrigGTD are covered by ExportTestRawDataAlg; this
 * algorithm adds the event header extras, LumiDigi, HltRaw, ZddEvent and
 * McParticleCol. Only the collections that BOSS exposes through the transient
 * data store can be exported: lvl1_trigger_type and lvl2_trigger_info are not
 * stored by RawDataInputSvc and therefore have no BOSS reference here.
 */
class ExportRawFieldsAlg : public Algorithm {
  private:
    /// Event header
    NTuple::Tuple* m_tuple_header;
    NTuple::Item<uint32_t> m_evt_no;
    NTuple::Item<uint32_t> m_run_no;
    NTuple::Item<uint32_t> m_time;
    NTuple::Item<uint32_t> m_flag1;
    NTuple::Item<uint32_t> m_flag2;
    NTuple::Item<unsigned long long> m_ets_t1;
    NTuple::Item<unsigned long long> m_ets_t2;
    NTuple::Item<uint32_t> m_ef_word1;
    NTuple::Item<uint32_t> m_ef_word2;
    NTuple::Item<uint32_t> m_ef_word3;
    NTuple::Item<uint32_t> m_ef_word4;
    NTuple::Item<uint32_t> m_ef_algorithm;
    NTuple::Item<uint32_t> m_ef_criteria;

    /// MdcDigiCol
    NTuple::Tuple* m_tuple_mdc;
    NTuple::Item<int> m_mdc_index;
    NTuple::Array<uint32_t> m_mdc_id;
    NTuple::Array<uint32_t> m_mdc_time;
    NTuple::Array<uint32_t> m_mdc_charge;
    NTuple::Array<uint32_t> m_mdc_overflow;

    /// LumiDigiCol
    NTuple::Tuple* m_tuple_lumi;
    NTuple::Item<int> m_lumi_index;
    NTuple::Array<uint32_t> m_lumi_id;
    NTuple::Array<uint32_t> m_lumi_time;
    NTuple::Array<uint32_t> m_lumi_charge;
    NTuple::Array<uint32_t> m_lumi_overflow;

    /// HltRawCol, the five event-filter digis are excluded
    NTuple::Tuple* m_tuple_hlt;
    NTuple::Item<int> m_hlt_index;
    NTuple::Array<uint32_t> m_hlt_words;

    /// ZddEvent, flattened to one row per channel
    NTuple::Tuple* m_tuple_zdd;
    NTuple::Item<int> m_zdd_index;
    NTuple::Array<uint32_t> m_zdd_board_id;
    NTuple::Array<uint32_t> m_zdd_counter;
    NTuple::Array<uint32_t> m_zdd_time_tag;
    NTuple::Array<uint32_t> m_zdd_ch_id;
    NTuple::Array<int> m_zdd_scan_code;
    NTuple::Array<int> m_zdd_n_fragment;
    NTuple::Array<int> m_zdd_n_sample;

    /// McParticleCol
    NTuple::Tuple* m_tuple_mc;
    NTuple::Item<int> m_mc_index;
    NTuple::Array<int> m_mc_track_index;
    NTuple::Array<int> m_mc_vertex_index0;
    NTuple::Array<int> m_mc_vertex_index1;
    NTuple::Array<int> m_mc_particle_property;
    NTuple::Array<uint32_t> m_mc_status_flags;
    NTuple::Array<double> m_mc_px;
    NTuple::Array<double> m_mc_py;
    NTuple::Array<double> m_mc_pz;
    NTuple::Array<double> m_mc_energy;
    NTuple::Array<double> m_mc_vx;
    NTuple::Array<double> m_mc_vy;
    NTuple::Array<double> m_mc_vz;
    NTuple::Array<double> m_mc_vt;
    NTuple::Array<double> m_mc_fvx;
    NTuple::Array<double> m_mc_fvy;
    NTuple::Array<double> m_mc_fvz;
    NTuple::Array<double> m_mc_fvt;

    static constexpr int MAX_MDC_DIGI  = 20000;
    static constexpr int MAX_LUMI      = 100;
    static constexpr int MAX_HLT_WORDS = 2048;
    static constexpr int MAX_ZDD_CHAN  = 256;
    static constexpr int MAX_MC_PART   = 1000;

  public:
    using Algorithm::Algorithm;

    StatusCode initialize() override {
        /// Event header
        NTuplePtr nt_header( ntupleSvc(), "FILE1/evt_header" );
        if ( nt_header ) m_tuple_header = nt_header;
        else
        {
            m_tuple_header =
                ntupleSvc()->book( "FILE1/evt_header", CLID_ColumnWiseTuple, "event header" );
            if ( !m_tuple_header )
            {
                error() << "Cannot book ntuple for evt_header" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_header->addItem( "evt_no", m_evt_no ).ignore();
            m_tuple_header->addItem( "run_no", m_run_no ).ignore();
            m_tuple_header->addItem( "time", m_time ).ignore();
            m_tuple_header->addItem( "flag1", m_flag1 ).ignore();
            m_tuple_header->addItem( "flag2", m_flag2 ).ignore();
            m_tuple_header->addItem( "etsT1", m_ets_t1 ).ignore();
            m_tuple_header->addItem( "etsT2", m_ets_t2 ).ignore();
            m_tuple_header->addItem( "ef_word1", m_ef_word1 ).ignore();
            m_tuple_header->addItem( "ef_word2", m_ef_word2 ).ignore();
            m_tuple_header->addItem( "ef_word3", m_ef_word3 ).ignore();
            m_tuple_header->addItem( "ef_word4", m_ef_word4 ).ignore();
            m_tuple_header->addItem( "ef_algorithm", m_ef_algorithm ).ignore();
            m_tuple_header->addItem( "ef_criteria", m_ef_criteria ).ignore();
        }

        /// MdcDigiCol
        NTuplePtr nt_mdc( ntupleSvc(), "FILE1/mdc" );
        if ( nt_mdc ) m_tuple_mdc = nt_mdc;
        else
        {
            m_tuple_mdc = ntupleSvc()->book( "FILE1/mdc", CLID_ColumnWiseTuple, "MDC digi" );
            if ( !m_tuple_mdc )
            {
                error() << "Cannot book ntuple for mdc" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_mdc->addItem( "index", m_mdc_index, 0, MAX_MDC_DIGI ).ignore();
            m_tuple_mdc->addIndexedItem( "m_intId", m_mdc_index, m_mdc_id ).ignore();
            m_tuple_mdc->addIndexedItem( "m_timeChannel", m_mdc_index, m_mdc_time ).ignore();
            m_tuple_mdc->addIndexedItem( "m_chargeChannel", m_mdc_index, m_mdc_charge )
                .ignore();
            m_tuple_mdc->addIndexedItem( "m_overflow", m_mdc_index, m_mdc_overflow ).ignore();
        }

        /// LumiDigiCol
        NTuplePtr nt_lumi( ntupleSvc(), "FILE1/lumi" );
        if ( nt_lumi ) m_tuple_lumi = nt_lumi;
        else
        {
            m_tuple_lumi =
                ntupleSvc()->book( "FILE1/lumi", CLID_ColumnWiseTuple, "lumi digi" );
            if ( !m_tuple_lumi )
            {
                error() << "Cannot book ntuple for lumi" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_lumi->addItem( "index", m_lumi_index, 0, MAX_LUMI ).ignore();
            m_tuple_lumi->addIndexedItem( "m_intId", m_lumi_index, m_lumi_id ).ignore();
            m_tuple_lumi->addIndexedItem( "m_timeChannel", m_lumi_index, m_lumi_time )
                .ignore();
            m_tuple_lumi->addIndexedItem( "m_chargeChannel", m_lumi_index, m_lumi_charge )
                .ignore();
            m_tuple_lumi->addIndexedItem( "m_overflow", m_lumi_index, m_lumi_overflow )
                .ignore();
        }

        /// HltRawCol
        NTuplePtr nt_hlt( ntupleSvc(), "FILE1/hlt" );
        if ( nt_hlt ) m_tuple_hlt = nt_hlt;
        else
        {
            m_tuple_hlt = ntupleSvc()->book( "FILE1/hlt", CLID_ColumnWiseTuple, "HLT raw" );
            if ( !m_tuple_hlt )
            {
                error() << "Cannot book ntuple for hlt" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_hlt->addItem( "index", m_hlt_index, 0, MAX_HLT_WORDS ).ignore();
            m_tuple_hlt->addIndexedItem( "m_words", m_hlt_index, m_hlt_words ).ignore();
        }

        /// ZddEvent
        NTuplePtr nt_zdd( ntupleSvc(), "FILE1/zdd" );
        if ( nt_zdd ) m_tuple_zdd = nt_zdd;
        else
        {
            m_tuple_zdd = ntupleSvc()->book( "FILE1/zdd", CLID_ColumnWiseTuple, "ZDD" );
            if ( !m_tuple_zdd )
            {
                error() << "Cannot book ntuple for zdd" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_zdd->addItem( "index", m_zdd_index, 0, MAX_ZDD_CHAN ).ignore();
            m_tuple_zdd->addIndexedItem( "m_boardId", m_zdd_index, m_zdd_board_id ).ignore();
            m_tuple_zdd->addIndexedItem( "m_counter", m_zdd_index, m_zdd_counter ).ignore();
            m_tuple_zdd->addIndexedItem( "m_timeTag", m_zdd_index, m_zdd_time_tag ).ignore();
            m_tuple_zdd->addIndexedItem( "m_chId", m_zdd_index, m_zdd_ch_id ).ignore();
            m_tuple_zdd->addIndexedItem( "m_scanCode", m_zdd_index, m_zdd_scan_code ).ignore();
            m_tuple_zdd->addIndexedItem( "m_nFragment", m_zdd_index, m_zdd_n_fragment )
                .ignore();
            m_tuple_zdd->addIndexedItem( "m_nSample", m_zdd_index, m_zdd_n_sample ).ignore();
        }

        /// McParticleCol
        NTuplePtr nt_mc( ntupleSvc(), "FILE1/mc" );
        if ( nt_mc ) m_tuple_mc = nt_mc;
        else
        {
            m_tuple_mc = ntupleSvc()->book( "FILE1/mc", CLID_ColumnWiseTuple, "MC particles" );
            if ( !m_tuple_mc )
            {
                error() << "Cannot book ntuple for mc" << endmsg;
                return StatusCode::FAILURE;
            }

            m_tuple_mc->addItem( "index", m_mc_index, 0, MAX_MC_PART ).ignore();
            m_tuple_mc->addIndexedItem( "m_trackIndex", m_mc_index, m_mc_track_index )
                .ignore();
            m_tuple_mc->addIndexedItem( "m_vertexIndex0", m_mc_index, m_mc_vertex_index0 )
                .ignore();
            m_tuple_mc->addIndexedItem( "m_vertexIndex1", m_mc_index, m_mc_vertex_index1 )
                .ignore();
            m_tuple_mc
                ->addIndexedItem( "m_particleProperty", m_mc_index, m_mc_particle_property )
                .ignore();
            m_tuple_mc->addIndexedItem( "m_statusFlags", m_mc_index, m_mc_status_flags )
                .ignore();
            m_tuple_mc->addIndexedItem( "m_px", m_mc_index, m_mc_px ).ignore();
            m_tuple_mc->addIndexedItem( "m_py", m_mc_index, m_mc_py ).ignore();
            m_tuple_mc->addIndexedItem( "m_pz", m_mc_index, m_mc_pz ).ignore();
            m_tuple_mc->addIndexedItem( "m_energy", m_mc_index, m_mc_energy ).ignore();
            m_tuple_mc->addIndexedItem( "m_vx", m_mc_index, m_mc_vx ).ignore();
            m_tuple_mc->addIndexedItem( "m_vy", m_mc_index, m_mc_vy ).ignore();
            m_tuple_mc->addIndexedItem( "m_vz", m_mc_index, m_mc_vz ).ignore();
            m_tuple_mc->addIndexedItem( "m_vt", m_mc_index, m_mc_vt ).ignore();
            m_tuple_mc->addIndexedItem( "m_fvx", m_mc_index, m_mc_fvx ).ignore();
            m_tuple_mc->addIndexedItem( "m_fvy", m_mc_index, m_mc_fvy ).ignore();
            m_tuple_mc->addIndexedItem( "m_fvz", m_mc_index, m_mc_fvz ).ignore();
            m_tuple_mc->addIndexedItem( "m_fvt", m_mc_index, m_mc_fvt ).ignore();
        }

        return StatusCode::SUCCESS;
    }

    StatusCode execute() override {
        /// Event header
        SmartDataPtr<Event::EventHeader> header( eventSvc(), EventModel::EventHeader );
        if ( !header )
        {
            error() << "Cannot retrieve " << EventModel::EventHeader << endmsg;
            return StatusCode::FAILURE;
        }

        m_evt_no = header->eventNumber();
        m_run_no = header->runNumber();
        m_time   = header->time();
        m_flag1  = header->flag1();
        m_flag2  = header->flag2();
        m_ets_t1 = header->etsT1();
        m_ets_t2 = header->etsT2();

        /// Event-filter words from the beginning of HltRawCol
        uint32_t ef1   = 0;
        m_ef_word1     = 0;
        m_ef_word3     = 0;
        m_ef_word4     = 0;
        m_ef_algorithm = 0;
        m_ef_criteria  = 0;

        m_hlt_index = 0;
        SmartDataPtr<HltRawCol> hltCol( eventSvc(), EventModel::Hlt::HltRawCol );
        if ( hltCol )
        {
            for ( auto digi : *hltCol )
            {
                Identifier id = digi->identify();
                if ( HltID::is_eventtype( id ) ) { m_ef_word1 = digi->getIntChannel(); }
                else if ( HltID::is_algorithm( id ) )
                {
                    m_ef_algorithm = digi->getIntChannel();
                    ef1 |= m_ef_algorithm & 0xFF;
                }
                else if ( HltID::is_criteria( id ) )
                {
                    // unPack() shifts the criteria word right by 8 bits
                    m_ef_criteria = digi->getIntChannel();
                    ef1 |= ( m_ef_criteria << 8 ) & 0xFFFFFF00;
                }
                else if ( HltID::is_version( id ) ) { m_ef_word3 = digi->getIntChannel(); }
                else if ( HltID::is_energy( id ) ) { m_ef_word4 = digi->getIntChannel(); }
                else if ( m_hlt_index < MAX_HLT_WORDS )
                {
                    m_hlt_words[m_hlt_index] = digi->getIntChannel();
                    ++m_hlt_index;
                }
            }
        }
        m_ef_word2 = ef1;
        m_tuple_header->write().ignore();

        /// MdcDigiCol
        m_mdc_index = 0;
        SmartDataPtr<MdcDigiCol> mdcCol( eventSvc(), EventModel::Digi::MdcDigiCol );
        if ( mdcCol )
        {
            for ( auto digi : *mdcCol )
            {
                if ( m_mdc_index >= MAX_MDC_DIGI ) break;
                m_mdc_id[m_mdc_index]       = digi->getIntId();
                m_mdc_time[m_mdc_index]     = digi->getTimeChannel();
                m_mdc_charge[m_mdc_index]   = digi->getChargeChannel();
                m_mdc_overflow[m_mdc_index] = digi->getOverflow();
                ++m_mdc_index;
            }
        }
        m_tuple_mdc->write().ignore();

        /// LumiDigiCol is created and filled by the TOF converter, so the
        /// TOF collection has to be read first.
        SmartDataPtr<TofDigiCol> tofCol( eventSvc(), EventModel::Digi::TofDigiCol );
        m_lumi_index        = 0;
        DataObject* lumiObj = nullptr;
        if ( eventSvc()->findObject( EventModel::Digi::LumiDigiCol, lumiObj ).isSuccess() &&
             lumiObj )
        {
            auto* lumiCol = dynamic_cast<LumiDigiCol*>( lumiObj );
            if ( lumiCol )
            {
                for ( auto digi : *lumiCol )
                {
                    if ( m_lumi_index >= MAX_LUMI ) break;
                    m_lumi_id[m_lumi_index]       = digi->getIntId();
                    m_lumi_time[m_lumi_index]     = digi->getTimeChannel();
                    m_lumi_charge[m_lumi_index]   = digi->getChargeChannel();
                    m_lumi_overflow[m_lumi_index] = digi->getOverflow();
                    ++m_lumi_index;
                }
            }
        }
        m_tuple_lumi->write().ignore();

        m_tuple_hlt->write().ignore();

        /// ZddEvent
        m_zdd_index = 0;
        SmartDataPtr<Event::ZddEvent> zddEvt( eventSvc(), EventModel::Zdd::ZddEvent );
        if ( zddEvt )
        {
            for ( auto board : zddEvt->boards() )
            {
                for ( auto channel : board->channels() )
                {
                    if ( m_zdd_index >= MAX_ZDD_CHAN ) break;

                    int n_sample = 0;
                    for ( const auto& frag : channel->fragments() ) n_sample += frag.length;

                    m_zdd_board_id[m_zdd_index]   = board->getBoardId();
                    m_zdd_counter[m_zdd_index]    = board->getCounter();
                    m_zdd_time_tag[m_zdd_index]   = board->getTimeTag();
                    m_zdd_ch_id[m_zdd_index]      = channel->getChId();
                    m_zdd_scan_code[m_zdd_index]  = channel->getScanCode();
                    m_zdd_n_fragment[m_zdd_index] = int( channel->fragments().size() );
                    m_zdd_n_sample[m_zdd_index]   = n_sample;
                    ++m_zdd_index;
                }
            }
        }
        m_tuple_zdd->write().ignore();

        /// McParticleCol
        m_mc_index = 0;
        SmartDataPtr<Event::McParticleCol> mcCol( eventSvc(), EventModel::MC::McParticleCol );
        if ( mcCol )
        {
            for ( auto particle : *mcCol )
            {
                if ( m_mc_index >= MAX_MC_PART ) break;

                m_mc_track_index[m_mc_index]       = particle->trackIndex();
                m_mc_vertex_index0[m_mc_index]     = particle->vertexIndex0();
                m_mc_vertex_index1[m_mc_index]     = particle->vertexIndex1();
                m_mc_particle_property[m_mc_index] = particle->particleProperty();
                m_mc_status_flags[m_mc_index]      = particle->statusFlags();
                m_mc_px[m_mc_index]                = particle->initialFourMomentum().px();
                m_mc_py[m_mc_index]                = particle->initialFourMomentum().py();
                m_mc_pz[m_mc_index]                = particle->initialFourMomentum().pz();
                m_mc_energy[m_mc_index]            = particle->initialFourMomentum().e();
                m_mc_vx[m_mc_index]                = particle->initialPosition().x();
                m_mc_vy[m_mc_index]                = particle->initialPosition().y();
                m_mc_vz[m_mc_index]                = particle->initialPosition().z();
                m_mc_vt[m_mc_index]                = particle->initialPosition().t();
                m_mc_fvx[m_mc_index]               = particle->finalPosition().x();
                m_mc_fvy[m_mc_index]               = particle->finalPosition().y();
                m_mc_fvz[m_mc_index]               = particle->finalPosition().z();
                m_mc_fvt[m_mc_index]               = particle->finalPosition().t();
                ++m_mc_index;
            }
        }
        m_tuple_mc->write().ignore();

        return StatusCode::SUCCESS;
    }
};

DECLARE_COMPONENT( ExportRawFieldsAlg )
