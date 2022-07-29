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

#include <cassert>
#include "prj_common.h"
#include "bd_cdmdrv.h"
#include "oc_cdm.h"
#include "util_debug.h"

namespace bd {
namespace cdm {

const osMutexAttr_t CDMDRV_MUTEX_ATTR = {
    "CDMDRV",                                // human readable mutex name
    osMutexRecursive | osMutexPrioInherit, // attr_bits
    NULL,                                  // memory for control block
    0U                                     // size for control block
};

Driver::Driver(mcu::spi::SPI_BasicMaster &spi, mcu::gpio::ID cs_id) : _spi{spi}, _cs{cs_id}, mutex_{&CDMDRV_MUTEX_ATTR} {
    #if HAS_MODULE_HITLESS
    if(a_cfp2::hitless_flag) {
        return;
    }
    #endif
    initialized_cfg = false;
    _drv_type = 0;
}

void Driver::tx(const uint8_t *datap, size_t len) {
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                            BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=0
    _spi.tx(datap, len);
}

void Driver::rx(uint8_t *datap, size_t len) {
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                            BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=0
    _spi.rx(datap, len);
}

void Driver::xic(const uint8_t *tx_datap, uint8_t *rx_datap, size_t len) {
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                            BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=0
    _spi.xic(tx_datap, rx_datap, len);
}

void Driver::regw(uint32_t regv) {
    mutex_.acquire(osWaitForever);
    uint8_t buf[4];
    buf[0] = regv >> 24;
    buf[1] = regv >> 16;
    buf[2] = regv >> 8;
    buf[3] = regv >> 0;
    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 4);
    _cs.state(mcu::gpio::State::HIGH);
    mutex_.release();
}

uint16_t Driver::regr(uint16_t regaddr) {
    mutex_.acquire(osWaitForever);
    uint8_t buf[2];
    buf[0] = regaddr >> 8;
    buf[1] = regaddr >> 0;
    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    rx(buf, 2);
    _cs.state(mcu::gpio::State::HIGH);
    mutex_.release();
    return buf[0] << 8 | buf[1];
}

uint32_t Driver::spi(uint32_t msg) {
    mutex_.acquire(osWaitForever);
    uint32_t tx, rx;
    tx = msg;
    xic((uint8_t *)&tx, (uint8_t *)&rx, sizeof(tx));
    mutex_.release();
    return rx;
}

void Driver::otp(void) {
    mutex_.acquire(osWaitForever);

    uint32_t buf;

    // OTP
    buf = 0x04341819;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x04360018;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x0434181B;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x0434181A;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x04341818;
    tx((uint8_t *)&buf, sizeof(buf));
    mutex_.release();
}

void Driver::trim(void) {
    mutex_.acquire(osWaitForever);

    uint32_t buf;

    // trim
    buf = 0x04300033;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x04286000;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x05280000;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x0628e000;
    tx((uint8_t *)&buf, sizeof(buf));
    buf = 0x0728e000;
    tx((uint8_t *)&buf, sizeof(buf));
    mutex_.release();
}

void Driver::reset(void) {
    mutex_.acquire(osWaitForever);

    uint32_t buf;
    buf = 0x040a0001;
    tx((uint8_t *)&buf, sizeof(buf));
    mutex_.release();
}

void Driver::unblock_digital(void) {
    mutex_.acquire(osWaitForever);

    uint32_t buf;
    buf = 0x04340000;
    tx((uint8_t *)&buf, sizeof(buf));
    mutex_.release();
}

void Driver::set_digital(void) {
    mutex_.acquire(osWaitForever);

    uint32_t buf;
    buf = 0x040eff02;
    tx((uint8_t *)&buf, sizeof(buf));
    mutex_.release();
}

uint16_t Driver::drv_type() {
#if !HAS_CDM
    return 0;
#endif
    if (_drv_type) {
        return _drv_type;
    }
    _drv_type = regr(0x0401);
#ifdef DEBUG
    utils::debug::printf("_drv_type=0x%x\n", _drv_type);
#endif    
    return _drv_type;
}

void Driver::gain(uint16_t ch, uint16_t g) {
#if !HAS_CDM
    return;
#endif
    uint32_t regv;
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x040a, 0x050a, 0x60a, 0x70a};
        regv = regaddrs[ch] << 16 | g;
        regw(regv);
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0410, 0x0510, 0x610, 0x710};
        regv = regaddrs[ch] << 16 | (g << 8);
        regw(regv);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0414, 0x0514, 0x614, 0x714};
        regv = regaddrs[ch] << 16 | (g << 8);
        regw(regv);
    }
}

uint16_t Driver::gain(uint16_t ch) {
#if !HAS_CDM
    return 0;
#endif
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x040B, 0x050B, 0x60B, 0x70B};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0411, 0x0511, 0x611, 0x711};
        return regr(regaddrs[ch]) >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0415, 0x0515, 0x615, 0x715};
        return regr(regaddrs[ch]) >> 8;
    }
}

void Driver::peakctl(uint16_t ch, uint16_t p) {
#if !HAS_CDM
    return;
#endif
    uint32_t regv;
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x040c, 0x050c, 0x60c, 0x70c};
        regv = regaddrs[ch] << 16 | p;
        regw(regv);
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0412, 0x0512, 0x612, 0x712};
        regv = regaddrs[ch] << 16 | (p << 8);
        regw(regv);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0416, 0x0516, 0x616, 0x716};
        regv = regaddrs[ch] << 16 | (p << 12);
        regw(regv);
    }
}

uint16_t Driver::peakctl(uint16_t ch) {
#if !HAS_CDM
    return 0;
#endif
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x040d, 0x050d, 0x60d, 0x70d};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0413, 0x0513, 0x613, 0x713};
        return regr(regaddrs[ch]) >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0417, 0x0517, 0x617, 0x717};
        return regr(regaddrs[ch]) >> 12;
    }
}

uint16_t Driver::peak_detector(uint16_t ch) {
#if !HAS_CDM
    return 0;
#endif
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0405, 0x0407, 0x505, 0x507};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x0417, 0x0517, 0x617, 0x717};
        uint16_t regv = regr(regaddrs[ch]);
        regv = regr(regaddrs[ch]); //read twice
        return regv >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x041d, 0x051d, 0x61d, 0x71d};
        regw(0x04100080 | ch);
        uint16_t regv = regr(regaddrs[ch]);
        return regv >> 6;
    }
}

float Driver::temperature() {
#if !HAS_CDM
    return 0;
#endif
    if (oc::cdm::CDM::MACOM_DRV == drv_type()) {
        uint16_t register_code = regr(0x0423);        // 0x0211<<1|1
        float temp = -314.58+ register_code*0.2706;
        return temp;        // 0x0211<<1|1
    } else if (oc::cdm::CDM::INPHI_DRV == drv_type()) {
        uint16_t regv = regr(0x0419);
        regv = regr(0x0419); //read twice
        uint16_t register_code = regv >> 8;
        float temp = 300.0 - register_code*1.76;
        return temp;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == drv_type()) {
        uint16_t regaddrs[4] = {0x041d, 0x051d, 0x61d, 0x71d};
        regw(0x04100080 | 4);   //ADCEN ADSEL = 0b100(Temp-sensor)
        uint16_t regv = regr(0x041F);
        uint16_t register_code = regv >> 6;
        float temp = 512.42 - register_code*1.0302;
        return temp;
    }
}
void Driver::initialize(void) {
    // seems MACOM doesn't need initialization
}

} // namespace cdm
} // namespace bd