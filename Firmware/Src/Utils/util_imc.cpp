/*====================================================================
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

/**
 * @brief IMC (Inter-MCU Communication) Implementation file
 *
 */

#include <cstring>
#include "prj_common.h"
#include "app_debug.h"
#include "app_msa.h"
#include "mcu_gpio.h"
#include "oc_cdm.h"
#include "util_crc.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_log.h"
#include <debugio.h>
namespace utils {
namespace imc {

int8_t wait_for_cip() {
#if !HAS_IMC
    return 0;
#endif
    uint64_t lastTime = sys_hrc.current();
    while (imc_master.cip()) {
        if (abs(sys_hrc.current()-lastTime)> IMC_TIMEOUT_IN_SECONDS * utils::clock::hrc::TICKS_PER_S) {
#ifdef DEBUG
            utils::debug::printf("wait_for_cip timeout!\n");
#endif
            return IMC_RETURN_ERROR;
        }
    }
    return IMC_RETURN_OK;
}
int8_t wait_for_idle(){
#if !HAS_IMC
    return 1;
#endif
    uint64_t lastTime = sys_hrc.current();
    uint16_t retry_times=0;
    while (!imc_master.idle()){
        if(retry_times > 3){
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            task_fsm.goto_fault(app::msa::FAULT_OTHER_IMC);
            return IMC_RETURN_ERROR;
        }
        if(abs(sys_hrc.current()-lastTime)> IMC_TIMEOUT_IN_SECONDS * utils::clock::hrc::TICKS_PER_S){
            retry_times ++;
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC,1); //flag
            imc_master.reset();  //main_mcu i2c-imc reset
            // imc_reset();    //notice slave_mcu to  i2c-imc reset    
        }
    }
    return IMC_RETURN_OK;
}
void imc_reset(){
#if !HAS_IMC
    return;
#endif
    mcu::gpio::Pin mcu_int_main(mcu::gpio::ID::MCU_INT_MAIN);
    mcu_int_main.state(mcu::gpio::State::HIGH); // ABC's I2C is perhaps dead, notify abc to reset I2C
    sys_hrc.wait_us(10 * 1000);
    // utils::rtos::delay(200);
    mcu_int_main.state(mcu::gpio::State::LOW);
}

IMC_Master::IMC_Master(mcu::i2c::I2C_BasicMaster &i2cm, utils::rtos::mutex &mutex)
    : _i2cm{i2cm}, _mutex{mutex} {}

void IMC_Master::regw(uint16_t regaddr, uint16_t regval) {
#if !HAS_IMC
    return;
#endif
    uint8_t buf[4];
    uint16_t timout_count_tx = 0;
loop:
    buf[0] = regaddr & 0xff;
    buf[1] = regaddr >> 8;

    buf[2] = regval & 0xff;
    buf[3] = regval >> 8;
    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(IMC_SLAVE_ADDR, buf, 4)) {
#ifdef DEBUG
        utils::debug::printf("regw tx=-9,loop \n");
#endif
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC,1); //flag
            _i2cm.reset();  //main_mcu i2c-imc reset
            // imc_reset();    //notify slave_mcu to  i2c-imc reset
        }
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RWTXIP,1); //regw_tx in process
        goto loop;
    }
    sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RWTXIP,0); //regw_tx finish
}

uint16_t IMC_Master::regr(uint16_t regaddr) {
#if !HAS_IMC
    return 0;
#endif
    uint8_t buf[2];
    uint16_t timout_count_tx = 0;
    uint16_t timout_count_rx = 0;
    // static uint32_t xxxzzz = 0;

loop:
    buf[0] = regaddr & 0xff;
    buf[1] = regaddr >> 8;

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(IMC_SLAVE_ADDR, buf, 2)) {
#ifdef DEBUG
        utils::debug::printf("regr tx=-9,loop \n");
#endif
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC,1); //flag
            _i2cm.reset();
            // imc_reset();
        }
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RRTXIP,1); //regr_tx in process
        goto loop;
    }
    sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RRTXIP,0); //regr_tx finish

    buf[0] = 0x03; // asssume cip, to avoid slave no response, but master think
                   // slave is idle.
    buf[1] = 0x02;

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.rx(IMC_SLAVE_ADDR, buf, 2)) {
#ifdef DEBUG
        utils::debug::printf("regr rx=-9,loop \n");
#endif
        timout_count_rx++;
        if (timout_count_rx > IMC_TRY_COUNT) {
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC,1); //flag
            _i2cm.reset();
            // imc_reset();
            // xxxzzz += 1;
        }
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RRRXIP,1); //regr_rx in process
        goto loop;
    }
    sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_IMC_RRRXIP,0); //regr_rx finish

    return (buf[1] << 8) | buf[0];
}
void IMC_Master::regw_dld(uint16_t reg_addr, const uint8_t *datap, size_t len) {
#if !HAS_IMC
    return;
#endif
    uint8_t len_buf = len +2;
    // uint8_t buf[len_buf];
    uint8_t *buf = (uint8_t *)malloc(len_buf * sizeof(uint8_t));
    uint16_t timout_count_tx = 0;
loop:
    buf[0] = reg_addr & 0xff;
    buf[1] = reg_addr >> 8;
    memcpy(buf +2, datap,len);

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(0x04, buf, len_buf)) {
#ifdef DEBUG
        utils::debug::printf("regw tx=-9,loop \n");
#endif
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            free(buf);
            return;
        }
        goto loop;
    }
    free(buf);
}

void IMC_Master::regr_dld(uint16_t reg_addr, uint8_t *datap, size_t len) {
    uint8_t buf1[2];
    uint8_t buf2[len];
    uint16_t timout_count_tx = 0;
    uint16_t timout_count_rx = 0;

loop:
    buf1[0] = reg_addr & 0xff;
    buf1[1] = reg_addr >> 8;

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(0x04, buf1, 2)) {
#ifdef DEBUG
        utils::debug::printf("regr tx=-9,loop \n");
#endif
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            return;
        }
        goto loop;
    }

    memset(buf2, 0, len);

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.rx(0x04, buf2, len)) {
#ifdef DEBUG
        utils::debug::printf("regr rx=-9,loop \n");
#endif
        timout_count_rx++;
        if (timout_count_rx > IMC_TRY_COUNT) {
            return;
        }
        goto loop;
    }
    memcpy(datap,buf2,len);
    return;
}


bool IMC_DIO::state(void) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return false;
    }
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f02);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return false;
        }
        goto loop;
    }

    if (imc_master.regr(0x9c01) == 2) {
        bool ret;
        ret = imc_master.regr(0x9c03);
        imc_master.mutex_release();
        return ret;
    } else {
        imc_master.mutex_release();
        return false;
    }
}

void IMC_DIO::state(bool s) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c03, (uint16_t)s);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f03);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            // app::msa::MSA::internal_write(0x90e1, timout_count);
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_AIN::val(float &aval, uint16_t &dval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f04);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }
    if (imc_master.regr(0x9c01) == 4) {
        dval = imc_master.regr(0x9c03);
        float v;
        uint16_t b[2];
        b[0] = imc_master.regr(0x9c04);
        b[1] = imc_master.regr(0x9c05);
        memcpy(&v, (void *)b, sizeof(v));
        aval = v;
    } else {
        aval = 0.0f;
        dval = 0;
    }
    imc_master.mutex_release();
}

// void IMC_AOUT::val(float &aval, uint16_t &dval) {
//     imc_master.mutex_acquire();
//     uint16_t timout_count = 0;
// loop:
//     if(IMC_RETURN_OK != wait_for_idle()){
//         imc_master.mutex_release();
//         return;
//     }
//     imc_master.regw(0x9c02, _id);
//     imc_master.regw(0x9c01, 1);
//     imc_master.regw(0x9c00, 0x0f05);

//     // while (imc_master.cip())
//     //     ;
//     if (wait_for_cip() == -9) {
//         // timout_count++;
//         if (timout_count++ > IMC_TRY_COUNT) {
//             imc_master.mutex_release();
//             return;
//         }
//         goto loop;
//     }

//     if (imc_master.regr(0x9c01) == 4) {
//         dval = imc_master.regr(0x9c03);
//         float v;
//         uint16_t b[2];
//         b[0] = imc_master.regr(0x9c04);
//         b[1] = imc_master.regr(0x9c05);
//         memcpy(&v, b, sizeof(v));
//         aval = v;
//     } else {
//         aval = 0.0f;
//         dval = 0;
//     }
//     imc_master.mutex_release();
// }

void IMC_AOUT::vals(uint16_t &dval, float &aval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f05);

    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }

    if (imc_master.regr(0x9c01) == 4) {
        dval = imc_master.regr(0x9c03);
        float v;
        uint16_t b[2];
        b[0] = imc_master.regr(0x9c04);
        b[1] = imc_master.regr(0x9c05);
        memcpy(&v, b, sizeof(v));
        aval = v;
    } else {
        aval = 0.0f;
        dval = 0;
    }
    imc_master.mutex_release();
}

void IMC_AOUT::aval(float aval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, _id);
    float v;
    uint16_t b[2];
    v = aval;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c03, b[0]);
    imc_master.regw(0x9c04, b[1]);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f05);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_AOUT::dval(uint16_t dval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c03, dval);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f05);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            // app::msa::MSA::internal_write(0x90e5, timout_count);
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_ABC::setting(int freq, int amp, int theta, int iter) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c03, freq);
    imc_master.regw(0x9c04, amp);
    imc_master.regw(0x9c05, theta);
    imc_master.regw(0x9c06, iter);
    imc_master.regw(0x9c01, 5);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }

    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90e6, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }
    imc_master.mutex_release();
}

void IMC_ABC::setDefaultSettings() {
    setting(1, 400, 0, 512);
    for (int i = 0; i < 6; i++) {
        if (sys_msa.ENABLE_ABC_MODE_SWITCH()) {
            if (0 == i % 3) {
                theta(i, 120);
                pid(i, 3e-4, 7e-5, 0.0, -100.0, 100);
                method(i, 0);
            } else {
                theta(i, 70);
                pid(i, 5e-5, 1.0e-5, 0.0, -500.0, 500);
                method(i, 1);
            }
        } else {
            theta(i, 300);
            method(i, 0);
            if (0 == i % 3)
                pid(i, 1.5e-5, 3e-6, 0.0, -2000.0, 2000);
            else
                pid(i, 1.5e-5, 3e-6, 0.0, -2000.0, 2000);
        }
    }
}

void IMC_ABC::setting(int &freq, int &amp, int &theta, int &iter) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }

    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90e7, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }
    assert(imc_master.regr(0x9c01) == 4);
    freq = imc_master.regr(0x9c02);
    amp = imc_master.regr(0x9c03);
    theta = imc_master.regr(0x9c04);
    iter = imc_master.regr(0x9c05);
    imc_master.mutex_release();
}

void IMC_ABC::pid(int ph, float p, float i, float d, float i_min, float i_max) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;
loop:
    float v;
    uint16_t b[2];
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c03, ph);
    v = p;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c04, b[0]);
    imc_master.regw(0x9c05, b[1]);
    v = i;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c06, b[0]);
    imc_master.regw(0x9c07, b[1]);
    v = d;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c08, b[0]);
    imc_master.regw(0x9c09, b[1]);
    v = i_min;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c0a, b[0]);
    imc_master.regw(0x9c0b, b[1]);
    v = i_max;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c0c, b[0]);
    imc_master.regw(0x9c0d, b[1]);
    imc_master.regw(0x9c01, 12);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90e8, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }
    imc_master.mutex_release();
}

void IMC_ABC::pid(int ph, float &p, float &i, float &d, float &i_min,
                  float &i_max) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;

loop:
    float v;
    uint16_t b[2];

    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90e9, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }

    assert(imc_master.regr(0x9c01) == 10);

    b[0] = imc_master.regr(0x9c02);
    b[1] = imc_master.regr(0x9c03);
    memcpy(&v, b, sizeof(v));
    p = v;

    b[0] = imc_master.regr(0x9c04);
    b[1] = imc_master.regr(0x9c05);
    memcpy(&v, b, sizeof(v));
    i = v;

    b[0] = imc_master.regr(0x9c06);
    b[1] = imc_master.regr(0x9c07);
    memcpy(&v, b, sizeof(v));
    d = v;

    b[0] = imc_master.regr(0x9c08);
    b[1] = imc_master.regr(0x9c09);
    memcpy(&v, b, sizeof(v));
    i_min = v;

    b[0] = imc_master.regr(0x9c0a);
    b[1] = imc_master.regr(0x9c0b);
    memcpy(&v, b, sizeof(v));
    i_max = v;
    imc_master.mutex_release();
}

void IMC_ABC::service(uint16_t sta) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;
loop:
    // clear abc successful flag
    app::msa::MSA::internal_write_bit(0x9008, 4, 0);
    service_start_ticks = sta ? sys_hrc.current() : 0;

    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c03, sta);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90ea, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }
    imc_master.mutex_release();
}

uint16_t IMC_ABC::service(void) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }
    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90eb, timout_count);
    //         imc_master.mutex_release();
    //         return 0;
    //     }
    //     goto loop;
    // }
    assert(imc_master.regr(0x9c01) == 1);
    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

void IMC_ABC::method(uint16_t ph, int m) {
    imc_master.mutex_acquire();
    // uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x0c);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, m);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90ec, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }

    imc_master.mutex_release();
}

uint16_t IMC_ABC::method(uint16_t ph) {
    imc_master.mutex_acquire();

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }
    imc_master.regw(0x9c02, 0x0c);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }

    assert(imc_master.regr(0x9c01) == 1);
    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

void IMC_ABC::theta(uint16_t ph, int t) {
    imc_master.mutex_acquire();

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x0e);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, t);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

uint16_t IMC_ABC::theta(uint16_t ph) {
    imc_master.mutex_acquire();

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }    
    imc_master.regw(0x9c02, 0x0e);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }

    assert(imc_master.regr(0x9c01) == 1);
    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

void IMC_ABC::stage(uint16_t ph, uint16_t t) {
    imc_master.mutex_acquire();

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x10);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, t);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f08);
    // while (imc_master.cip());
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

uint16_t IMC_ABC::stage(uint16_t ph) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }

    imc_master.regw(0x9c02, 0x10);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);

    // while (imc_master.cip());
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return 0;
        }
        goto loop;
    }

    assert(imc_master.regr(0x9c01) == 1);
    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

#if 0
void IMC_ABC::stage_set_all(uint16_t sta) {
    imc_master.mutex_acquire();
//    uint16_t timout_count = 0;
loop:    
    while (!imc_master.idle());
    
    imc_master.regw(0x9c02, 0x11);
    imc_master.regw(0x9c03, sta);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f08);    
    if (wait_for_cip() == -9) { goto loop; }            
    imc_master.mutex_release();
}
#endif

uint16_t IMC_ABC::stage_get_all(void) {
#if !HAS_IMC
    return 0x3f;
#endif
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }

    imc_master.regw(0x9c02, 0x11);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f08);

    // while (imc_master.cip());
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return 0;
        }
        goto loop;
    }

    assert(imc_master.regr(0x9c01) == 1);
    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

void IMC_CDM_DRV::regw_noread(uint32_t regv) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c03, regv >> 16);
    imc_master.regw(0x9c04, regv & 0xffff);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f0a);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return;
        }
        goto loop;
    }

    imc_master.mutex_release();
}

uint16_t IMC_CDM_DRV::regr(uint16_t addr) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }
    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c03, addr);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f0a);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            // app::msa::MSA::internal_write(0x90f6, timout_count);
            imc_master.mutex_release();
            return 0;
        }
        goto loop;
    }

    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();
    return val;
}

void IMC_CDM_DRV::regw(uint32_t regw_addrvalue, uint16_t retrytimes) {
    uint16_t times_count = 0;
    uint16_t regr_addr = (uint16_t)(regw_addrvalue >> 16) + 0x1;
    uint16_t regr_value = (uint16_t)(regw_addrvalue & 0xffff);
    do {
        regw_noread(regw_addrvalue);
        utils::rtos::delay(10);
    } while ((regr(regr_addr) != regr_value) && (++times_count < retrytimes));
    if (times_count >= retrytimes) {
        //log to be added
        app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
        // debug_printf("cdm regw error\n");
        task_fsm.goto_fault(app::msa::FAULT_OTHER_CDM_REGW);
        return;
    }
}

void IMC_CDM_DRV::drv_type() { oc_cdm.drvType = regr(0x0401); }

void IMC_CDM_DRV::gain(uint16_t ch, uint16_t g) {
    uint32_t regv;
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x040a, 0x050a, 0x60a, 0x70a};
        regv = regaddrs[ch] << 16 | g;
        regw(regv);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0410, 0x0510, 0x610, 0x710};
        regv = regaddrs[ch] << 16 | (g << 8);
        regw(regv);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0414, 0x0514, 0x614, 0x714};
        regv = regaddrs[ch] << 16 | (g << 8);
        regw(regv);
    }
}
uint16_t IMC_CDM_DRV::gain(uint16_t ch) {
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x040B, 0x050B, 0x60B, 0x70B};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0411, 0x0511, 0x611, 0x711};
        return regr(regaddrs[ch]) >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0415, 0x0515, 0x615, 0x715};
        return regr(regaddrs[ch]) >> 8;
    }
    return 0;
}

void IMC_CDM_DRV::peakctl(uint16_t ch, uint16_t p) {
    uint32_t regv;
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x040c, 0x050c, 0x60c, 0x70c};
        regv = regaddrs[ch] << 16 | p;
        regw(regv);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0412, 0x0512, 0x612, 0x712};
        regv = regaddrs[ch] << 16 | (p << 8);
        regw(regv);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0416, 0x0516, 0x616, 0x716};
        regv = regaddrs[ch] << 16 | (p << 12);
        regw(regv);
    }
}
uint16_t IMC_CDM_DRV::peakctl(uint16_t ch) {
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x040d, 0x050d, 0x60d, 0x70d};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0413, 0x0513, 0x613, 0x713};
        return regr(regaddrs[ch]) >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0417, 0x0517, 0x617, 0x717};
        return regr(regaddrs[ch]) >> 12;
    }
    return 0;
}

uint16_t IMC_CDM_DRV::peak_detector(uint16_t ch) {
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0405, 0x0407, 0x505, 0x507};
        return regr(regaddrs[ch]);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x0417, 0x0517, 0x617, 0x717};
        // while (1) {
        //     uint16_t regv = regr(regaddrs[ch]);
        //     if (regv & 0x1) {
        //         return regv >> 6;
        //     }
        // }
        uint16_t regv = regr(regaddrs[ch]);
        regv = regr(regaddrs[ch]);
        return regv >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x041d, 0x051d, 0x61d, 0x71d};
        regw(0x04100080 | ch);
        uint16_t regv = regr(regaddrs[ch]);
        return regv >> 6;
    }
    return 0;
}

bool IMC_CDM_DRV::squelch_all(void) {
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        return regr(0x0525);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        return regr(0x040d);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        return regr(0x040d) == 0xf;
    }
    return 0;
}

void IMC_CDM_DRV::squelch_all(bool tf) {
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        if (tf)
            regw(0x05240001);
        else
            regw(0x05240000);
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        if (tf)
            regw(0x040c0001);
        else
            regw(0x040c0000);
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        if (tf)
            regw(0x040c000f);
        else
            regw(0x040c0000);
    }
}

void IMC_UPGRADE::upgrade_start() {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90f7, timout_count);
    //         imc_master.mutex_release();
    //         return;
    //     }
    //     goto loop;
    // }

    imc_master.mutex_release();
}

// bool IMC_UPGRADE::block_done(uint16_t length, uint16_t *data) {
//     uint8_t retry;
//     for (retry = 0; retry < 10; retry++) {
//         if (block_done_one(length, data)) {
//             return true;
//         }
//         utils::rtos::delay(2);
//     }
//     return false; // if CRC error or bad image
// }

bool IMC_UPGRADE::block_done(uint16_t length, uint16_t *data) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return true;
    }

    for (int i = 0; i < length; i++) {
        imc_master.regw(0x9c03 + i, *(data + i));
    }

    auto crc = Crc32(DEFAULT_CRC32_INIT_VALUE, (uint8_t *)data, length * 2);
    imc_master.regw(0x9c03 + length, crc & 0xffff);
    imc_master.regw(0x9c03 + length + 1, crc >> 16);

    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c01, 1 + length + 2);
    imc_master.regw(0x9c00, 0x0f0c);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        // timout_count++;
        if (timout_count++ > IMC_TRY_COUNT) {
            imc_master.mutex_release();
            return false;
        }
        goto loop;
    }

    auto val = imc_master.regr(0x9c02);
    imc_master.mutex_release();

    return (bool)val;
}

bool IMC_UPGRADE::download_complete() {
    imc_master.mutex_acquire();
    //    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return true;
    }

    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90f9, timout_count);
    //         imc_master.mutex_release();
    //         return false;
    //     }
    //     goto loop;
    // }

    uint16_t val = imc_master.regr(0x9c02);
    imc_master.mutex_release();

    if (1 == val) {
        return true;
    } else {
        return false;
    }
}

void IMC_UPGRADE::run_image_A() {
    imc_master.mutex_acquire();
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x04);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    imc_master.mutex_release();
}

void IMC_UPGRADE::run_image_B() {
    imc_master.mutex_acquire();
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    imc_master.mutex_release();
}

void IMC_UPGRADE::copy_image() {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x0a);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

// void IMC_UPGRADE::commit_image_A() {
//     imc_master.mutex_acquire();
// loop:
//     while (!imc_master.idle())
//         ;

//     imc_master.regw(0x9c02, 0x06);
//     imc_master.regw(0x9c01, 1);
//     imc_master.regw(0x9c00, 0x0f0c);
//     // while (imc_master.cip())
//     //     ;
//     if (wait_for_cip() == -9) { goto loop; }
//     imc_master.mutex_release();
// }

// void IMC_UPGRADE::commit_image_B() {
//     imc_master.mutex_acquire();
// loop:
//     while (!imc_master.idle())
//         ;

//     imc_master.regw(0x9c02, 0x07);
//     imc_master.regw(0x9c01, 1);
//     imc_master.regw(0x9c00, 0x0f0c);
//     // while (imc_master.cip())
//     //     ;
//     if (wait_for_cip() == -9) { goto loop; }

//     imc_master.mutex_release();
// }

void IMC_UPGRADE::commit_image(uint16_t image) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, image);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_UPGRADE::commit_image_A() {
    commit_image(0x6);
}

void IMC_UPGRADE::commit_image_B() {
    commit_image(0x7);
}

uint64_t IMC_UPGRADE::version() {
    imc_master.mutex_acquire();
    //    uint16_t timout_count = 0;

loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return 0;
    }

    imc_master.regw(0x9c02, 0x08);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0c);
    // while (imc_master.cip())
    //     ;
    if (wait_for_cip() == -9) {
        goto loop;
    }
    // if (wait_for_cip() == -9) {
    //     timout_count++;
    //     if (timout_count > IMC_TRY_COUNT) {
    //         app::msa::MSA::internal_write(0x90fa, timout_count);
    //         imc_master.mutex_release();
    //         return 0;
    //     }
    //     goto loop;
    // }

    uint64_t ver = 0;
    ver += (uint64_t)imc_master.regr(0x9c02);
    ver += (uint64_t)imc_master.regr(0x9c03) << 16;
    ver += (uint64_t)imc_master.regr(0x9c04) << 32; // inactive image
    ver += (uint64_t)imc_master.regr(0x9c05) << 48;
    imc_master.mutex_release();
    return ver;
}

void IMC_ABC_MCU::ABC_Process_Lowpwr() {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f0d);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_ABC_MCU::ABC_Mode_Switch(int8_t mode) { //mode:1- enable iir, 0-disable iir
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c03, mode);
    imc_master.regw(0x9c02, 0x04);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f0d);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_ABC_MCU::stage_monitor_components(int8_t stage) { //stage:1- enable 0-disable
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c03, stage);
    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f0d);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}



void IMC_FLASH::running_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

bool IMC_FLASH::running_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return false;
    }
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    bool flag = false;
    flag = (1 == imc_master.regr(0x9c02));
    imc_master.mutex_release();
    return flag;
}

void IMC_FLASH::running_flag_set() {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_FLASH::commit_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

bool IMC_FLASH::commit_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return false;
    }
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    bool flag = false;
    flag = (1 == imc_master.regr(0x9c02));
    imc_master.mutex_release();
    return flag;
}

void IMC_FLASH::commit_flag_set() {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_FLASH::valid_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x3);
    imc_master.regw(0x9c01, 3);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

bool IMC_FLASH::valid_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return false;
    }
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x3);
    imc_master.regw(0x9c01, 2);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    bool flag = false;
    flag = (1 == imc_master.regr(0x9c02));
    imc_master.mutex_release();
    return flag;
}

void IMC_FLASH::erase_standby() {
    imc_master.mutex_acquire();
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x4);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f06);
    while (imc_master.cip())
        ;
    imc_master.mutex_release();
}

void IMC_FLASH::write_words_flow(unsigned long lAddr, uint16_t *data, uint16_t len) {
    imc_master.mutex_acquire();
loop:
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }
    for (int i = 0; i < len; i++) {
        imc_master.regw(0x9c05 + i, *(data + i));
    }
    imc_master.regw(0x9c04, (uint16_t)(lAddr >> 16));
    imc_master.regw(0x9c03, (uint16_t)(lAddr & 0xffff));
    imc_master.regw(0x9c02, 0x11);
    imc_master.regw(0x9c01, len + 3);
    imc_master.regw(0x9c00, 0x0f06);
    if (wait_for_cip() == -9) {
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_FLASH::reset() {
    imc_master.mutex_acquire();
    if(IMC_RETURN_OK != wait_for_idle()){
        imc_master.mutex_release();
        return;
    }

    imc_master.regw(0x9c02, 0x14);
    imc_master.regw(0x9c01, 1);
    imc_master.regw(0x9c00, 0x0f06);
    // while (imc_master.cip())
    //     ;
    imc_master.mutex_release();
}


uint32_t IMC_FLASH::read_msa(uint16_t addr) {
    imc_master.mutex_acquire();
    uint16_t val = imc_master.regr(addr);
    imc_master.mutex_release();
    return val;
}

void IMC_FLASH::write_msa(uint16_t addr, uint16_t val) {
    imc_master.mutex_acquire();
    imc_master.regw(addr, val); // note: addr should not equal DDB_BASEADDR 0x9C00
    imc_master.mutex_release();
}


} // namespace imc
} // namespace utils
