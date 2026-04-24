/**
 * @brief PCAL6416, the external IO expander.
 *
 * MCU-MAIN I2C1, multiplexed with LTC3884.
 *
 */

#pragma once

#include "mcu_i2c.h"
#include "util_debug.h"

namespace bd {
namespace aio {

using F32 = float;
using F64 = double;
using U32 = uint32_t;
using U16 = uint16_t;

class AD527X {
  public:
    AD527X(mcu::i2c::I2C_BasicMaster &, utils::rtos::mutex &, uint8_t, bool, float);

    void dval(uint16_t dval) {
        rdac(dval);
    }

    uint16_t dval(void) {
        return rdac();
    }

    float aval(void) {
        uint16_t r = rdac();
        return ( (float)r / (float)getResolution()) * _resistance;
    }

    void aval(float val) {
        uint16_t r = (uint16_t)((val / _resistance) * (float)getResolution());
        if (val > _resistance) {
            // utils::debug::printf("5272 aval() overflow, r=%d, av=%10.3f, _resistance=%10.3f, getResolution()=%10.3f \n", r, av, _resistance, (float)getResolution()); 
        }
        rdac(r);
    }

  private:
    mcu::i2c::I2C_BasicMaster &_i2cm;
    utils::rtos::mutex &_mutex;
    uint8_t _dev_addr;
    void cmd_tx(uint16_t cmd);
    bool isAD5274() { return _is_5274; };
    uint16_t getResolution() { return isAD5274() ? 0xff : 0x3ff; }; // AD5274 -> 255, AD5272 -> 1023

    bool _is_5274;
    float _resistance;
    void rdac(uint16_t rdacVal);
    uint16_t rdac(void);

  protected:
    static constexpr U32 COMMAND_WRITE_RDAC = 0b0001;
    static constexpr U32 COMMAND_READ_RDAC = 0b0010;
};

} // namespace aio
} // namespace bd
#if defined(MCU_MAIN)
extern bd::aio::AD527X ad5272;
#elif defined(MCU_ABC)
extern bd::aio::AD527X ad5274;
#endif
