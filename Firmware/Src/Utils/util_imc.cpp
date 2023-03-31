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
#include "app_ddm.h"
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

uint16_t IMC_Master::_regs_shadow[IMC_DDB_SIZE];

IMC_Master::IMC_Master(mcu::i2c::I2C_BasicMaster &i2cm, utils::rtos::mutex &mutex)
    : _i2cm{i2cm}, _mutex{mutex} {}

bool IMC_Master::idle(void) {
    return !cip();
}

#if HAS_IMC_PIN
bool IMC_Master::cip(void) {
    return mcu::gpio::imc_is_busy();
}
#else
bool IMC_Master::cip(void) {
    return regr(0x9c00) == (DDB_STATUS_CMD_IN_PROGRESS << 8 | DDB_CIP_MESSAGE_CMD_EXEC);
}
#endif

#if HAS_IMC_PIN
bool IMC_Master::wait_for_idle() {
    while (!idle()) {
        sys_hrc.delay(1);
    }
    return true;
}
#else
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_TIMEOUT,1); //flag
            imc_master.reset();  //main_mcu i2c-imc reset
            // imc_reset();    //notice slave_mcu to  i2c-imc reset    
        }
    }
    return IMC_RETURN_OK;
}
#endif

void IMC_Master::resetImcSlave(){
    mcu::gpio::Pin imc_int(mcu::gpio::ID::MCU_INT_MAIN);//named I, actually O
    imc_int.state(mcu::gpio::State::LOW);
    sys_hrc.wait_us(100);
    imc_int.state(mcu::gpio::State::HIGH);
    _i2cm.reset();
    sys_hrc.wait_us(1000*1000);//wait for slave ready
}

int IMC_Master::regw(uint16_t regaddr, uint16_t regval) {
#if !HAS_IMC
    return IMC_RETURN_OK;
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR, app::msa::COM_FLAG_IMC_TIMEOUT,1); //flag
            if(sys_msa.internal_read_bit(0x900a,3)) {
                resetImcSlave();
            }
            // return IMC_RETURN_TIMEOUT;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR, app::msa::COM_FLAG_IMC_RWTXIP,1); //regw_tx in process
        sys_hrc.delay(1);
        goto loop;
    }
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR, app::msa::COM_FLAG_IMC_RWTXIP,0); //regw_tx finish
    if(regaddr < (IMC_BASEADDR + IMC_DDB_SIZE) && regaddr >= IMC_BASEADDR) { //except msa
        _regs_shadow[regaddr - IMC_BASEADDR] = regval;
    }
    return IMC_RETURN_OK;
}

uint16_t IMC_Master::regr(uint16_t regaddr) {
#if !HAS_IMC
    return IMC_RETURN_OK;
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
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_TIMEOUT,1); //flag
            if(sys_msa.internal_read_bit(0x900a,3)) {
                resetImcSlave();
            }
            // return IMC_RETURN_TIMEOUT;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_RRTXIP,1); //regr_tx in process
        sys_hrc.delay(5);
        goto loop;
    }
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_RRTXIP,0); //regr_tx finish

    buf[0] = 0x03; // asssume cip, to avoid slave no response, but master think slave is idle.
    buf[1] = 0x02;

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.rx(IMC_SLAVE_ADDR, buf, 2)) {
#ifdef DEBUG
        utils::debug::printf("regr rx=-9,loop \n");
#endif
        timout_count_rx++;
        if (timout_count_rx > IMC_TRY_COUNT) {
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_TIMEOUT,1); //flag
            if(sys_msa.internal_read_bit(0x900a,3)) {
                resetImcSlave();
            }
            // return IMC_RETURN_TIMEOUT;
        }
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_RRRXIP,1); //regr_rx in process
        sys_hrc.delay(5);
        goto loop;
    }
    sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_IMC_RRRXIP,0); //regr_rx finish
    uint16_t regval = (buf[1] << 8) | buf[0];
    if(regaddr < (IMC_BASEADDR + IMC_DDB_SIZE) && regaddr >= IMC_BASEADDR) {    //except msa
        _regs_shadow[regaddr - IMC_BASEADDR] = regval;
    }
    return regval;
}

bool IMC_Master::forward_to_slave(uint16_t _9c00) { // forward ddb command to slave
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    for (int i = 0; i < sys_ddbg._regs[1]; i++) {
        imc_master.regw(0x9c02 + i, sys_ddbg._regs[2 + i]);
    }
    imc_master.regw(0x9c01, sys_ddbg._regs[1]);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, _9c00);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        int result = imc_master.regr(0x9c00);
        if (result == IMC_RETURN_TIMEOUT || (result >> 8 & 0xff) != DDB_STATUS_CMD_COMPLETED_SUCCEED) {
            imc_master.mutex_release();
            return false;
        }
        int len = imc_master.regr(0x9c01);
        for (int i = 0; i < len; i++) {
            sys_ddbg._regs[2 + i] = imc_master.regr(0x9c02 + i);
        }
        sys_ddbg._regs[1] = len;    
        imc_master.mutex_release();
        return true;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_Master::regw_dld(uint16_t reg_addr, const uint8_t *datap, size_t len) {
#if !HAS_IMC
    return;
#endif
    uint8_t addr_size = 1;
    uint8_t len_buf = len + addr_size;
    uint8_t buf[20]; //max support 20bytes data
    // uint8_t *buf = (uint8_t *)malloc(len_buf * sizeof(uint8_t));
    uint16_t timout_count_tx = 0;
loop:
    buf[0] = reg_addr & 0xff;
    buf[1] = reg_addr >> 8;
    memcpy(buf + addr_size, datap, len);

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(0x04, buf, len_buf)) {
#ifdef DEBUG
        utils::debug::printf("regw tx=-9,loop \n");
#endif
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            // free(buf);
            return;
        }
        goto loop;
    }
    // free(buf);
}

void IMC_Master::regr_dld(uint16_t reg_addr, uint8_t *datap, size_t len) {
    uint16_t timout_count_tx = 0;
    uint16_t timout_count_rx = 0;
    uint8_t buf[2];
    uint8_t addr_size = 1;
loop:
    buf[0] = reg_addr & 0xff;
    buf[1] = reg_addr >> 8;

    if (mcu::i2c::I2C_RETURN_OK != _i2cm.tx(0x04, buf, addr_size)) {
        timout_count_tx++;
        if (timout_count_tx > IMC_TRY_COUNT) {
            return;
        }
        goto loop;
    }


    if (mcu::i2c::I2C_RETURN_OK != _i2cm.rx(0x04, datap, len)) {
        timout_count_rx++;
        if (timout_count_rx > IMC_TRY_COUNT) {
            return;
        }
        goto loop;
    }
   

    return;
}

void IMC_Master::regw_float(uint16_t start_addr, float data, uint8_t endian) {
    uint16_t ratioInt[2];
    memcpy(ratioInt, &data, sizeof(float));
    if (endian == pdBIG_ENDIAN)  // https://www.h-schmidt.net/FloatConverter/IEEE754.html
    {  
        regw(start_addr, ratioInt[1]);
        regw(start_addr + 1, ratioInt[0]);
    } else {
        regw(start_addr, ratioInt[0]);
        regw(start_addr + 1, ratioInt[1]);
    }
}
float IMC_Master::regr_float(uint16_t start_addr, uint8_t endian) {
    uint16_t temp[2];
    float val;  
    if (endian == pdBIG_ENDIAN)  
    {  
        temp[0] = regr(start_addr);
        temp[1] = regr(start_addr + 1);
    } else {
        temp[1] = regr(start_addr);
        temp[0] = regr(start_addr + 1);
    }  
    memcpy(&val, temp, sizeof(float));  
    return val;
}

void IMC_Master::crc_insert() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = _regs_shadow[1];
    if (len > DDB_CRC_MAX_LEN) return;
    if(len == 0) {
        crc_accum = DDB_LEN0_CRC_VAL;  
    } else {
        crc_accum = Crc32_16bit(crc_accum, &(_regs_shadow[2]), len); //calc origin little-endian crc
    }
    imc_master.regw(0x9c02 + len , crc_accum & 0xffff);
    imc_master.regw(0x9c02 + len + 1 , crc_accum  >> 16);    
}

bool IMC_Master::crc_check() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = regr(0x9c01);
    if (len > DDB_CRC_MAX_LEN) return false;
    for (int i = 0; i< len + 2 ;i++) {
        regr(0x9c02 + i);
    }
    if (len == 0){
        crc_accum = DDB_LEN0_CRC_VAL;
    } else {
        crc_accum = Crc32_16bit(crc_accum, &(_regs_shadow[2]), len);
    } 
    if(_regs_shadow[2 + len] == (crc_accum & 0xffff) && _regs_shadow[2 + len + 1] == (crc_accum  >> 16) ) {
        return true;
    } else {
        return false;
    }     
}

bool IMC_DIO::state(void) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f02);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        bool ret;
        ret = imc_master.regr(0x9c03);
        imc_master.mutex_release();
        return ret;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_DIO::state(bool s) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c03, (uint16_t)s);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f03);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }

}

void IMC_AIN::val(float &aval, uint16_t &dval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f04);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        dval = imc_master.regr(0x9c03);
        float v;
        uint16_t b[2];
        b[0] = imc_master.regr(0x9c04);
        b[1] = imc_master.regr(0x9c05);
        memcpy(&v, (void *)b, sizeof(v));
        aval = v;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
    imc_master.mutex_release();
}


void IMC_AOUT::vals(uint16_t &dval, float &aval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f05);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        dval = imc_master.regr(0x9c03);
        float v;
        uint16_t b[2];
        b[0] = imc_master.regr(0x9c04);
        b[1] = imc_master.regr(0x9c05);
        memcpy(&v, b, sizeof(v));
        aval = v;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
    imc_master.mutex_release();
}

void IMC_AOUT::aval(float aval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    float v;
    uint16_t b[2];
    v = aval;
    memcpy(b, &v, sizeof(v));
    imc_master.regw(0x9c03, b[0]);
    imc_master.regw(0x9c04, b[1]);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f05);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_AOUT::dval(uint16_t dval) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, _id);
    imc_master.regw(0x9c03, dval);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f05);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
#if 0
void IMC_ABC::setting(int freq, int amp, int theta, int iter) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c03, freq);
    imc_master.regw(0x9c04, amp);
    imc_master.regw(0x9c05, theta);
    imc_master.regw(0x9c06, iter);
    imc_master.regw(0x9c01, 5);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}


void IMC_ABC::setting(int &freq, int &amp, int &theta, int &iter) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
    // assert(imc_master.regr(0x9c01) == 4);
        freq = imc_master.regr(0x9c02);
        amp = imc_master.regr(0x9c03);
        theta = imc_master.regr(0x9c04);
        iter = imc_master.regr(0x9c05);
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
#endif

void IMC_ABC::pid(int ph, float p, float i, float d, float i_min, float i_max) {
    imc_master.mutex_acquire();
    float v;
    uint16_t b[2];
loop:
    imc_master.wait_for_idle();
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
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC::pid(int ph, float &p, float &i, float &d, float &i_min, float &i_max) {
    imc_master.mutex_acquire();
    float v;
    uint16_t b[2];
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 10);
    if (imc_master.crc_check()) {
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
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC::service(uint16_t sta) {
    imc_master.mutex_acquire();
    #if REDEFINE_9008
    sys_msa.flag_AbcLock = false;
    sys_msa.check_abc_isReady_en = sta==0x3f;
    #else
    // clear abc successful flag
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 0);
    #endif
    app::msa::MSA::internal_write_bit(0xD802, 2, sta==0x3f ? 1 : 0);
    #if HAS_LOGGER
    logger.log_CTRL(utils::log::CTRL_ID::ABC, utils::log::CTRL_INFO::SERVICE, sta==0x3f ? 1 : 0);
    #endif
    service_start_ticks = sta ? sys_hrc.current() : 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c03, sta);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::service(void) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
//set 1 means 1, set 0 means -1
void IMC_ABC::polarity(uint16_t ph, uint16_t pol) { 
    imc_master.mutex_acquire();
    #if REDEFINE_9008
    sys_msa.flag_AbcLock = false;
    #else
    // clear abc successful flag
    app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 0);
    #endif
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x04);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, pol);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::polarity(uint16_t ph) { //return 1 means 1, return 0 means -1
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x04);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

#if 0
void IMC_ABC::method(uint16_t ph, int m) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0c);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, m);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::method(uint16_t ph) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0c);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
#endif

float IMC_ABC::curr_demod(uint16_t ph) { 
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0xb);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        float curr_demod;
        uint16_t b[2];
        b[0] = imc_master.regr(0x9c02);
        b[1] = imc_master.regr(0x9c03);
        memcpy(&curr_demod, b, 4);
        imc_master.mutex_release();
        return curr_demod;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

void IMC_ABC::theta(uint16_t ph, int t) {
    imc_master.mutex_acquire();
loop:    
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0e);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, t);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::theta(uint16_t ph) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0e);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        // assert(imc_master.regr(0x9c01) == 1);
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC::stage(uint16_t ph, uint16_t t) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x10);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c04, t);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::stage(uint16_t ph) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x10);
    imc_master.regw(0x9c03, ph);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
    // assert(imc_master.regr(0x9c01) == 1);
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_ABC::stage_get_all(void) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x11);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        // assert(imc_master.regr(0x9c01) == 1);
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC::vga_base(uint16_t dval) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x12);
    imc_master.regw(0x9c03, dval);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    }  
}

uint16_t IMC_ABC::vga_base(void) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x12);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

void IMC_ABC::ServoMethod(uint8_t method) { 
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x13);
    imc_master.regw(0x9c03, method);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

uint16_t IMC_ABC::ServoMethod() { 
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x13);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}
void IMC_ABC::enDacSet(bool en) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x14);
    imc_master.regw(0x9c03, en? 1: 0);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

bool IMC_ABC::enDacSet() {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x14);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val==1;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

void IMC_ABC::pid_initialize() {
    imc_master.mutex_acquire();
    uint16_t b[19];
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x15);
    #if 0
    //load from config tab
    for(int j=0; j<2; j++) {
        memcpy(b, &sys_ddm.ddm_common_inram.abc_pid[j], sizeof(sys_ddm.ddm_common_inram.abc_pid[j]));
        for(int i = 0; i<13; i++) {
            imc_master.regw(0x9c03 + i+ j*13, b[i]);
        }
    }
    #endif
    // default value
    typedef struct __attribute__((__packed__)) { 
        float p;
        float i;
        float d;
        float i_range;
        float ditherAmp;
        int16_t polarity;
        int16_t theta;
        int16_t fineThresh;
    } DDM_ABC_PID;
    DDM_ABC_PID abc_pid[2]; //0:parent, 1:child

    abc_pid[0].p = 0.0f;//0, 1e-5, 0
    abc_pid[0].i = 1e-5; //1e-5
    abc_pid[0].d = 0.0f;
    abc_pid[0].i_range = 2500.0f;
    abc_pid[0].ditherAmp = 8;
    abc_pid[0].polarity = 1;
    if(mcu_flash.hardware_version_id() <= 2) {
        abc_pid[0].theta = 233;   
    } else {
        abc_pid[0].theta = 150;
    }
    abc_pid[0].fineThresh = 80;

    abc_pid[1].p = 1.5e-6;//1.5e-6, 2.5e-6, 0
    abc_pid[1].i = 2.5e-6;
    abc_pid[1].d = 0.0f;
    abc_pid[1].i_range = 15000.0f;
    abc_pid[1].ditherAmp = 5;
    abc_pid[1].polarity = 1;
    if(mcu_flash.hardware_version_id() <= 2) {
        abc_pid[1].theta = 70;   
    } else {
        abc_pid[1].theta = 350;   
    }
    abc_pid[1].fineThresh = 500;
    for(int j=0; j<2; j++) {
        memcpy(b, &abc_pid[j], sizeof(abc_pid[j]));
        for(int i = 0; i<13; i++) { //13 = sizeof(DDM_ABC_PID)/2
            imc_master.regw(0x9c03 + i+ j*13, b[i]);
        }
    }
    //demodCalcFactor
    if(isnan(sys_ddm.ddm_other_inram.demodCalcFactor_child)) {
        if(mcu_flash.hardware_version_id() <= 2) {
            sys_ddm.ddm_other_inram.demodCalcFactor_child = DEMODCALCFACTOR_DEFAULT1;
        } else {
            sys_ddm.ddm_other_inram.demodCalcFactor_child = DEMODCALCFACTOR_DEFAULT2;
        }        
    }
    if(isnan(sys_ddm.ddm_other_inram.demodCalcFactor_parent)) {
        if(mcu_flash.hardware_version_id() <= 2) {
            sys_ddm.ddm_other_inram.demodCalcFactor_parent = DEMODCALCFACTOR_DEFAULT1;
        } else {
            sys_ddm.ddm_other_inram.demodCalcFactor_parent = DEMODCALCFACTOR_DEFAULT2;
        }        
    }
    imc_master.regw_float(0x9c03 + 13*2, sys_ddm.ddm_other_inram.demodCalcFactor_child, pdLITTLE_ENDIAN);
    imc_master.regw_float(0x9c03 + 13*2 +2, sys_ddm.ddm_other_inram.demodCalcFactor_parent, pdLITTLE_ENDIAN);

    imc_master.regw(0x9c01, 1 + 13*2 + 2*2 ); //0x9c02 + pid + demodCalcFactor*2
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }  
}

void IMC_ABC::vga_debug_gain(uint16_t val){ //vga_debug_gain
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x22);
    imc_master.regw(0x9c03, val);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

uint16_t IMC_ABC::vga_debug_gain(void){     //vga_debug_gain
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x22);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t vga_debug_gain = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return vga_debug_gain;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}
void IMC_ABC::vga_gain_base(uint16_t val) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x24);
    imc_master.regw(0x9c03, val);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

uint16_t IMC_ABC::vga_gain_base(void) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x24);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t vga_gain_base = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return vga_gain_base;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

void IMC_ABC::vga_gain_base_parent(uint16_t val) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x25);
    imc_master.regw(0x9c03, val);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}

uint16_t IMC_ABC::vga_gain_base_parent(void) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x25);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        uint16_t vga_gain_base_parent = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return vga_gain_base_parent;
    } else {
        sys_hrc.delay(1);
        goto loop;
    } 
}
void IMC_ABC::demodCalcFactor_child(float val) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x26);
    imc_master.regw_float(0x9c03, val, pdLITTLE_ENDIAN);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
float IMC_ABC::demodCalcFactor_child(void) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x26);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        float val = imc_master.regr_float(0x9c03, pdLITTLE_ENDIAN);
        imc_master.mutex_release(); 
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }     
}    

void IMC_ABC::demodCalcFactor_parent(float val) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x27);
    imc_master.regw_float(0x9c03, val, pdLITTLE_ENDIAN);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();  
    } else {
        sys_hrc.delay(1);
        goto loop;
    }    
}
float IMC_ABC::demodCalcFactor_parent(void) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x27);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f08);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    // assert(imc_master.regr(0x9c01) == 1);
    if (imc_master.crc_check()) {
        float val = imc_master.regr_float(0x9c03, pdLITTLE_ENDIAN);
        imc_master.mutex_release(); 
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }     
} 

void IMC_ABC::average_all_demod(float* demod, uint16_t cycle_count) {
    if(cycle_count == 0) {
        return;
    }
    float demod_tmp[6] = {0.0};
    float demod_temp;
    for(uint8_t i=0; i< cycle_count; i++) {
        for(uint8_t ph=0; ph< 6; ph++) {
            // demod_tmp[ph] += curr_demod(ph);
            
            demod_temp = curr_demod(ph);
            demod_temp = demod_temp >0? demod_temp:0;
            demod_tmp[ph] += demod_temp;
        }
    }
    for(uint8_t ph=0; ph< 6; ph++) {
        demod_tmp[ph] /=cycle_count;
        demod[ph] = demod_tmp[ph];
    }
}

bool IMC_ABC::wait_ready(uint16_t timeout_s) {
    service(0x3f);
    enDacSet(true);
    uint64_t startTime = sys_hrc.current();    
    while (0x3f != stage_get_all()){
        if( sys_hrc.gettime_diff(startTime) > (sys_hrc.SEC_TICKS*timeout_s)){
            return false;
        }
    }
    return true;
}

bool IMC_ABC::force_relock(uint16_t vga_base_set) {
    service(0x3f);
    enDacSet(false);
    // vga_base(vga_base_set);
    uint16_t current_vga_debug_gain = vga_debug_gain();
    vga_gain_base(current_vga_debug_gain * vga_base_set);
    vga_gain_base_parent(current_vga_debug_gain * vga_base_set *VGA_RATIO);
    float default_bias_dac[6];
    uint16_t bias_reg_list[] = {0xd452, 0xd44e, 0xd450, 0xd458, 0xd454, 0xd456};
    for(uint8_t ph=0; ph< 6; ph++) {
        default_bias_dac[ph] = sys_msa.internal_read(bias_reg_list[ph]);
        bias_dac[ph].aval(default_bias_dac[ph]);
    }
    enDacSet(true);
    if (wait_ready(20)) {
        return true;
    } else {
        return false;
    }
}

void IMC_ABC::test_demod_under_offset_and_vga_gain_base(uint16_t* child_demod, uint16_t *parent_demod, uint16_t vga_gain_base_set, uint8_t vga_type, float bias_offset, uint16_t cycle, float demodFactor, bool en_demodfactor) {
    if (!wait_ready()) {
        return;
    }
    enDacSet(false);
    uint16_t vga_gain_base_origin = 0==vga_type? vga_gain_base(): vga_gain_base_parent();
    float demodcalcfactor_origin = 0==vga_type? demodCalcFactor_child(): demodCalcFactor_parent();
    float bias_list_origin[6];
    for(uint8_t ph=0; ph< 6; ph++) {
        bias_list_origin[ph] = bias_dac[ph].aval();
        bias_dac[ph].aval(bias_list_origin[ph] + bias_offset);
    }
    // utils::rtos::delay(800);
    if(0 == vga_type) { //child
        vga_gain_base(vga_gain_base_set);
        if(en_demodfactor) {
           demodCalcFactor_child(demodFactor); 
        }
    } else { //parent
        vga_gain_base_parent(vga_gain_base_set);
        if(en_demodfactor) {
           demodCalcFactor_parent(demodFactor); 
        }
    }
    
    utils::rtos::delay(1000);
    float all_demod[6];
    average_all_demod(all_demod, cycle);
    *child_demod = (uint16_t)((all_demod[1] + all_demod[2] + all_demod[4] + all_demod[5])/4);
    *parent_demod = (uint16_t)((all_demod[0] + all_demod[3])/2);

    if(0 == vga_type) { //child
        vga_gain_base(vga_gain_base_origin);
        if(en_demodfactor) {
           demodCalcFactor_child(demodcalcfactor_origin); 
        }
    } else { //parent
        vga_gain_base_parent(vga_gain_base_origin);
        if(en_demodfactor) {
           demodCalcFactor_parent(demodcalcfactor_origin); 
        }
    }
    for(uint8_t ph=0; ph< 6; ph++) {
        bias_dac[ph].aval(bias_list_origin[ph]);
    }
    enDacSet(true);
    wait_ready();
    if(vga_calib_print) {
        debug_printf("vga_gain_base=%d, demodcalcfactor = %.2f, child_demod=%d, parent_demod=%d\n", vga_gain_base_set, en_demodfactor? demodFactor:demodcalcfactor_origin, *child_demod, *parent_demod);
    }
}

bool IMC_ABC::search_best_vga_gain_base(uint8_t *DemodCalcFactorAdj, float *DemodCalcFactor_ratio, uint16_t* vga_range_low, uint16_t* vga_range_high, uint16_t* min_offset, uint16_t* vga_cali, uint16_t demod_tar, uint16_t tar_offset, uint8_t vga_type, uint16_t vga_start, uint16_t vga_end, uint16_t vga_step, float bias_offset, uint16_t cycle, bool select_min) {
    bool cali_converged = false;
    uint16_t vga_range_len = (uint16_t)((vga_end - vga_start) / vga_step) + 1;
    uint16_t idx=0;
    *DemodCalcFactorAdj = 0;
    *DemodCalcFactor_ratio = 1.0f;
    for(uint16_t vga_idx=0; vga_idx < vga_range_len; vga_idx++) {

        if (0 == vga_start && 0 == vga_idx){ //vga != 0
            continue;
        }
        uint16_t vga_gain_base_set = vga_start + vga_idx*vga_step;
        uint16_t child_demod, parent_demod, real_demod;
        test_demod_under_offset_and_vga_gain_base(&child_demod, &parent_demod, vga_gain_base_set, vga_type, bias_offset, cycle);
        real_demod = 0==vga_type? child_demod: parent_demod;
        uint16_t offset = abs(real_demod - demod_tar);
        //search the min offset
        if( 0 == idx) {
            *min_offset = offset;
            *vga_cali = vga_gain_base_set;
        } else {
            if (offset < *min_offset) {
                *min_offset = offset;
                *vga_cali = vga_gain_base_set;
            }
        }

        if (offset <= tar_offset) { //demod in the range, cali converged
            *vga_cali = vga_gain_base_set;
            cali_converged =true;
            break;
        }
        if(select_min) { //force to select the vga with min demod offset
            if (real_demod > (demod_tar + tar_offset)) { // break if already exceed demod range
                if ((vga_gain_base_set == vga_step) && (real_demod - demod_tar) > 3* tar_offset) { // min vga still far away from range
                        *DemodCalcFactorAdj = 1;
                        *DemodCalcFactor_ratio = demod_tar / real_demod;
                }
                break;
            }
        } else { // search the vga range if not select the vga with min demod offset
            if (real_demod > (demod_tar + tar_offset)) { // break if already exceed demod range
                if(0 == idx) {  //init vga range if first vga already exceed demod range
                    *vga_range_low = 0 * vga_step;
                    *vga_range_high = vga_gain_base_set;
                }
                break;
            }
            if (real_demod <= (demod_tar - tar_offset)) { //refresh vga range only if demod below demod range
                *vga_range_low = vga_gain_base_set;
                *vga_range_high = vga_gain_base_set + vga_step;

                if ((vga_range_len-1) == vga_idx) { // select last val if still below demod range
                    if (abs(real_demod - demod_tar) > 3 * tar_offset){ // max vga still far away from range
                        *DemodCalcFactorAdj = 1;
                        *DemodCalcFactor_ratio = demod_tar / real_demod;
                    }
                    *vga_cali = vga_gain_base_set;
                    cali_converged = true;
                    break;
                }
            }
        }
        idx ++;
    } 
    if (select_min || cali_converged) {
        cali_converged = true;
    }
    if(vga_calib_print) {
        debug_printf("cali_converged=%d, vga_range_low=%d, vga_range_high=%d, min_offset= %d, vga_cali=%d\n", cali_converged,* vga_range_low, *vga_range_high, *min_offset, *vga_cali);
    }
    return cali_converged;
}

void IMC_ABC::calib_vga(uint16_t demod_tar, uint16_t tar_offset, uint8_t vga_type, float bias_offset, uint16_t cycle, bool save_cfg, bool en_check) {
    if (!wait_ready()) {
        if (!force_relock(1)) {  //try relock at vga_base==1
            sys_msa.internal_write(0xD81e, 0xeeee); //child error code
            sys_msa.internal_write(0xD821, 0xeeee); //parent error code
            s25fl064.record_vga_calib_log(0, vga_type, sys_ddm.ddm_common_inram.dsp_mode);
            return;
        }
    }

    uint16_t vga_gain_base_result = 0;
    uint16_t vga_cfg_result = 0;
    uint16_t vga_range_low, vga_range_high, min_offset;
    uint16_t vga_start_coarse,vga_end_coarse,vga_step_coarse,vga_step_fine;
    uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
    uint8_t DemodCalcFactorAdj = 0;
    float DemodCalcFactor_ratio = 1.0f;
    float demodFactor_result;
    if (0 == vga_type) { //child

        vga_start_coarse = 1 * vga_debug_gain;
        vga_end_coarse = (uint16_t)(0xff/vga_debug_gain) * vga_debug_gain; 
        vga_step_coarse = vga_debug_gain;
        vga_step_fine = 1;
    } else{ // parent

        vga_start_coarse = 1 * vga_debug_gain * VGA_RATIO;
        vga_end_coarse = (uint16_t)(0xff/(vga_debug_gain*VGA_RATIO)) * vga_debug_gain * VGA_RATIO; 
        vga_step_coarse = vga_debug_gain * VGA_RATIO;
        vga_step_fine = VGA_RATIO;
    }
    // Coarse calibraion in step=vga_debug_gain
    if (! search_best_vga_gain_base(&DemodCalcFactorAdj, &DemodCalcFactor_ratio, &vga_range_low, &vga_range_high, &min_offset, &vga_gain_base_result, 
                                    demod_tar, tar_offset, vga_type,
                                    vga_start_coarse, vga_end_coarse, vga_step_coarse, 
                                    bias_offset, cycle, false)) {
        //Fine calibraion in step=1
        search_best_vga_gain_base(&DemodCalcFactorAdj, &DemodCalcFactor_ratio, &vga_range_low, &vga_range_high, &min_offset, &vga_gain_base_result, 
                                    demod_tar, tar_offset, vga_type,
                                    vga_range_low, vga_range_high, vga_step_fine, 
                                    bias_offset, cycle, true);

    }
    demodFactor_result = 0 ==vga_type? DemodCalcFactor_ratio * demodCalcFactor_child() : DemodCalcFactor_ratio * demodCalcFactor_parent();
    //check
    if (en_check) {
        uint16_t child_demod, parent_demod, real_demod;
        test_demod_under_offset_and_vga_gain_base(&child_demod, &parent_demod, vga_gain_base_result, vga_type, bias_offset, cycle,demodFactor_result,DemodCalcFactorAdj);
        if(vga_calib_print) {
            debug_printf("check result: parent_demod= %d, child_demod=%d\n", parent_demod, child_demod);
        }


        uint16_t check_demod = 0 == vga_type? child_demod : parent_demod;
        uint16_t check_offset = 0 == vga_type? 2*tar_offset : 4*tar_offset; // parent has bigger demod ripple
        if (abs(check_demod - demod_tar) <= check_offset) {
            if(vga_calib_print) {
                debug_printf("check passed \n");
            }
        } else {
            if(vga_calib_print) {
                debug_printf("check failed, demod out of range, please retry\n");
            }
            sys_msa.internal_write(0xD81e, 0xefef); //child error code
            sys_msa.internal_write(0xD821, 0xefef); //parent error code
            s25fl064.record_vga_calib_log(0, vga_type, sys_ddm.ddm_common_inram.dsp_mode);
            return;
        }
    }
    if (0 == vga_type){ // child
        vga_cfg_result = (uint16_t)((float)(vga_gain_base_result)/vga_debug_gain*100000.0f/(float)0xff) + 1;
        vga_gain_base(vga_gain_base_result);
        sys_msa.internal_write(0xD44B, vga_cfg_result);
        if(DemodCalcFactorAdj) {
            demodCalcFactor_child(demodFactor_result);
            sys_msa.internal_write_float(0xd52e, demodFactor_result, pdLITTLE_ENDIAN);
        }
        sys_msa.internal_write(0xD81e, min_offset); 
    } else { //parent
        vga_cfg_result = (uint16_t)((float)(vga_gain_base_result)/(vga_debug_gain*VGA_RATIO)*100000.0f/(float)0xff) + 1;
        vga_gain_base_parent(vga_gain_base_result);
        sys_msa.internal_write(0xD52D, vga_cfg_result);
        if(DemodCalcFactorAdj) {
            demodCalcFactor_parent(demodFactor_result);
            sys_msa.internal_write_float(0xd530, demodFactor_result, pdLITTLE_ENDIAN);
        }
        sys_msa.internal_write(0xD821, min_offset);
    }
    
    if(vga_calib_print) {
        debug_printf("vga_gain_base_result=%d, vga_cfg_result=%d, demodFactor_result = %.2f, min_offset=%d\n", vga_gain_base_result, vga_cfg_result, demodFactor_result, min_offset);
    }

    if(save_cfg) {
        sys_ddm.store_cfg_other_to_exflash();
        s25fl064.record_vga_calib_log(1, vga_type, sys_ddm.ddm_common_inram.dsp_mode);
        utils::rtos::delay(10);
    }
}

void IMC_ABC::init_vga() {
    uint16_t vga_debug_gain_val = vga_debug_gain();
    uint16_t vga_gain_base_val = (uint16_t)(vga_debug_gain_val * sys_ddm.ddm_other_inram.vga * 0xff / 100000.0f); //notice precision loss compensation of float
    if(0xff <= vga_gain_base_val) {
        vga_gain_base_val = 0xff;
    } else if (0 == vga_gain_base_val) {
        vga_gain_base_val = 1; //min
    } 
    vga_gain_base(vga_gain_base_val);   
    
    if(0xffff == sys_ddm.ddm_other_inram.vga_parent) {
        sys_ddm.ddm_other_inram.vga_parent = sys_ddm.ddm_other_inram.vga * VGA_RATIO;
    } 
    uint16_t vga_gain_base_parent_val = (uint16_t)(vga_debug_gain_val * VGA_RATIO * sys_ddm.ddm_other_inram.vga_parent * 0xff / 100000.0f);
    if(0xff <= vga_gain_base_parent_val) {
        vga_gain_base_parent_val = 0xff;
    } else if (0 == vga_gain_base_parent_val) {
        vga_gain_base_parent_val = 1; //min
    } 
    vga_gain_base_parent(vga_gain_base_parent_val); 
}

void IMC_CDM_DRV::initialize_cfg() {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x9);
    for(uint8_t i =0; i<4; i++) {
        imc_master.regw(0x9c03 + i, sys_ddm.ddm_other_inram.Gain[i]);
    }
    for(uint8_t i =0; i<4; i++) {
        imc_master.regw(0x9c07 + i, sys_ddm.ddm_other_inram.PeakingDetector[i]);
    }
    imc_master.regw(0x9c0b, sys_ddm.ddm_other_inram.PeakControl);
    imc_master.regw(0x9c01, 10); //last reg: 0x9c0b
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0a);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }  
}

void IMC_CDM_DRV::regw_noread(uint32_t regv) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c03, regv >> 16);
    imc_master.regw(0x9c04, regv & 0xffff);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0a);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint16_t IMC_CDM_DRV::regr(uint16_t addr) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x05);
    imc_master.regw(0x9c03, addr);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0a);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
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

uint16_t IMC_CDM_DRV::temperature() {
#if !HAS_CDM
    return 0;
#endif
    if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
        return regr(0x0423);        // 0x0211<<1|1
    } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
        uint16_t regv = regr(0x0419);
        regv = regr(0x0419);
        return regv >> 8;
    } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {
        uint16_t regaddrs[4] = {0x041d, 0x051d, 0x61d, 0x71d};
        regw(0x04100080 | 4);   //ADCEN ADSEL = 0b100(Temp-sensor)
        uint16_t regv = regr(0x041F);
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
    app::msa::MSA::internal_write_bit(0xD802, 3, tf? 1 : 0);
}

void IMC_UPGRADE::upgrade_start() {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_UPGRADE::block_done(uint16_t length, uint16_t *data) {
    imc_master.mutex_acquire();
    uint16_t timout_count = 0;
loop:
    imc_master.wait_for_idle();
    for (int i = 0; i < length; i++) {
        imc_master.regw(0x9c03 + i, *(data + i));
    }

    auto crc = Crc32(DEFAULT_CRC32_INIT_VALUE, (uint8_t *)data, length * 2);
    imc_master.regw(0x9c03 + length, crc & 0xffff);
    imc_master.regw(0x9c03 + length + 1, crc >> 16);

    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c01, 1 + length + 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        auto val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return (bool)val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_UPGRADE::download_complete() {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x03);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        uint16_t val = imc_master.regr(0x9c02);
        imc_master.mutex_release();
        return 1 == val;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
bool IMC_UPGRADE::run_image(uint8_t id) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, id);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    // it is not necessary to wait idle for the mcu will be reset ...
    sys_hrc.delay(100);
    imc_master.mutex_release();
    /*
    //TODO: _regs[] state_hitless? 
    sys_hrc.delay(100);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
        return true;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
    */
    return true;
}
bool IMC_UPGRADE::run_image_A() {
    return run_image(0x04);
}

bool IMC_UPGRADE::run_image_B() {
    return run_image(0x05);
}

bool IMC_UPGRADE::run_image_A_force_no_hitless() {
    return run_image(11);
}

bool IMC_UPGRADE::run_image_B_force_no_hitless() {
    return run_image(12);
}

void IMC_UPGRADE::copy_image() {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0a);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}


bool IMC_UPGRADE::commit_image(uint16_t image) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, image);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        int result = imc_master.regr(0x9c00);
        imc_master.mutex_release();

        if (result == IMC_RETURN_TIMEOUT) {
            return false;
        }
        return (result >> 8 & 0xff) == DDB_STATUS_CMD_COMPLETED_SUCCEED;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_UPGRADE::commit_image_A() {
    return commit_image(0x6);
}

bool IMC_UPGRADE::commit_image_B() {
    return commit_image(0x7);
}

uint64_t IMC_UPGRADE::version() {
    imc_master.mutex_acquire();
loop:    
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x08);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0c);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        uint64_t ver = 0;
        ver += (uint64_t)imc_master.regr(0x9c02);
        ver += (uint64_t)imc_master.regr(0x9c03) << 16;
        ver += (uint64_t)imc_master.regr(0x9c04) << 32; // inactive image
        ver += (uint64_t)imc_master.regr(0x9c05) << 48;
        imc_master.mutex_release();
        return ver;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC_MCU::ABC_Process_Lowpwr() {
    imc_master.mutex_acquire();
loop:    
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x01);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0d);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_ABC_MCU::dis_polling(bool dis) { 
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c03, dis? 1: 0);
    imc_master.regw(0x9c02, 0x02);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0d);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

uint32_t IMC_ABC_MCU::read_msa(uint16_t addr) {
    imc_master.mutex_acquire();
    uint16_t val = imc_master.regr(addr);
    imc_master.mutex_release();
    return val;
}

void IMC_ABC_MCU::write_msa(uint16_t addr, uint16_t val) {
    imc_master.mutex_acquire();
    imc_master.regw(addr, val); // note: addr should not equal DDB_BASEADDR 0x9C00
    imc_master.mutex_release();
}

void IMC_ABC_MCU::write_bits_msa(uint16_t addr, uint16_t bits, uint16_t val) { // bits 1 for write
    imc_master.mutex_acquire();
    val = (imc_master.regr(addr) & (~bits)) | val;
    imc_master.regw(addr, val);
    imc_master.mutex_release();
}

void IMC_ABC_MCU::write_bit_msa(uint16_t addr, uint8_t idx, uint8_t val) { // idx: 0-15, val:0-1
    write_bits_msa(addr, 1 << idx, val << idx);
}

void IMC_FLASH::running_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_FLASH::running_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();
    
    if (imc_master.crc_check()) {
        bool flag = false;
        flag = (1 == imc_master.regr(0x9c02));
        imc_master.mutex_release();
        return flag;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::running_flag_set() {
    imc_master.mutex_acquire();
loop:   
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x1);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::commit_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop:      
    imc_master.wait_for_idle();
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_FLASH::commit_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop:     
    imc_master.wait_for_idle();
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        bool flag = false;
        flag = (1 == imc_master.regr(0x9c02));
        imc_master.mutex_release();
        return flag;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::commit_flag_set() {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x2);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::valid_flag(uint8_t image_num, bool en) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c04, (uint16_t)en);
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x3);
    imc_master.regw(0x9c01, 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

bool IMC_FLASH::valid_flag(uint8_t image_num) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c03, image_num);
    imc_master.regw(0x9c02, 0x3);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        bool flag = false;
        flag = (1 == imc_master.regr(0x9c02));
        imc_master.mutex_release();
        return flag;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::erase_standby() {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x4);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::erase_standby_all() {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x16);
    imc_master.regw(0x9c03, 0x1); //bank =1
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::write_words_flow(unsigned long lAddr, uint16_t *data, uint16_t len) {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    for (int i = 0; i < len; i++) {
        imc_master.regw(0x9c05 + i, *(data + i));
    }
    imc_master.regw(0x9c04, (uint16_t)(lAddr >> 16));
    imc_master.regw(0x9c03, (uint16_t)(lAddr & 0xffff));
    imc_master.regw(0x9c02, 0x11);
    imc_master.regw(0x9c01, len + 3);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}

void IMC_FLASH::reset() {
    imc_master.mutex_acquire();
loop:
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x14);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f06);

    imc_master.mutex_release();
    /*  TODO HITLESS
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
    */
}
#if HAS_WDT_BREATH
void IMC_WDT::enable(bool en) {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c03, (uint16_t)en);
    imc_master.regw(0x9c02, 0x0100);
    imc_master.regw(0x9c01, 2);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0e);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        imc_master.mutex_release();
    } else {
        sys_hrc.delay(1);
        goto loop;
    }    
}

bool IMC_WDT::enable() {
    imc_master.mutex_acquire();
loop: 
    imc_master.wait_for_idle();
    imc_master.regw(0x9c02, 0x0100);
    imc_master.regw(0x9c01, 1);
    imc_master.crc_insert();
    imc_master.regw(0x9c00, 0x0f0e);
    sys_hrc.delay(2);
    imc_master.wait_for_idle();

    if (imc_master.crc_check()) {
        bool en = false;
        en = (1 == imc_master.regr(0x9c02));
        imc_master.mutex_release();
        return en;
    } else {
        sys_hrc.delay(1);
        goto loop;
    }
}
#endif
} // namespace imc
} // namespace utils
