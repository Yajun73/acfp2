#pragma once

#include "mcu_gpio.h"
#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>
#include "app_msa.h"

namespace app {
namespace odcc {

bool cb_9400(uint16_t val, uint16_t oldVal);
bool cb_9445(uint16_t val, uint16_t oldVal);

class ODCC {
  public:
    ODCC() {};

  private:
};

}
}

extern app::odcc::ODCC odcc;
