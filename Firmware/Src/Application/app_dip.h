#pragma once

#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>

namespace app {
namespace msa {

#define DIP_QUEUE_CAPACITY 32

typedef struct {
    uint8_t action;
    uint16_t addr;
    uint16_t val;
    uint16_t old_val;
} DIP_ITEM;

class DIP_QUEUE {
  public:
    DIP_QUEUE(){};
    bool enqueue(uint8_t action, uint16_t addr, uint16_t val, uint16_t old_val);
    DIP_ITEM *dequeue();
    inline bool is_empty() { return _size == 0; }
    inline void empty() {
        _size = 0;
        _rear = 0;
        _front = 0;
    }
    inline bool is_full() { return _size == DIP_QUEUE_CAPACITY; }

  private:
    DIP_ITEM _queue[DIP_QUEUE_CAPACITY];
    uint16_t _size = 0;
    uint16_t _rear = 0;
    uint16_t _front = 0;
};

class DIP : public utils::ActiveObject {
  public:
    DIP();
    void write(uint16_t addr, uint16_t val, uint16_t);
    uint16_t breath_ticks(void) { return _breath_ticks; }

  private:
    static constexpr int WRITE_ACTION = 0;
    static constexpr int READ_ACTION = 1;
    void spin(void);
    static constexpr int DIP_STACKSIZE = 8 * 256;
    uint16_t _breath_ticks = 0;
};

class PIN_DIP : public utils::ActiveObject {
  public:
    PIN_DIP();
    void lowpwr_int_ToHiPwrDown();
    void lowpwr_int_ToTxTurnOff();
    void fault_int();
    void notify_set_alm_pin(bool en);
    void update_operation_time();
    void update_module_alarm_temp_time();
    void breath_trigger();
    void lookup_cb(uint16_t addr, uint16_t val, uint16_t oldVal);
    uint16_t breath_ticks(void) { return _breath_ticks; }

  private:
    static constexpr int LPWR_INT_ACTION = 2;
    static constexpr int SET_ALM_PIN_ACTION = 3;
    static constexpr int UPDATE_OP_TIME_ACTION = 4;
    static constexpr int BREATH_TRIGGER_ACTION = 5;
    static constexpr int UPDATE_ALRM_TEMP_TIME_ACTION = 6;
    // static constexpr int LOOKUP_CB_ACTION = 8;
    static constexpr int PIN_DIP_STACKSIZE = 4 * 256;
    void spin(void);
    utils::rtos::message_queue _mq;
    uint16_t _breath_ticks = 0;
};

} // namespace msa
} // namespace app

extern app::msa::DIP task_dip;
extern app::msa::PIN_DIP pin_dip;
