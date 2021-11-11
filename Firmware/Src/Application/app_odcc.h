#pragma once

#include "app_ddm.h"
#include "app_msa.h"
#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>

namespace app {
namespace odcc {

#define THRESHOLD_BASE(x) ((x) & 0x3ff)
#define THRESHOLD_EXP(x) ((x) >> 10 & 0x1f)
#define THRESHOLD_SIGN(x) ((x) >> 15 & 0x1)

uint16_t getRegMask(uint16_t addr);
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
    
    int16_t host_BER_alarm_threshold = 0x1 << 15 | 2 << 10 | 2; // default threshold is 2e-2, 1.5e-2 = 15e-3 = 0x1 << 15 | 3 << 10 | 15
    int16_t line_BER_alarm_threshold = 0x1 << 15 | 2 << 10 | 2;

    void update_module_operation_time();
    static void refresh_module_operation_time();

  private:
    void getOtnAlarms();
    void getOtnOhpAlarms();
    void getEthernetAlarms();
};

} // namespace odcc
} // namespace app

extern app::odcc::ODCC sys_odcc;
