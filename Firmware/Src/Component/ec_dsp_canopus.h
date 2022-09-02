/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

/**
 * @brief M200C-L, Inphi's low power, SD-FEC compatible coherent DSP.
 *
 */

#pragma once

#include "prj_common.h"
#include "ec_dsp.h"

#include "app_msa.h"
#include "app_debug.h"
#include "app_vio.h"
#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_debug.h"
#include "util_rtos.h"
#include <stdint.h>

#include "iphi_canopus_defines.h"
#include "iphi_canopus_api.h"


#define GPIO_ID_LINE 0
#define GPIO_ID_HOST 1

namespace ec {
namespace dsp {


class Canopus_DSP : public DSP {
    
    public:
    Canopus_DSP();
    ~Canopus_DSP() = default;
    static constexpr size_t MAX_BUFSIZ = 512;
    canopus::CanopusApi_arg_t arg_;
    canopus::CanopusApi_rsp_t rsp_;
    uint8_t trxbuf_[MAX_BUFSIZ];

    inline __attribute__((always_inline)) virtual void highlevel_request_response(size_t tsiz, size_t rsiz) {
        highlevel_request(tsiz);
        highlevel_response(rsiz);
    }
    uint16_t API_w(int len, uint8_t *tx); // public api(), for ddb


    void dsp_bring_up(); 
    // void dsp_power_up();
    // void dsp_power_down();
    bool step_start_dsp();
    uint8_t step_config_dsp();
    bool echo_test();
    bool fw_hitless_upgrade(uint16_t image_id);

    bool load_oha_fw(); 
    
    static bool avs_query_finished;
    void avs_init();
    static void avs();

    void protection_switch_over_timeout_issue();

    // Canopus APIs
    // 2.0 Host Egress Interface
    bool SetHostEgressLanePolarity(uint8_t polarity);
    canopus::IPHI_GetHostEgressLaneStatus_rsp_t *GetHostEgressLaneStatus(uint8_t lane, canopus::IPHI_GetHostEgressLaneStatus_rsp_t* data);
    canopus::IPHI_GetHostPulseResponse_rsp_t *GetHostPulseResponse(uint8_t lane, canopus::IPHI_GetHostPulseResponse_rsp_t *data);
    canopus::IPHI_GetHostRxStatus_rsp_t *GetHostRxStatus(uint8_t lane, canopus::IPHI_GetHostRxStatus_rsp_t *data);

    // 3.0 Host Ingress Interface
    bool SetHostIngressLanePolarity(uint8_t polarity);
    bool SetHostIngressLaneMute(uint8_t dual, uint8_t mute);
    canopus::IPHI_GetHostIngressLaneMute_rsp_t *GetHostIngressLaneMute(uint8_t dual, canopus::IPHI_GetHostIngressLaneMute_rsp_t *data);
    bool SetHostIngressFilterCoefficients(uint8_t lane, int16_t *coefficients, uint16_t low_eye, uint16_t high_eye);
    canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *GetHostIngressFilterCoefficients(uint8_t lane, canopus::IPHI_GetHostIngressFilterCoefficients_rsp_t *data);

    // 4.0 Line Egress Interface
    bool SetLineEgressLowSrLaneAttenuation(uint8_t, uint16_t);
    bool SetLineEgressLowSrFilterCoefficients(uint8_t, int16_t *);
    canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *GetLineEgressLowSrFilterCoefficients(uint8_t lane, canopus::IPHI_GetLineEgressLowSrFilterCoefficients_rsp_t *data);
    bool SetLineEgressLowSrLaneSkew(uint8_t, int16_t);
    bool SetLineEgressHighSrLaneSkew(uint8_t lane, int16_t skew);
    bool SetLineEgressHighSrPulseShaping(uint8_t lane, uint8_t roll_off_factor, uint8_t pulse_shaping_filter);
    canopus::IPHI_GetLineEgressHighSrPulseShaping_rsp_t *GetLineEgressHighSrPulseShaping(uint8_t lane, canopus::IPHI_GetLineEgressHighSrPulseShaping_rsp_t *data);
    
    bool SetLineEgressHighSrPreEmphasis(    uint8_t lane,
                                            uint8_t enable,
                                            int8_t coefficients_26,
                                            int8_t coefficients_27,
                                            int8_t coefficients_28,
                                            int8_t coefficients_29,
                                            int8_t coefficients_30,
                                            int8_t coefficients_31,
                                            int8_t coefficients_32);
    canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *GetLineEgressHighSrPreEmphasis(uint8_t lane, canopus::IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *data);
    bool SetLineEgressHighSrLaneAmplitude(uint8_t lane, uint16_t amplitude);
    bool SetLineEgressLaneMute(uint8_t lane, uint8_t mute); 
    bool SetLineEgressLanePolarity(uint8_t lane, uint8_t polarity); 

    // 5.0 Line Ingress Interface
    bool SetLineIngressSkew(uint8_t, int16_t);
    bool SetLineIngressFleCdRange(int32_t min_cd, int32_t max_cd);
    void SetLineIngressFleCdRangeWrapper();
    canopus::IPHI_GetLineIngressFleCdRange_rsp_t *GetLineIngressFleCdRange(canopus::IPHI_GetLineIngressFleCdRange_rsp_t *data);
    bool SetLineIngressBps(uint8_t window_h, uint8_t window_v, uint8_t bypass);
    canopus::IPHI_GetLineIngressBps_rsp_t *GetLineIngressBps(canopus::IPHI_GetLineIngressBps_rsp_t *data);
    bool SetLineIngressAgcConfig(uint8_t lane, uint8_t signal_ref, uint16_t signal_gain, uint16_t signal_max, uint16_t signal_min, uint8_t enable);
    bool SetLineIngressLosConfig(uint8_t lane, uint8_t signal_dn, uint8_t signal_up, uint8_t signal_high, uint8_t mode, uint8_t enable);
    void SetLineIngressAgcConfigWrapper();
    canopus::IPHI_GetLineIngressDspStatus_rsp_t *GetLineIngressDspStatus(canopus::IPHI_GetLineIngressDspStatus_rsp_t *data);
    canopus::IPHI_GetLineIngressAgcStatus_rsp_t *GetLineIngressAgcStatus(canopus::IPHI_GetLineIngressAgcStatus_rsp_t *data);
    bool ReStartLineIngressDsp(uint8_t action);

    // 6.1 Framer - Configuration 
    bool SetOtnOhpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t map_level, uint8_t hardware_pin_select,
                                            uint8_t ddeg_bus, uint8_t dtim_bus, uint8_t diae_bus, uint8_t dbiae_bus, 
                                            uint8_t dbdi_bus, uint8_t dltc_bus, uint8_t dais_bus, uint8_t doci_bus, 
                                            uint8_t dlck_bus, uint8_t dmsim, uint8_t dplm, uint8_t dcsf);
    bool SetOtnHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t otu_dloflane, uint8_t otu_dlol, uint8_t otu_dlof, uint8_t otu_dlom);
    bool SetOtnGmpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, 
                                                uint8_t odu_map1_dloflom, uint8_t odu_map2_dloflom, uint8_t gmp_host_dloomfi, 
                                                uint8_t gmp_map1_dloomfi, uint8_t gmp_map2_dloomfi);
    bool SetEthernetHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t pcs_align_status_n, 
                                                uint8_t pcs_lf_detected, uint8_t pcs_rf_detected, uint8_t pcs_hi_ber, uint8_t pcs_hi_ser,
                                                uint8_t pcs257_am_lock_n, uint8_t pcs66_block_lock_n, uint8_t pcs66_am_lock_n);

    bool SetFlexOHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, uint8_t flexo_dlol, uint8_t flexo_dlom, uint8_t flexo_dloflom, uint8_t flexo_drdi, uint8_t flexo_dgidm, uint8_t flexo_dpmm);
    bool SetFlexEHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t flexe_drdi, 
                                            uint8_t flexe_dgidm, uint8_t flexe_dpmm, uint8_t flexe_dlof, uint8_t flexe_dlom);
    
    bool SetEnableConsequentActions(uint8_t channel, uint8_t direction, uint8_t ca_enable);
    
    bool SetEthernetMaintenanceSignalConfig(uint8_t channel, uint8_t egress_maintenance_signal, uint8_t ingress_maintenance_signal);
    canopus::IPHI_GetEthernetMaintenanceSignalConfig_rsp_t *GetEthernetMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetEthernetMaintenanceSignalConfig_rsp_t *data);

    bool SetPcsMode(uint8_t channel, uint8_t mode);
    canopus::IPHI_GetPcsMode_rsp_t* GetPcsMode(uint8_t channel, canopus::IPHI_GetPcsMode_rsp_t* data);

    bool SetFlexoGroupConfig(uint8_t *channel_sync);
    void SetFlexoGroupConfigWrapper(uint16_t regv);
    bool SetOtnMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal);
    canopus::IPHI_GetOtnMaintenanceSignalConfig_rsp_t *GetOtnMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetOtnMaintenanceSignalConfig_rsp_t *data);
    bool SetFlexOMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal);
    canopus::IPHI_GetFlexOMaintenanceSignalConfig_rsp_t *GetFlexOMaintenanceSignalConfig(uint8_t channel, canopus::IPHI_GetFlexOMaintenanceSignalConfig_rsp_t *data);

    // 6.2 Framer - Overhead Processor
    bool SetOtnOhpSinkDdegThreshold(uint8_t channel, uint8_t map_level, uint8_t layer_level, uint32_t degraded_threshold, uint8_t accum_good_seconds, uint8_t accum_bad_seconds);
    canopus::IPHI_GetOtnOhpSinkDdegThreshold_rsp_t *GetOtnOhpSinkDdegThreshold(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpSinkDdegThreshold_rsp_t *data);
    canopus::IPHI_GetOtnOhpDmMode_rsp_t *GetOtnOhpDmMode(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, canopus::IPHI_GetOtnOhpDmMode_rsp_t *data);
    bool SetOtnOhpDmMode(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, uint8_t dm_mode);
    canopus::IPHI_RunOtnOhpDm_rsp_t *RunOtnOhpDm(uint8_t channel, uint8_t map_level, uint8_t dm_subfield, uint8_t dm_action, canopus::IPHI_RunOtnOhpDm_rsp_t *data);
    bool SetFlexOOhpSourceMode(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid, uint8_t avail);
    canopus::IPHI_GetFlexOOhpSourceMode_rsp_t *GetFlexOOhpSourceMode(uint8_t channel, canopus::IPHI_GetFlexOOhpSourceMode_rsp_t *data);

    canopus::IPHI_GetOtnOhpSourceTti_rsp_t *GetOtnOhpSourceTti(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSourceTti_rsp_t *data);
    bool SetOtnOhpSourceTti(uint8_t channel, uint8_t field_level, uint8_t map_level, uint8_t *tti_sapi, uint8_t *tti_dapi, uint8_t *tti_os, uint8_t enable);
    
    bool SetOtnOhpSourceCsf(uint8_t channel, uint8_t map_level, uint8_t csf_mode, uint8_t csf_override_value, uint8_t csf_override_enable);
    canopus::IPHI_GetOtnOhpSourceCsf_rsp_t *GetOtnOhpSourceCsf(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhpSourceCsf_rsp_t *data);

    canopus::IPHI_GetOtnOhpSinkTtiExpected_rsp_t *GetOtnOhpSinkTtiExpected(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSinkTtiExpected_rsp_t *data);
    bool SetOtnOhpSinkTtiExpected(uint8_t channel, uint8_t field_level, uint8_t map_level, uint8_t *tti_sapi_expected, uint8_t *tti_dapi_expected, uint8_t *tti_os_expected, uint16_t tti_sapi_expected_mask, uint16_t tti_dapi_expected_mask, uint32_t tti_os_expected_mask);
    canopus::IPHI_GetOtnOhpSinkTtiAccepted_rsp_t *GetOtnOhpSinkTtiAccepted(uint8_t channel, uint8_t field_level, uint8_t map_level, canopus::IPHI_GetOtnOhpSinkTtiAccepted_rsp_t *data);
    

    bool SetFlexOOhpSinkFieldsExpected(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid);
    canopus::IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t *GetFlexOOhpSinkFieldsExpected(uint8_t channel, canopus::IPHI_GetFlexOOhpSinkFieldsExpected_rsp_t *data);
    canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *GetFlexOOhpSinkFieldsAccepted(uint8_t channel, canopus::IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *data);

    bool SetOtnOhpSourceBdi(uint8_t channel, uint8_t map_level, uint8_t layer_level, uint8_t mode, uint8_t override_enable, uint8_t override_value);
    canopus::IPHI_GetOtnOhpSourceBdi_rsp_t *GetOtnOhpSourceBdi(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpSourceBdi_rsp_t *data);

    bool SetPcsMlgAlignmentMarkers(uint8_t channel, uint8_t lane_marker);
    // 6.3 Framer - Ethernet
#if HAS_ETHERNET

    canopus::IPHI_ReadEthernetPacketTrap_rsp_t *ReadEthernetPacketTrap(uint8_t channel, uint8_t direction, uint8_t clean_memory);
    bool SetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, uint64_t mac_source_address, uint64_t mac_source_address_mask,
                                     uint64_t mac_destination_address, uint64_t mac_destination_address_mask, uint16_t mac_ethertype,
                                     uint16_t mac_ethertype_mask);
    canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *GetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetPacketTrapConfig_rsp_t *data);

    bool SetEthernetFec(uint8_t channel, uint8_t bypass_correction_enable, uint8_t bypass_indication_enable);
    canopus::IPHI_GetEthernetFec_rsp_t *GetEthernetFec(uint8_t channel, canopus::IPHI_GetEthernetFec_rsp_t *data);  

    bool SetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, uint16_t max_packet_length,
                                   uint16_t max_broad_multi_length, uint16_t max_jabber_length);
    canopus::IPHI_GetEthernetMaxFrameLength_rsp_t *GetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetMaxFrameLength_rsp_t *data);

    bool SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t timer_value);
    canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *GetEthernetIdleTrafficTimer(uint8_t channel, canopus::IPHI_GetEthernetIdleTrafficTimer_rsp_t *data);

    bool SetPcsFramePauseConfig(uint64_t frame_pause_source_address, uint64_t frame_pause_destination_address, uint8_t frame_pause_enable,
                                uint8_t frame_pause_time_override_enable, uint16_t frame_pause_time_override_value, uint8_t frame_pause_gap_override_enable,
                                uint8_t frame_pause_gap_override_value);
    canopus::IPHI_GetPcsFramePauseConfig_rsp_t *GetPcsFramePauseConfig(canopus::IPHI_GetPcsFramePauseConfig_rsp_t *data);
    bool SetEthernetBjAmConfig(uint8_t channel, uint8_t four_lane_pmd);
    canopus::IPHI_GetEthernetBjAmConfig_rsp_t *GetEthernetBjAmConfig(uint8_t channel, canopus::IPHI_GetEthernetBjAmConfig_rsp_t *data);
#endif
    // 6.4 Framer - Overhead Access
    bool SetOhaGlobalConfig(uint8_t sgmii_channel, uint8_t sgmii_rate, uint8_t lpbk_mode, uint8_t rx_discard_on_address_mismatch,
                            uint64_t tx_mac_src_address, uint64_t tx_mac_dst_address);
    canopus::IPHI_GetOhaGlobalConfig_rsp_t *GetOhaGlobalConfig(uint8_t sgmii_channel, canopus::IPHI_GetOhaGlobalConfig_rsp_t *data);
    canopus::IPHI_GetOhaGlobalStatus_rsp_t *GetOhaGlobalStatus(uint8_t sgmii_channel, canopus::IPHI_GetOhaGlobalStatus_rsp_t *data);
    bool SetOtnOhaConfig(uint8_t channel, uint8_t map_level, uint8_t sgmii_channel,
                                                uint8_t *add_byte_select, uint8_t *add_byte_mask,
                                                uint8_t add_mfas_align, uint8_t *drop_byte_select,
                                                uint8_t drop_ohbu_length, uint8_t port_enable);
    canopus::IPHI_GetOtnOhaConfig_rsp_t *GetOtnOhaConfig(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhaConfig_rsp_t *data);
    bool SetFlexeOhaConfig(uint8_t channel, uint8_t sgmii_channel, uint8_t drop_ohbu_length,
                           uint8_t add_pcs_mask, uint8_t port_enable);
    canopus::IPHI_GetFlexeOhaConfig_rsp_t *GetFlexeOhaConfig(uint8_t channel, canopus::IPHI_GetFlexeOhaConfig_rsp_t *data);
    bool SetFlexoOhaConfig(uint8_t channel, uint8_t sgmii_channel, uint8_t *add_byte_select,
                                                    uint8_t *add_byte_mask, uint8_t *drop_byte_select, uint8_t drop_ohbu_length,
                                                    uint8_t mfas_insertion_enable, uint8_t port_enable);
    canopus::IPHI_GetFlexoOhaConfig_rsp_t *GetFlexoOhaConfig(uint8_t channel, canopus::IPHI_GetFlexoOhaConfig_rsp_t *data);                        
    // 7.1 Operation - Configuration
    bool SetHostBallMap(uint8_t *hrx_mapping, uint8_t *htx_mapping);
    canopus::IPHI_GetHostBallMap_rsp_t *GetHostBallMap(canopus::IPHI_GetHostBallMap_rsp_t *data);
    bool SetTransceiverMode(uint8_t path, uint8_t line_fec, uint8_t pilot_symbol_separation, uint8_t line_shaping,
                            uint8_t line_modulation, uint32_t bcd_mode, uint8_t ltx_osr, uint8_t lrx_osr, uint32_t reference_clock,
                            uint8_t *signal_type, uint8_t *line_mapping, uint8_t host_modulation);
    canopus::IPHI_GetTransceiverMode_rsp_t *GetTransceiverMode(canopus::IPHI_GetTransceiverMode_rsp_t *data);
    bool SetHostDynamicReprovisioning(uint8_t channel, uint8_t signal_type);

    bool ControlTask(uint8_t bRoutineSelect, uint8_t bAction);
    canopus::IPHI_ControlAvs_rsp_t *ControlAvs(
        uint8_t Ctrl, uint8_t Vstep, uint16_t CurrentV, uint8_t AVSAnalysisMode, uint8_t AVSRate, uint8_t Prv, canopus::IPHI_ControlAvs_rsp_t *data);
    bool ArmAvsBoost(uint32_t persistence_time, uint8_t enable);
    // 7.2 Operation-Alarm
    canopus::IPHI_GetOtnOhpAlarms_rsp_t *GetOtnOhpAlarms(uint8_t channel, uint8_t map_level, canopus::IPHI_GetOtnOhpAlarms_rsp_t *data);
    canopus::IPHI_GetOtnAlarms_rsp_t *GetOtnAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetOtnAlarms_rsp_t *data);
    canopus::IPHI_GetOtnGmpAlarms_rsp_t *GetOtnGmpAlarms(uint8_t channel, canopus::IPHI_GetOtnGmpAlarms_rsp_t *data);
#if HAS_ETHERNET    
    canopus::IPHI_GetEthernetAlarms_rsp_t *GetEthernetAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetAlarms_rsp_t *data);    
#endif
    canopus::IPHI_GetFlexOAlarms_rsp_t *GetFlexOAlarms(uint8_t channel, canopus::IPHI_GetFlexOAlarms_rsp_t *data);
    canopus::IPHI_GetFlexEAlarms_rsp_t *GetFlexEAlarms(uint8_t channel, uint8_t direction, canopus::IPHI_GetFlexEAlarms_rsp_t *data);
    // 7.3 Operation-Performance Monitors
    bool SetPerformanceMonitorTriggerSource(uint8_t trigger_source);
    canopus::IPHI_GetOtnOhpPmCounters_rsp_t *GetOtnOhpPmCounters(uint8_t channel, uint8_t map_level, uint8_t layer_level, canopus::IPHI_GetOtnOhpPmCounters_rsp_t *data);
    canopus::IPHI_GetFawErrorStatistics_rsp_t *GetFawErrorStatistics(canopus::IPHI_GetFawErrorStatistics_rsp_t *data);
    canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *GetErrorCorrectionStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetErrorCorrectionStatistics_rsp_t *data);
    canopus::IPHI_GetPcsErrorStatistics_rsp_t *GetPcsErrorStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetPcsErrorStatistics_rsp_t *data);

#if HAS_ETHERNET
    canopus::IPHI_GetEthernetCounters_rsp_t *GetEthernetCounters(uint8_t channel, uint8_t direction, canopus::IPHI_GetEthernetCounters_rsp_t *data);
#endif

    // 7.4 Operation-Optical Monitors
    bool SetOpticalMonitorTriggerSource(uint8_t trigger_source, uint8_t interval);
    canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *GetLineOpticalChannelMonitorsAll(canopus::IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *data);
    bool SetOpticalMonitorsConfig(uint8_t action, uint8_t lut, uint16_t *vectors);

    // 7.5 Operation - Firmware
    canopus::IPHI_ReadFirmwareInformation_rsp_t *ReadFirmwareInformation(canopus::IPHI_ReadFirmwareInformation_rsp_t *data);
    bool TriggerMonitors(void);
    bool Hlupgrade(uint8_t action);

    bool SetOhaFw(uint8_t action);
    canopus::IPHI_GetOhaFw_rsp_t *GetOhaFw(canopus::IPHI_GetOhaFw_rsp_t *data);
    bool LoadOhaFw(uint16_t *data);
    canopus::IPHI_GetOhaFwVersion_rsp_t *GetOhaFwVersion(canopus::IPHI_GetOhaFwVersion_rsp_t *data);
    
    // 7.6 Operation - Reset
    bool ResetTransceiver(uint8_t path);
    bool RelinkHostEgress(uint8_t lane);

    // 7.7 Operation - Temperature
    canopus::IPHI_GetTemperature_rsp_t *GetTemperature( uint8_t sensor_id_0, uint8_t sensor_id_1, uint8_t sensor_id_2, uint8_t sensor_id_3, canopus::IPHI_GetTemperature_rsp_t *data);

    // 8.1 Test Features - Test Patterns
    bool SetPcsTestPatternGeneratorConfig(uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable);
    canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t *GetPcsTestPatternGeneratorConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetPcsTestPatternGeneratorConfig_rsp_t *data);

    bool SetPcsTestPatternCheckerConfig(uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable);
    canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t *GetPcsTestPatternCheckerConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetPcsTestPatternCheckerConfig_rsp_t *data);

    bool SetOtuServerTestPatternGeneratorConfig(uint8_t channel, uint8_t signal_type, uint8_t enable);
    canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t *GetOtuServerTestPatternGeneratorConfig(uint8_t channel, canopus::IPHI_GetOtuServerTestPatternGeneratorConfig_rsp_t *data);

    bool SetOtuServerTestPatternCheckerConfig(uint8_t channel, uint8_t signal_type, uint8_t enable);
    canopus::IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t *GetOtuServerTestPatternCheckerConfig(uint8_t channel, canopus::IPHI_GetOtuServerTestPatternCheckerConfig_rsp_t *data);

    bool SetCoreCfecTestPatternCheckerConfig(uint8_t signal_type, uint8_t enable);
    bool SetCoreCfecTestPatternGeneratorConfig(uint8_t signal_type, uint8_t enable);
    canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t *GetCoreCfecTestPatternCheckerStatistics(canopus::IPHI_GetCoreCfecTestPatternCheckerStatistics_rsp_t *data);

    bool SetOtuClientTestPatternGeneratorConfig( uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t keep_incoming_fs, uint8_t enable);
    canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t *GetOtuClientTestPatternGeneratorConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetOtuClientTestPatternGeneratorConfig_rsp_t *data);

    bool SetOtuClientTestPatternCheckerConfig(uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t enable);
    canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t *GetOtuClientTestPatternCheckerConfig(uint8_t channel, uint8_t direction,  canopus::IPHI_GetOtuClientTestPatternCheckerConfig_rsp_t *data);

    bool SetHostUnframedTestPatternGeneratorConfig(uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable);
    canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t *GetHostUnframedTestPatternGeneratorConfig(uint8_t dual, canopus::IPHI_GetHostUnframedTestPatternGeneratorConfig_rsp_t *data);

    bool SetHostUnframedTestPatternCheckerConfig(uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable);
    canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t *GetHostUnframedTestPatternCheckerConfig(uint8_t dual, canopus::IPHI_GetHostUnframedTestPatternCheckerConfig_rsp_t *data);

    canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *GetHostUnframedTestPatternCheckerStatistics(uint8_t lane, canopus::IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *data);

    canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *GetPcsTestPatternCheckerStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t *data);
    canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *GetOtuTestPatternCheckerStatistics(uint8_t channel, uint8_t direction, canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *data);

    // 8.2 Test Features - Internal Loopbacks
    bool SetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, uint8_t enable);
    canopus::IPHI_GetLoopbackMode_rsp_t* GetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, canopus::IPHI_GetLoopbackMode_rsp_t *data);
    // 8.3 Test Features - Internal Data Capture

    bool RunDiagnosticUnitCapture(uint8_t signal_source);
    canopus::IPHI_GetDiagnosticUnitCaptureData_rsp_t *GetDiagnosticUnitCaptureData();
    bool ReleaseDiagnosticUnit(void);

    // 8.4 Test Features - GPIO
    bool SetGpio(uint8_t gpio_id, uint8_t gpio_direction, uint8_t gpio_status);
    bool SetGpioMap(uint32_t register_addr, uint8_t gpio_id, uint8_t bit_number, uint8_t gpio_direction);

    // 8.5 Test Features - Register R/W
    canopus::IPHI_ReadRegister_rsp_t *ReadRegister(uint32_t address, canopus::IPHI_ReadRegister_rsp_t *data);
    bool WriteRegister(uint32_t address, uint32_t value);
    uint32_t read_register(uint32_t address);
    void write_bit_field(uint32_t address, uint32_t mask, uint32_t value);
    void register_bit_write(uint32_t addrs, uint8_t bit_end, uint8_t bit_init, uint32_t data); 

    // 8.6 Test Features - Miscelaneous
    canopus::IPHI_ExceptionBacktrace_rsp_t *ExceptionBacktrace(uint8_t processorId, canopus::IPHI_ExceptionBacktrace_rsp_t *data);
    bool SetOverrideDefaultConfig(uint8_t param_index, uint32_t value);
    canopus::IPHI_GetDisruptionTime_rsp_t *GetDisruptionTime(canopus::IPHI_GetDisruptionTime_rsp_t *data);

    bool SetBerThresholdToGpio(uint8_t ber_threshold_base, uint8_t ber_threshold_exp, uint8_t host_ber_threshold_base,	uint8_t	host_ber_threshold_exp, uint8_t	line_gpio_id, uint8_t host_gpio_id);
    // Encryption
    bool SetEncryptionConfig(uint8_t channel, uint8_t direction, uint8_t mode, uint8_t switch_mode, uint64_t key_lifetime, uint8_t consequent_actions_enable);
    canopus::IPHI_GetEncryptionConfig_rsp_t *GetEncryptionConfig(uint8_t channel, uint8_t direction, canopus::IPHI_GetEncryptionConfig_rsp_t *data);
    bool SetEncryptionKeySwitch(uint8_t	channel, uint8_t direction, uint8_t	*key, uint32_t iv_nonce, uint64_t iv_to_switch);
    canopus::IPHI_GetEncryptionKeySwitch_rsp_t *GetEncryptionKeySwitch(uint8_t	channel, uint8_t direction, canopus::IPHI_GetEncryptionKeySwitch_rsp_t *data);
    canopus::IPHI_GetEncryptorStatus_rsp_t *GetEncryptorStatus(uint8_t	channel, canopus::IPHI_GetEncryptorStatus_rsp_t *data);
    canopus::IPHI_GetDecryptorStatus_rsp_t *GetDecryptorStatus(uint8_t	channel, canopus::IPHI_GetDecryptorStatus_rsp_t *data);
    bool RunEncryptionSingleEntry(uint8_t channel, uint8_t direction, uint8_t *key, uint8_t *aditional_authentication_data, uint8_t *initialization_vector, uint8_t *plaintext_data, uint8_t data_lenght);
    bool ClearEncryptionReplayAttackAlarm(uint8_t channel);


    private:
    bool SetTransceiverMode_flag = false;
    // uint16_t api(int len, uint8_t *tx);
    // uint16_t api1(int len, uint8_t *tx, uint8_t *rx); // uint16_t rx_len
    // uint16_t api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr);
    uint8_t api(int len, uint8_t *tx);
    uint8_t api1(int len, uint8_t *tx, uint8_t *rx); // uint16_t rx_len
    uint16_t api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr, uint8_t *status);
    bool is_highlevel(void);
    bool wait_highlevel();
    bool wait_highlevel_forever();
    void highlevel_request(size_t tSize);
    void highlevel_response(size_t rSize);

};


} // namespace dsp
} /* namespace ec */

extern ec::dsp::Canopus_DSP dsp_canopus;