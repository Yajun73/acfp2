#pragma once

#include "app_vio.h"
#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>

namespace app {
namespace msa {

class PM : public utils::ActiveObject { //PM TICK
  public:
    static constexpr uint32_t pm_int = 0x00000002UL;
    PM();
    inline __attribute__((always_inline)) uint32_t pm_int_set() {
        uint32_t val = pm_int;
        return _mq.put(&val, 0, 0);
    }

  private:
    void spin(void);
    static constexpr int PM_STACKSIZE = 6 * 256;
    utils::rtos::message_queue _mq;
};

class PMTimer {
  public:
    PMTimer();
    void enable();
    void disable();
    void isr(void);
    void interval(uint8_t val);
    uint8_t interval();
    uint16_t count = 0;
    uint32_t total_seconds = 0;
    mcu::gpio::Pin _clk_sec;
};

} // namespace msa
} // namespace app

extern app::msa::PM task_pm;
extern app::msa::PMTimer pm_timer;
