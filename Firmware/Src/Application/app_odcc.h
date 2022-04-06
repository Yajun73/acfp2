#pragma once

#include "app_ddm.h"
#include "app_msa.h"
#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"

namespace app {
namespace odcc {
#define LLDP_DATA_LEN   2000    //canopus dsp supports packet lenght up to 2000 bytes
typedef struct __attribute__ ((__packed__))
{
	uint16_t	frame_size;         // len in byte
	uint16_t    remaining_bytes;    // len in byte
	// uint8_t	    data[LLDP_DATA_LEN]; //max: 2000, AC0B ~ AFF2,  AFF3/AFF4 for CRC32, use 0x9c00 for temp buff
    uint16_t    data_size;          //len in byte
} LLDP_ReadEthernetPacketTrap_rsp_t;

void init_945F();
void init_9460_9461();
void init_9462();

#define ODCC_CMD_IDLE 0
#define ODCC_CMD_SUCCESS 1
#define ODCC_CMD_IN_PROGRESS 2
#define ODCC_CMD_FAILED 3

#define ODCC_ACTION_IDLE 0
#define ODCC_ACTION_SET 1
#define ODCC_ACTION_GET 2

#define THRESHOLD_BASE(x) ((x)&0x3ff)         
#define THRESHOLD_EXP(x) (((x) >> 10 & 0x1f) + 1)   //floatval = odcc_mantissa*0.1*e(odcc_exponent) = odcc_mantissa * e(odcc_exponent -1) 
#define THRESHOLD_SIGN(x) ((x) >> 15 & 0x1)

uint16_t getRegMask(uint16_t addr);
int16_t GetfloatExponent(float num, float *mantissa);
uint16_t reg_val_from_exponent_odcc(float val);
float exponent_from_reg_val_odcc(uint16_t reg_val);

bool cb_9400(uint16_t val, uint16_t oldVal);
bool cb_9404(uint16_t val, uint16_t oldVal);
bool cb_9415(uint16_t val, uint16_t oldVal);
bool cb_9426(uint16_t val, uint16_t oldVal);
bool cb_9437(uint16_t val, uint16_t oldVal);
bool cb_9438(uint16_t val, uint16_t oldVal);
bool cb_9439(uint16_t val, uint16_t oldVal);
bool cb_943A(uint16_t val, uint16_t oldVal);
bool cb_943B(uint16_t val, uint16_t oldVal);
bool cb_943C(uint16_t val, uint16_t oldVal);
bool cb_943D(uint16_t val, uint16_t oldVal);
bool cb_943E(uint16_t val, uint16_t oldVal);
bool cb_943F(uint16_t val, uint16_t oldVal);
bool cb_9440(uint16_t val, uint16_t oldVal);
bool cb_9445(uint16_t val, uint16_t oldVal);
bool cb_9447(uint16_t val, uint16_t oldVal);
bool cb_9448(uint16_t val, uint16_t oldVal);
bool cb_9449(uint16_t val, uint16_t oldVal);
bool cb_944A(uint16_t val, uint16_t oldVal);
bool cb_944B(uint16_t val, uint16_t oldVal);
bool cb_944C(uint16_t val, uint16_t oldVal);
bool cb_944D(uint16_t val, uint16_t oldVal);
bool cb_944E(uint16_t val, uint16_t oldVal);
bool cb_944F(uint16_t val, uint16_t oldVal);
bool cb_9450(uint16_t val, uint16_t oldVal);
bool cb_9451(uint16_t val, uint16_t oldVal);
bool cb_9452(uint16_t val, uint16_t oldVal);
bool cb_9453(uint16_t val, uint16_t oldVal);
bool cb_9454(uint16_t val, uint16_t oldVal);
bool cb_9455(uint16_t val, uint16_t oldVal);
bool cb_9456(uint16_t val, uint16_t oldVal);
bool cb_9457(uint16_t val, uint16_t oldVal);
bool cb_9458(uint16_t val, uint16_t oldVal);
bool cb_945A(uint16_t val, uint16_t oldVal);
bool cb_945B(uint16_t val, uint16_t oldVal);
bool cb_945C(uint16_t val, uint16_t oldVal);
bool cb_945D(uint16_t val, uint16_t oldVal);
bool cb_945E(uint16_t val, uint16_t oldVal);
bool cb_945F(uint16_t val, uint16_t oldVal);
bool cb_9460(uint16_t val, uint16_t oldVal);
bool cb_9461(uint16_t val, uint16_t oldVal);
bool cb_9462(uint16_t val, uint16_t oldVal);
bool cb_9463(uint16_t val, uint16_t oldVal);
bool cb_9464(uint16_t val, uint16_t oldVal);

class ODCC {
  public:
    ODCC();
    void initialize();

    inline bool signal_is_eth(uint8_t signal_type) { return signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBA || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJSR || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_100GEBJLR || signal_type == CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE; }
    inline bool signal_is_400GE() {
        for (uint8_t frame = 0; frame < 4; frame++) {
            if (U16ToU8(sys_ddm.ddm_other_inram.signal_type[frame]) == CANOPUS_IPHI_SIGNAL_TYPE_ST_400GE) {
                return true;
            }
        }
        return false;
    }

    void getAllAlarms();

    inline void set_ber_alarm_source(uint8_t src) { _ber_alarm_source = src; }
    inline bool ber_alarm_source_is_host() { return _ber_alarm_source == 126; }
    inline bool ber_alarm_source_is_line() { return _ber_alarm_source == 127; }

    inline void set_host_BER_alarm_threshold(uint16_t threshold) { _host_BER_alarm_threshold = threshold; }
    inline uint16_t get_host_BER_alarm_threshold() { return _host_BER_alarm_threshold; }
    inline void set_line_BER_alarm_threshold(uint16_t threshold) { 
        if(exponent_from_reg_val_odcc(threshold) < exponent_from_reg_val_odcc(_line_BER_alarm_threshold_limit)) {
            _line_BER_alarm_threshold = threshold; 
        } else {
            _line_BER_alarm_threshold = _line_BER_alarm_threshold_limit;
        }
    }

    inline uint16_t get_line_BER_alarm_threshold() { return _line_BER_alarm_threshold; }

    void GetEthernetCounters();
    void GetPcsErrorStatistics();
    void GetErrorCorrectionStatistics();
    void GetOtnOhpPmCounters();
    void ReadEthernetPacketTrap();
    bool ReadEthernetPacketTrapWrapper(uint8_t channel, uint8_t direction, uint8_t clean_memory, LLDP_ReadEthernetPacketTrap_rsp_t *buf_sum);
    void GetPcsTestPatternCheckerStatistics();
    void GetOtuTestPatternCheckerStatistics();

    // void check_module_operation_time();
    void update_module_operation_time();
    static void refresh_module_operation_time();

    //data buff
    ec::dsp::canopus::IPHI_GetEthernetCounters_rsp_t EthernetCounter_buf[5][2]; //5framer,2direction(0, ingress, 1: egress)
    ec::dsp::canopus::IPHI_GetPcsErrorStatistics_rsp_t PcsErrorStatistics_buf[5][2];//5framer,2direction(0, ingress, 1: egress)
    ec::dsp::canopus::IPHI_GetErrorCorrectionStatistics_rsp_t HostErrorCorrection_buf[5];//5framer, 1direction(egress, Host)
    ec::dsp::canopus::IPHI_GetOtnOhpPmCounters_rsp_t OtnOhpPmCounter_buf[5][2][2]; //5framer, 2map-level(0:host-map ,1:line-map), 2 layer-level(0,PM 1:SM)
    // LLDP_ReadEthernetPacketTrap_rsp_t LLDPEthernetPacket_buf[5][2]; //5framer,2direction(0, ingress, 1: egress)
    ec::dsp::canopus::IPHI_GetPcsTestPatternCheckerStatistics_rsp_t PcsTestPattern_buf[5][2];//5framer,2direction(0, ingress, 1: egress)
    ec::dsp::canopus::IPHI_GetOtuTestPatternCheckerStatistics_rsp_t OtuTestPattern_buf;  //framer X00GE,

    uint16_t _line_BER_alarm_threshold_limit = 0x1 << 15 | 1 << 10 | 10;    //1e-1
private:

    static uint16_t _host_BER_alarm_threshold; // default threshold is 2e-2 = 20*0.1*e-2
    static uint16_t _line_BER_alarm_threshold;  //floatval = odcc_mantissa*0.1*e(odcc_exponent) = odcc_mantissa * e(odcc_exponent -1)

    static uint8_t _ber_alarm_source;

    void getOtnAlarms();
    void getOtnOhpAlarms();
    void getEthernetAlarms();

};

} // namespace odcc
} // namespace app

extern app::odcc::ODCC sys_odcc;
