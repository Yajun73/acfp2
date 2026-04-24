#pragma once

#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_rtos.h"

namespace bd {
namespace cdm {

using F32 = float;

class Driver {
public:
    static constexpr uint16_t MACOM_DRV = 0x4d41;
    static constexpr uint16_t INPHI_DRV = 0x21b8;
    static constexpr uint16_t NEOSEMI_DRV = 0x1506;

    uint16_t Gain[4];
    uint16_t PeakingDetector[4];      // PeakingDetector peak-detector
    uint16_t PeakControl;               // DriverPkctl vpeak
    bool initialized_cfg;

    Driver(mcu::spi::SPI_BasicMaster &, mcu::gpio::ID);
    ~Driver() = default;

    void initialize(void);

    void regw(uint32_t);
    uint16_t regr(uint16_t);

    uint32_t spi(uint32_t);

    uint16_t drv_type();

    void gain(uint16_t ch, uint16_t g);
    uint16_t gain(uint16_t ch);
    void peakctl(uint16_t ch, uint16_t p);
    uint16_t peakctl(uint16_t ch);
    uint16_t peak_detector(uint16_t ch);
    
    float temperature();
    utils::rtos::mutex mutex_;

private:
    static constexpr F32 VREF = 3.3f;
    mcu::spi::SPI_BasicMaster &_spi;
    mcu::gpio::Pin _cs;

    void tx(const uint8_t *, size_t);
    void rx(uint8_t *, size_t);
    void xic(const uint8_t *, uint8_t *, size_t);

    void otp(void);
    void trim(void);
    void reset(void);
    void unblock_digital(void);
    void set_digital(void);

    uint16_t _drv_type;
};

} // namespace cdm
} // namespace bd

extern bd::cdm::Driver cdm_driver;