/**
 * @brief AD5592, 12-bits 8-channels ADC/DAC
 *
 * MCU_MAIN SPI0, multiplexed with S25FL064, the external FLASH.
 * to control ICR: GA_XI/XQ/YI/YQ, OA_XI/XQ/YI/YQ
 */

#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_rtos.h"
#include <stdint.h>

namespace bd {
namespace aio {

using F32 = float;
using F64 = double;
using U32 = uint32_t;
using U16 = uint16_t;

class AD5668 {
  public:
    void aval(int, float);
    float aval(int ch) { return _avals[ch]; }
    void dval(int, uint16_t);
    uint16_t dval(int ch) { return _dvals[ch]; }

    AD5668(mcu::spi::SPI_BasicMaster &, mcu::gpio::ID);
    ~AD5668() = default;
    utils::rtos::mutex mutex_;

  protected:
    static constexpr F32 AD5668VREF = 2.5f;
    static constexpr U32 FULLSCALE = 0xFFFF;
    static constexpr U32 COMMAND_WRITE_UPDATE_DAC_N = 0b0011;

  private:
    mcu::spi::SPI_BasicMaster &_spi;
    mcu::gpio::Pin _cs;
    uint16_t _dvals[8];
    float _avals[8];

    void cmd_tx(uint32_t cmd);
    void tx(const uint8_t *data, size_t len);
    void rx(uint8_t *data, size_t len);
};

} // namespace aio
} // namespace bd


extern bd::aio::AD5668 ad5668;