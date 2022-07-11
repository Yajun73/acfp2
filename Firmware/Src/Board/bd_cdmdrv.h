/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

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
    
    uint16_t temperature();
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