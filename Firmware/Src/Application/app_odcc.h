#pragma once

#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>
#include "app_msa.h"

namespace app {
namespace odcc {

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

class ODCC {
  public:
    ODCC();
    void initialize();

    void set_BER_alarm_threshold(uint8_t is_host, int16_t threshold);
    int16_t get_BER_alarm_threshold(uint8_t is_host);
    float half_precision_binary16_to_float(int16_t val);
    bool has_BER_alarm(uint8_t is_host, float real_BER);
    
  private:
    int16_t BER_alarm_threshold[2];


};

}
}

extern app::odcc::ODCC sys_odcc;
