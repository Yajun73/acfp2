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

#if USING_DSP_CANOPUS
#include "iphi_canopus_defines.h"
#include "iphi_canopus_api.h"

using namespace iphi::dsp::canopus;

#elif USING_DSP_DENEB
#include "iphi_deneb_defines.h"
#include "iphi_deneb_api.h"

using namespace iphi::dsp::deneb;

#endif

#include "app_msa.h"
#include "app_debug.h"
#include "app_vio.h"
#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_debug.h"
#include "util_rtos.h"
#include <stdint.h>


#define DSP_MUTEX_EN    1
#define API_DELAY_EN    1

#define WAIT osWaitForever
#define NOWAIT 0
#define DSP_API_COMMAND_SUCCESS 0

#define DSP_TYPE_CANOPUS    0
#define DSP_TYPE_DENEB      1

#define HOST_PAM4           0
#define HOST_NRZ            1

namespace ec {
namespace dsp {

using U32 = uint32_t;
using U16 = uint16_t;
using U8 = uint8_t;



static constexpr U16 DSP_FRAME_TX_POS_LENGTH = 0;
static constexpr U16 DSP_FRAME_TX_SIZ_LENGTH = 2; // word, 2-bytes
static constexpr U16 DSP_FRAME_TX_POS_COMMAND = 2;
static constexpr U16 DSP_FRAME_TX_SIZ_COMMAND = 1; // byte
static constexpr U16 DSP_FRAME_TX_POS_TAG = 3;
static constexpr U16 DSP_FRAME_TX_SIZ_TAG = 1; // byte
static constexpr U16 DSP_FRAME_TX_POS_MAXRESP = 4;
static constexpr U16 DSP_FRAME_TX_SIZ_MAXRESP = 2; // byte
static constexpr U16 DSP_FRAME_TX_POS_PARAM = 6;
static constexpr U16 DSP_FRAME_TX_SIZ_PARAM = 4; // byte

static constexpr U16 DSP_FRAME_RX_POS_LENGTH = 0;
static constexpr U16 DSP_FRAME_RX_SIZ_LENGTH = 2; // word, 2-bytes
static constexpr U16 DSP_FRAME_RX_POS_STATUS = 2;
static constexpr U16 DSP_FRAME_RX_SIZ_STATUS = 1; // byte
static constexpr U16 DSP_FRAME_RX_POS_TAG = 3;
static constexpr U16 DSP_FRAME_RX_SIZ_TAG = 1; // byte
static constexpr U16 DSP_FRAME_RX_POS_PARAM = 4;
static constexpr U16 DSP_FRAME_RX_SIZ_PARAM = 4; // byte

enum opcode {
    REG_READ_ADDR_TRANS_OR_WRITE = 1,   // register level read, send target addr
                                        // to DSP; register level write
    HL_REQUEST,                         // api level write, send to DSP
    REG_READ_OUT,                       // reggister level read, DSP feedback result process
    POLLING,                            // polling DSP status
    HL_RESPONSE,                        // Response
};

// enum dsp_mode { DSP_MODE_200G_QPSK = 0,
//                 DSP_MODE_400ZR,
//                 DSP_MODE_16QAM_PS,
//                 DSP_MODE_100G_QPSK,
//                 DSP_MODE_400G_16QAM,
//                 DSP_MODE_200G_16QAM, 
//                 DSP_MODE_400G_16QAM_PS };
enum dsp_mode { CANOPUS_MODE_200G_QPSK = 0,
                CANOPUS_MODE_200G_16QAM_PS,
                CANOPUS_MODE_400G_16QAM_SDFEC,
                CANOPUS_MODE_400G_16QAMps_67Gbd,
                CANOPUS_MODE_400G_16QAMps_69Gbd,
                CANOPUS_MODE_400G_16QAM_ZR_400GE, 
                CANOPUS_MODE_400G_16QAM_ZR_4x100GE,
                DENEB_MODE_400G_16QAM_ZR = 16,
                DENEB_MODE_100G_QPSK_OpenZR_Plus,
                DENEB_MODE_200G_QPSK_OpenZR_Plus,
                DENEB_MODE_300G_8QAM_OpenZR_Plus,
                DENEB_MODE_400G_16QAM_OpenZR_Plus,
                DENEB_MODE_100G_QPSK_OpenRoadm,
                DENEB_MODE_200G_16QAM_OpenRoadm,
                DENEB_MODE_200G_QPSK_OpenRoadm,
                DENEB_MODE_300G_8QAM_OpenRoadm,
                DENEB_MODE_400G_16QAM_OpenRoadm,
                MODE_MAX,
                };

class DSP {
  public:
    static constexpr size_t MAX_BUFSIZ = 512;
    static constexpr U32 SPI_TIMEOUT = 100;
    static constexpr U8 DSP_READ = 0x00;
    static constexpr U8 DSP_WRITE = 0x01;
    // static constexpr U8 QPSK = 0;
    // static constexpr U8 QAM = 1;
    // uint8_t modFormat = QPSK; // 0 QPSK 100G, 1 QAM 200G
    DSP(mcu::spi::SPI_BasicMaster &, utils::rtos::mutex &, mcu::gpio::ID);
    uint8_t trxbuf_[MAX_BUFSIZ];
    CanopusApi_arg_t arg_;
    CanopusApi_rsp_t rsp_;

    bool res_acquire(uint32_t timeout);
    void res_release();

    inline __attribute__((always_inline)) int state(void) { return state_; }
    void state(uint8_t state);
    inline __attribute__((always_inline)) void reset_state() { state(0); }
    inline __attribute__((always_inline)) bool isReady() { return 9 == state(); }
// SPI Interface
    inline __attribute__((always_inline)) virtual void highlevel_request_response(size_t tsiz, size_t rsiz) {
        highlevel_request(tsiz);
        highlevel_response(rsiz);
    }

    void bringup_registerlevel_write(uint32_t addr, uint32_t val);
    void registerlevel_write(uint32_t addr, uint32_t val);
    void registerlevel_write_bits(uint32_t addr, uint32_t mask, uint32_t val); 
    void registerlevel_BurstWrite(uint32_t addr, uint16_t byteNum, uint8_t *src);

    void registerlevel_SendReadAddress(uint32_t addr);
    uint32_t registerlevel_ReadOut(void);
    uint32_t registerlevel_read(uint32_t addr);
    
    void registerlevel_BurstReadAddrSend(uint32_t addr, uint16_t byteNum);
    void registerlevel_BurstReadOut(uint16_t byteNum, uint8_t *result);  
    void registerlevel_BurstRead(uint32_t addr, uint16_t byteNum, uint8_t *result);

    void dsp_bring_up();
    void dsp_power_up();
    void dsp_power_down();
    uint8_t step_start_dsp();
    uint8_t step_config_dsp();
    
    uint8_t fw_download_via_hostspi();
    uint16_t API_w(int len, uint8_t *tx); // public api(), for ddb
    uint16_t poll_transaction(void);
    void wait_voltage_get_steady(app::vio::AIN::ID id, float min, float max);

    static bool avs_query_finished;
    void avs_init();
    static void avs();

    void protection_switch_over_timeout_issue();
    void dsp_mode_200g_qpsk();
    void dsp_mode_400zr();
    void dsp_mode_16qam_ps();
    void dsp_mode_400g_16qam();
    void dsp_mode_400g_16qam_ps();

    // Canopus APIs
    // 2.0 Host Egress Interface
    bool SetHostEgressLanePolarity(uint8_t polarity);
    IPHI_GetHostEgressLaneStatus_rsp_t *GetHostEgressLaneStatus(uint8_t lane, IPHI_GetHostEgressLaneStatus_rsp_t* data);
    IPHI_GetHostPulseResponse_rsp_t *GetHostPulseResponse(uint8_t lane, IPHI_GetHostPulseResponse_rsp_t *data);
    IPHI_GetHostRxStatus_rsp_t *GetHostRxStatus(uint8_t lane, IPHI_GetHostRxStatus_rsp_t *data);

    // 3.0 Host Ingress Interface
    bool SetHostIngressLanePolarity(uint8_t polarity);
    bool SetHostIngressLaneMute(uint8_t dual, uint8_t mute);
    bool SetHostIngressFilterCoefficients(uint8_t, int16_t *, uint16_t, uint16_t);
    IPHI_GetHostIngressFilterCoefficients_rsp_t *GetHostIngressFilterCoefficients(uint8_t);
    void SetHostIngressFilterCoefficientsWrapper();

    // 4.0 Line Egress Interface
    bool SetLineEgressLowSrLaneAttenuation(uint8_t, uint16_t);
    bool SetLineEgressLowSrFilterCoefficients(uint8_t, int16_t *);
    bool SetLineEgressLowSrLaneSkew(uint8_t, int16_t);
    bool SetLineEgressHighSrLaneSkew(uint8_t lane, int16_t skew);
    bool SetLineEgressHighSrPulseShaping(uint8_t lane, uint8_t roll_off_factor, uint8_t pulse_shaping_filter);
    IPHI_GetLineEgressHighSrPulseShaping_rsp_t *GetLineEgressHighSrPulseShaping(uint8_t lane);
    
    // bool SetLineEgressHighSrPreEmphasis(uint8_t lane,
    //                                     int8_t coefficients_28,
    //                                     int8_t coefficients_29,
    //                                     int8_t coefficients_30,
    //                                     uint8_t enable,
    //                                     int8_t coefficients_26 = 0,
    //                                     int8_t coefficients_27 = 0,
    //                                     int8_t coefficients_31 = 0,
    //                                     int8_t coefficients_32 = 0);
    bool SetLineEgressHighSrPreEmphasis(    uint8_t lane,
                                            uint8_t enable,
                                            int8_t coefficients_26,
                                            int8_t coefficients_27,
                                            int8_t coefficients_28,
                                            int8_t coefficients_29,
                                            int8_t coefficients_30,
                                            int8_t coefficients_31,
                                            int8_t coefficients_32);
    IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *GetLineEgressHighSrPreEmphasis(uint8_t lane);
    bool SetLineEgressHighSrLaneAmplitude(uint8_t lane, uint16_t amplitude);
    bool SetLineEgressLaneMute(uint8_t, uint8_t); 

    // 5.0 Line Ingress Interface
    bool SetLineIngressSkew(uint8_t, int16_t);
    bool SetLineIngressFleCdRange(int32_t min_cd, int32_t max_cd);
    void SetLineIngressFleCdRangeWrapper();
    IPHI_GetLineIngressFleCdRange_rsp_t *GetLineIngressFleCdRange();
    bool SetLineIngressAgcConfig(uint8_t lane, uint8_t signal_ref, uint16_t signal_gain, uint16_t signal_max, uint16_t signal_min, uint8_t enable);
    bool SetLineIngressLosConfig(uint8_t lane, uint8_t signal_dn, uint8_t signal_up, uint8_t signal_high, uint8_t mode, uint8_t enable);
    void SetLineIngressAgcConfigWrapper();
    IPHI_GetLineIngressDspStatus_rsp_t *GetLineIngressDspStatus(IPHI_GetLineIngressDspStatus_rsp_t *data);
    IPHI_GetLineIngressAgcStatus_rsp_t *GetLineIngressAgcStatus(IPHI_GetLineIngressAgcStatus_rsp_t *data);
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

    bool SetFlexOHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, uint8_t flexo_dlol, uint8_t flexo_dlom, uint8_t flexo_dloflom, uint8_t flexo_drdi, uint8_t flexo_dgidm, uint8_t flexo_dpmm);
    bool SetEthernetMaintenanceSignalConfig(uint8_t channel, uint8_t egress_maintenance_signal, uint8_t ingress_maintenance_signal);
 
    bool SetFlexoGroupConfig(uint8_t *channel_sync);
    void SetFlexoGroupConfigWrapper(uint16_t regv);
    bool SetOtnMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal);
    IPHI_GetOtnMaintenanceSignalConfig_rsp_t *GetOtnMaintenanceSignalConfig(uint8_t channel);
    bool SetFlexOMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal);

    // 6.2 Framer - Overhead Processor
    bool SetFlexOOhpSourceMode(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid, uint8_t avail);
    IPHI_GetFlexOOhpSourceMode_rsp_t *GetFlexOOhpSourceMode(uint8_t channel);

    bool SetFlexOOhpSinkFieldsExpected(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid);
    IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *GetFlexOOhpSinkFieldsAccepted(uint8_t channel);

    // 6.3 Framer - Ethernet
#if HAS_ETHERNET

    IPHI_ReadEthernetPacketTrap_rsp_t *ReadEthernetPacketTrap(uint8_t channel, uint8_t direction, uint8_t clean_memory);
    bool SetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, uint64_t mac_source_address, uint64_t mac_source_address_mask,
                                     uint64_t mac_destination_address, uint64_t mac_destination_address_mask, uint16_t mac_ethertype,
                                     uint16_t mac_ethertype_mask);
    IPHI_GetEthernetPacketTrapConfig_rsp_t *GetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction);
    bool SetEthernetFec(uint8_t channel, uint8_t bypass_correction_enable, uint8_t bypass_indication_enable);
    IPHI_GetEthernetFec_rsp_t *GetEthernetFec(uint8_t channel);  
    bool SetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, uint16_t max_packet_length,
                                   uint16_t max_broad_multi_length, uint16_t max_jabber_length);
    IPHI_GetEthernetMaxFrameLength_rsp_t *GetEthernetMaxFrameLength(uint8_t channel, uint8_t direction);
    bool SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t timer_value);
    IPHI_GetEthernetIdleTrafficTimer_rsp_t *GetEthernetIdleTrafficTimer(uint8_t channel);
    bool SetPcsFramePauseConfig(uint64_t frame_pause_source_address, uint64_t frame_pause_destination_address, uint8_t frame_pause_enable,
                                uint8_t frame_pause_time_override_enable, uint16_t frame_pause_time_override_value, uint8_t frame_pause_gap_override_enable,
                                uint8_t frame_pause_gap_override_value);
    IPHI_GetPcsFramePauseConfig_rsp_t *GetPcsFramePauseConfig();
    bool SetEthernetBjAmConfig(uint8_t channel, uint8_t four_lane_pmd);
    IPHI_GetEthernetBjAmConfig_rsp_t *GetEthernetBjAmConfig(uint8_t channel);
#endif
    // 6.4 Framer - Overhead Access

    // 7.1 Operation - Configuration
    bool SetHostBallMap(uint8_t *hrx_mapping, uint8_t *htx_mapping);
    IPHI_GetHostBallMap_rsp_t *GetHostBallMap(void);
    bool SetTransceiverMode(uint8_t path, uint8_t line_fec, uint8_t pilot_symbol_separation, uint8_t line_shaping,
                            uint8_t line_modulation, uint32_t bcd_mode, uint8_t ltx_osr, uint8_t lrx_osr, uint32_t reference_clock,
                            uint8_t *signal_type, uint8_t *line_mapping, uint8_t host_modulation);
    bool ControlTask(uint8_t bRoutineSelect, uint8_t bAction);
    IPHI_ControlAvs_rsp_t *ControlAvs(
        uint8_t Ctrl, uint8_t Vstep, uint16_t CurrentV, uint8_t AVSAnalysisMode, uint8_t AVSRate, uint8_t Prv, IPHI_ControlAvs_rsp_t *data);

    // 7.2 Operation-Alarm
    IPHI_GetOtnOhpAlarms_rsp_t *GetOtnOhpAlarms(uint8_t channel, uint8_t map_level, IPHI_GetOtnOhpAlarms_rsp_t *data);
    IPHI_GetOtnAlarms_rsp_t *GetOtnAlarms(uint8_t channel, uint8_t direction, IPHI_GetOtnAlarms_rsp_t *data);
    IPHI_GetOtnGmpAlarms_rsp_t *GetOtnGmpAlarms(uint8_t channel, IPHI_GetOtnGmpAlarms_rsp_t *data);
#if HAS_ETHERNET    
    IPHI_GetEthernetAlarms_rsp_t *GetEthernetAlarms(uint8_t channel, uint8_t direction, IPHI_GetEthernetAlarms_rsp_t *data);    
#endif
    IPHI_GetFlexOAlarms_rsp_t *GetFlexOAlarms(uint8_t channel, IPHI_GetFlexOAlarms_rsp_t *data);
    // 7.3 Operation-Performance Monitors
    bool SetPerformanceMonitorTriggerSource(uint8_t trigger_source);
    IPHI_GetOtnOhpPmCounters_rsp_t *GetOtnOhpPmCounters(uint8_t channel, uint8_t map_level, uint8_t layer_level, IPHI_GetOtnOhpPmCounters_rsp_t *data);
    IPHI_GetErrorCorrectionStatistics_rsp_t *GetErrorCorrectionStatistics(uint8_t channel, uint8_t direction, IPHI_GetErrorCorrectionStatistics_rsp_t *data);
#if HAS_ETHERNET
    IPHI_GetEthernetCounters_rsp_t *GetEthernetCounters(uint8_t channel, uint8_t direction);
#endif

    // 7.4 Operation-Optical Monitors
    bool SetOpticalMonitorTriggerSource(uint8_t trigger_source, uint8_t interval);
    IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *GetLineOpticalChannelMonitorsAll(IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *data);
    bool SetOpticalMonitorsConfig(uint8_t action, uint8_t lut, uint16_t *vectors);

    // 7.5 Operation - Firmware
    IPHI_ReadFirmwareInformation_rsp_t *ReadFirmwareInformation(void);
    bool TriggerMonitors(void);
#if DSP_HLU_Upgrade
    IPHI_Hlupgrade_rsp_t *Hlupgrade(uint8_t HLU_Actions);
#endif
    // 7.6 Operation - Reset
    bool ResetTransceiver(uint8_t path);
    bool RelinkHostEgress(uint8_t lane);

    // 7.7 Operation - Temperature
    IPHI_GetTemperature_rsp_t *GetTemperature( uint8_t sensor_id_0, uint8_t sensor_id_1, uint8_t sensor_id_2, uint8_t sensor_id_3, IPHI_GetTemperature_rsp_t *data);

    // 8.1 Test Features - Test Patterns
    bool SetPcsTestPatternGeneratorConfig(uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable);
    bool SetPcsTestPatternCheckerConfig(uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable);

    bool SetOtuServerTestPatternGeneratorConfig(uint8_t channel, uint8_t signal_type, uint8_t enable);
    bool SetOtuServerTestPatternCheckerConfig(uint8_t channel, uint8_t signal_type, uint8_t enable);

    bool SetCoreCfecTestPatternCheckerConfig(uint8_t signal_type, uint8_t enable);
    bool SetCoreCfecTestPatternGeneratorConfig(uint8_t signal_type, uint8_t enable);

    bool SetOtuClientTestPatternGeneratorConfig( uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t keep_incoming_fs, uint8_t enable);
    bool SetOtuClientTestPatternCheckerConfig(uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t enable);

    bool SetHostUnframedTestPatternGeneratorConfig(uint8_t, uint8_t, uint8_t, uint8_t);
    bool SetHostUnframedTestPatternCheckerConfig(uint8_t, uint8_t, uint8_t, uint8_t);
    IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *GetHostUnframedTestPatternCheckerStatistics(uint8_t lane, IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *data);

    IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *GetOtuTestPatternCheckerStatistics(uint8_t channel, uint8_t direction, IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *data);

    // 8.2 Test Features - Internal Loopbacks
    bool SetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, uint8_t enable);

    // 8.3 Test Features - Internal Data Capture

    bool RunDiagnosticUnitCapture(uint8_t signal_source);
    IPHI_GetDiagnosticUnitCaptureData_rsp_t *GetDiagnosticUnitCaptureData();

    // 8.4 Test Features - GPIO
    bool SetGpio(uint8_t gpio_id, uint8_t gpio_direction, uint8_t gpio_status);
    bool SetGpioMap(uint32_t register_addr, uint8_t gpio_id, uint8_t bit_number, uint8_t gpio_direction);

    // 8.5 Test Features - Register R/W
    IPHI_ReadRegister_rsp_t *ReadRegister(uint32_t address, IPHI_ReadRegister_rsp_t *data);
    bool WriteRegister(uint32_t address, uint32_t value);
    uint32_t read_register(uint32_t address);
    void write_bit_field(uint32_t address, uint32_t mask, uint32_t value);
    void register_bit_write(uint32_t addrs, uint8_t bit_end, uint8_t bit_init, uint32_t data); 

    // 8.6 Test Features - Miscelaneous
    IPHI_ExceptionBacktrace_rsp_t *ExceptionBacktrace(uint8_t processorId);
    bool SetOverrideDefaultConfig(uint8_t param_index, uint32_t value);
    IPHI_GetDisruptionTime_rsp_t *GetDisruptionTime();


  private:
    int state_;
    bool setTranceiverMode = false;
    mcu::spi::SPI_BasicMaster &_spi;
    utils::rtos::mutex &_mutex;
    mcu::gpio::Pin _cs;

    int tx(const uint8_t *data, size_t len);
    int rx(uint8_t *data, size_t len);
    uint16_t api(int len, uint8_t *tx);
    uint16_t api1(int len, uint8_t *tx, uint8_t *rx); // uint16_t rx_len
    uint16_t api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr);
    bool is_highlevel(void);
    bool wait_highlevel();
    bool wait_highlevel_forever();
    void highlevel_request(size_t tSize);
    void highlevel_response(size_t rSize);
    bool wait_registerlevel();
    bool echo_test();

};

} // namespace dsp
} /* namespace ec */

extern ec::dsp::DSP dsp_canopus;