/**
 * @brief LTC3884, Dual Output PolyPhase Step-Down Controller.
 *
 * MCU-MAIN, I2C1, multiplexed with PCAL6416, the external IO Expander.
 * to control VDD of DSP.
 *
 */

#pragma once

#include "mcu_i2c.h"
#include "util_clock.h"

namespace bd {
namespace dsp {

class LTC3884 {
  public:
    LTC3884(mcu::i2c::I2C_BasicMaster &, utils::rtos::mutex &, uint16_t);

    void linear_5s_11s(uint16_t val, int &mantissa, int &exponent);

    void mfr_id(void);
    void mfr_spec_id(void);
    void mfr_model(void);
    uint8_t mfr_common(void);

    uint8_t read_byte(const uint8_t reg);
    void write_byte(const uint8_t reg, const uint8_t val);
    int write_byte_withcheck(const uint8_t reg, const uint8_t val);
    uint16_t read_word(const uint8_t reg);
    void write_word(const uint8_t reg, const uint16_t val);

    void Initialize();

    float temperature();
    
    uint16_t vout_val; // dac

    inline uint16_t get_dac_by_mv(float mv) {
      return (uint16_t)(mv * 0x1000 / 1000);
    }

    inline float get_mv_by_dac(uint16_t dac) {
      return (float)(dac * 1000) / 4096.0f;
    }
    static constexpr int RD_SHIFT = 0;
    static const uint8_t VOUT_COMMAND = 0x21;
    static const uint8_t VOUT_MAX = 0x24;
    static const uint8_t VIN_ON = 0x35;
    static const uint8_t VIN_OFF = 0x36;
    static const uint8_t VOUT_OV_FAULT_LIMIT = 0x40; // over voltage
    static const uint8_t VOUT_UV_FAULT_RESPONSE = 0x45; // under voltage
    static const uint8_t IOUT_OC_FAULT_RESPONSE = 0x47; // overcurrent
    static const uint8_t OT_FAULT_RESPONSE = 0x50; // over temperature
    static const uint8_t UT_FAULT_RESPONSE = 0x54; // under temperature
    static const uint8_t VIN_UV_WARN_LIMIT = 0x58; // under voltage
    static const uint8_t MFR_FAULT_RESPONSE = 0xd5;
    static const uint8_t FREQUENCY_SWITCH = 0x33;
    static const uint8_t IOUT_CAL_GAIN = 0x38;
    static const uint8_t UT_FAULT_LIMIT = 0x53;
    static const uint8_t MFR_PWM_MODE = 0xd4;

    static const uint8_t MFR_CONFIG_ALL = 0xd1;
    static const uint8_t MFR_PWM_COMP = 0xd3;
    static const uint8_t MFR_PWM_CONFIG = 0xf5;

    static const uint8_t READ_TEMPERATURE_2 = 0x8E; //Internal die junction temperature

  private:
    mcu::i2c::I2C_BasicMaster &_i2cm;
    utils::rtos::mutex &_mutex;
    uint16_t _dev_addr;

    static constexpr int I2C_WAITTIME = 0; // in unit of us
};

} // namespace dsp
} // namespace bd
extern bd::dsp::LTC3884 ltc3884;
