#pragma once

#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>

namespace app {
namespace msa {

class POLLING : public utils::ActiveObject {
  public:
    POLLING();
    uint16_t breath_ticks(void) { return _breath_ticks; }

  private:
    void spin(void);
    static constexpr int POLLING_STACKSIZE = 10 * 256;
    uint16_t _breath_ticks = 0;
};

class POLLING_SLOW : public utils::ActiveObject {
  public:
    POLLING_SLOW();
    uint16_t breath_ticks(void) { return _breath_ticks; }
    uint32_t total_seconds;       // hitfull, as uptime count
    static uint32_t total_seconds_hitless; //hitless, as operation time

  private:
    void spin(void);
    static constexpr int POLLING_SLOW_STACKSIZE = 10 * 256;
    uint16_t _breath_ticks = 0;
};

void siop_check_VOA_flag(float siopDbm);
void siop_ctrl_loop();
void check_alarm_siop(int16_t siop_0p01_dbm);
float att_fun(float Att);
float linear(float *x, float *y, float input);
void icr_pi_ctrl_loop();
void soa_pw_ctrl_loop();

void check_alarm_laser_tx_power_c();
void check_alarm_laser_tx_temperature_b(uint16_t);
void check_alarm_laser_rx_power_b();
void check_alarm_laser_rx_temperature_b(uint16_t);
void check_alarm_laser_rx_bias_current_b();
void check_alarm_module_rx_power_b();
void check_alarm_module_temperature_a();
void register_scan_fill();
void faws_type_a_scan();
void faws_type_b_scan();
void faws_type_c_scan();
void fill_ph_dac();
void fill_b600();
uint16_t glb_alrm_summary();
void check_fsm_point();

void check_alarm_modulator_bias_b();
void handle_alarm_warning_uint_high(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm);
void handle_alarm_warning_uint_low(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
                               uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm,
                               uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm);

void handle_alarm_warning_int(int16_t current_value, int16_t high_alarm, int16_t high_warn, int16_t low_warn, int16_t low_alarm,
  uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm, 
  uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm);

void handle_alarm_warning_uint(uint16_t current_value, uint16_t high_alarm, uint16_t high_warn, uint16_t low_warn, uint16_t low_alarm,
  uint16_t status_addr, uint8_t status_bit_high_alarm, uint8_t status_bit_high_warn, uint8_t status_bit_low_warn, uint8_t status_bit_low_alarm, 
  uint16_t latch_addr, uint8_t latch_bit_high_alarm, uint8_t latch_bit_high_warn, uint8_t latch_bit_low_warn, uint8_t latch_bit_low_alarm);

#ifdef DEBUG
void print_loop_time(uint64_t *last_time, uint32_t *count, const char *str, uint16_t print_interval);
#endif
void update_time_count();
void call_every(uint64_t *last_time, float interval_seconds, void (*func)());

} // namespace msa
} // namespace app

extern app::msa::POLLING task_polling;

extern app::msa::POLLING_SLOW task_polling_slow;
