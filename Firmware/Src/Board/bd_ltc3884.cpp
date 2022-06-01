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
#include "prj_common.h"
#include "bd_ltc3884.h"
#include "util_debug.h"
#include "util_log.h"
#include "util_fsm.h"
#include "app_msa.h"
#include <debugio.h>

namespace bd {
namespace dsp {

LTC3884::LTC3884(mcu::i2c::I2C_BasicMaster &i2cm, utils::rtos::mutex &mutex, uint16_t dev_addr) : _i2cm{i2cm}, _mutex{mutex}, _dev_addr{dev_addr} {}


void LTC3884::linear_5s_11s(uint16_t val, int &mantissa, int &exponent) {
    uint8_t exponent_temp = 0;
    uint16_t mantissa_temp = 0;
    exponent = 0;
    mantissa = 0;
    exponent_temp = val >> 11;

    if (exponent_temp & (1 << 4)) { // negative
        exponent_temp = 0x10 - (exponent_temp & 0x0F);
        exponent = ((int)exponent_temp) * -1;
    } else { // if exponent positive, no need to translate
        exponent = exponent_temp;
    }

    mantissa_temp = val & 0x7FF;

    if (mantissa_temp & (1 << 10)) { // negative
        mantissa_temp = 0x400 - (mantissa_temp & 0x3FF);
        mantissa = ((int)mantissa_temp) * -1;
    } else { // if mantissa positive, no need to translate
        mantissa = mantissa_temp;
    }
}

#if 0
constexpr int MFR_SHIFT = 0;

void LTC3884::mfr_id(void) {
    _mutex.acquire(osWaitForever);
    uint8_t buf[3 + MFR_SHIFT] = {0};
    _i2cm.rrx(_dev_addr, 0x99, buf, 3 + MFR_SHIFT, 1);
    sys_hrc.wait_us(I2C_WAITTIME);
    _mutex.release();
}

void LTC3884::mfr_spec_id() {
    _mutex.acquire(osWaitForever);
    uint8_t buf[2 + MFR_SHIFT] = {0};
    _i2cm.rrx(_dev_addr, 0xe7, buf, 2 + MFR_SHIFT, 1);
    sys_hrc.wait_us(I2C_WAITTIME);
    _mutex.release();
}

void LTC3884::mfr_model(void) {
    _mutex.acquire(osWaitForever);
    uint8_t buf[7 + MFR_SHIFT] = {0};
    _i2cm.rrx(_dev_addr, 0x9a, buf, 7 + MFR_SHIFT, 1);
    sys_hrc.wait_us(I2C_WAITTIME);
    _mutex.release();
}

uint8_t LTC3884::mfr_common(void) {
    _mutex.acquire(osWaitForever);
    uint8_t buf[1 + MFR_SHIFT] = {0};
    _i2cm.rrx(_dev_addr, 0xef, buf, 1 + MFR_SHIFT, 1);
    sys_hrc.wait_us(I2C_WAITTIME);
    _mutex.release();
    return buf[0 + MFR_SHIFT];
}
#endif

uint8_t LTC3884::read_byte_without_mutex(const uint8_t reg) {
    uint8_t buf[1 + RD_SHIFT];
    _i2cm.rrx(_dev_addr, reg, buf, 1 + RD_SHIFT);
    return buf[0 + RD_SHIFT];
}

uint8_t LTC3884::read_byte(const uint8_t reg) {
    _mutex.acquire(osWaitForever);
    uint8_t value = read_byte_without_mutex(reg);
    _mutex.release();
    return value;
}

void LTC3884::wait_idle() {
    uint8_t value;
    do {
        value = read_byte_without_mutex(MFR_COMMON);
        sys_hrc.delay(1);
    } while ((value & 0x68) != 0x68);
}

#if 0
uint8_t LTC3884::read_byte(const uint8_t reg) {
#if !HAS_LTC
    return 0;
#endif
    _mutex.acquire(osWaitForever);
    // sys_hrc.wait_us(I2C_WAITTIME);
    uint8_t buf[1 + RD_SHIFT];
    uint8_t retry_times = 0;
    // debug_printf("reg:%d",reg);
    // _i2cm.rrx(_dev_addr, reg, buf, 1 + RD_SHIFT);
    while(0!=_i2cm.rrx(_dev_addr, reg, buf, 1 + RD_SHIFT)){
        if(retry_times>=mcu::i2c::I2C_CHIP_TRY_COUNT){
            #if HAS_LOGGER
            logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_LTC_RW);
            #endif
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            _mutex.release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_LTC_RW);
            return -1;
        }
        if(retry_times >=1){     //0:reset mcu-i2c,then re-write; 1-2:reset i2c&component, then re-write;3:fault

            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_LTC_RETRY,1);//flag
        }
        retry_times ++;  
    }
    _mutex.release();
    return buf[0 + RD_SHIFT];
}
#endif

void LTC3884::write_byte(const uint8_t reg, const uint8_t val) {
#if !HAS_LTC
    return;
#endif
    _mutex.acquire(osWaitForever);
    wait_idle();
loop:
    uint8_t buf[2] = {0};
    uint8_t retry_times = 0;
    buf[0] = reg;
    buf[1] = val;
    // _i2cm.tx(_dev_addr, buf, 2);
    if(mcu::i2c::I2C_RETURN_OK != _i2cm.tx(_dev_addr, buf, 2)){
        if(retry_times > 2 * mcu::i2c::I2C_CHIP_TRY_COUNT){
            #if HAS_LOGGER
            logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_LTC_RW);
            #endif           
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            _mutex.release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_LTC_RW);
            return;
        } else if(retry_times > mcu::i2c::I2C_CHIP_TRY_COUNT){     //0:reset mcu-i2c,then re-write; 1-2:reset i2c&component, then re-write;3:fault
 
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_LTC_RETRY,1);//flag
        }
        retry_times ++;
        sys_hrc.delay(1);
        goto loop;  
    }
    _mutex.release();
}

#if 0
uint16_t LTC3884::read_word(const uint8_t reg) {
#if !HAS_LTC
    return 0;
#endif
    _mutex.acquire(osWaitForever);
    // sys_hrc.wait_us(I2C_WAITTIME);
    uint8_t buf[2 + RD_SHIFT] = {0};
    uint16_t val;
    uint8_t retry_times = 0;
    // _i2cm.rrx(_dev_addr, reg, buf, 2 + RD_SHIFT);
    while(0!=_i2cm.rrx(_dev_addr, reg, buf, 2 + RD_SHIFT)){
        if(retry_times>=3){
            #if HAS_LOGGER
            logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_LTC_RW);
            #endif          
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            _mutex.release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_LTC_RW);
            return -1;
        }
        if(retry_times >=1){     //0:reset mcu-i2c,then re-write; 1-2:reset i2c&component, then re-write;3:fault

            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_LTC_RETRY,1);//flag
        }
        retry_times ++; 
    }
    val = (buf[1 + RD_SHIFT] << 8) + buf[0 + RD_SHIFT];
    _mutex.release();
    return val;
}

void LTC3884::write_word(const uint8_t reg, const uint16_t val) {
#if !HAS_LTC
    return;
#endif
    _mutex.acquire(osWaitForever);
    // sys_hrc.wait_us(I2C_WAITTIME);
    uint8_t buf[3] = {0};
    uint8_t retry_times = 0;
    buf[0] = reg;
    buf[1] = val;
    buf[2] = val >> 8;
    // _i2cm.tx(_dev_addr, buf, 3);
    while(0!=_i2cm.tx(_dev_addr, buf, 3)){
        if(retry_times>=3){
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            _mutex.release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_LTC_RW);
            return;
        }
        if(retry_times >=1){     //0:reset mcu-i2c,then re-write; 1-2:reset i2c&component, then re-write;3:fault

            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_LTC_RETRY,1);//flag
        }
        retry_times ++; 
    }
    if (reg == VOUT_COMMAND) {
        vout_val = val;
    }
    _mutex.release();
}
#endif 

uint16_t LTC3884::read_word(const uint8_t reg) {
#if !HAS_LTC
    return 0;
#endif
    _mutex.acquire(osWaitForever);
    uint8_t buf[2 + RD_SHIFT] = {0};
    uint16_t val;
    _i2cm.rrx(_dev_addr, reg, buf, 2 + RD_SHIFT);
    val = (buf[1 + RD_SHIFT] << 8) + buf[0 + RD_SHIFT];
    _mutex.release();
    return val;
}

void LTC3884::write_word(const uint8_t reg, const uint16_t val) {
#if !HAS_LTC
    return;
#endif
    _mutex.acquire(osWaitForever);
    wait_idle();
loop:
    uint8_t buf[3] = {0};
    uint8_t retry_times = 0;
    buf[0] = reg;
    buf[1] = val;
    buf[2] = val >> 8;
    // _i2cm.tx(_dev_addr, buf, 3);
    if(mcu::i2c::I2C_RETURN_OK != _i2cm.tx(_dev_addr, buf, 3)) {
        if(retry_times > 2 * mcu::i2c::I2C_CHIP_TRY_COUNT){
            app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
            _mutex.release();
            task_fsm.goto_fault(app::msa::FAULT_OTHER_LTC_RW);
            return;
        } else if(retry_times > mcu::i2c::I2C_CHIP_TRY_COUNT){     
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_LTC_RETRY,1);//flag
        }
        retry_times ++;
        sys_hrc.delay(1);
        goto loop;  
    }
    if (reg == VOUT_COMMAND) {
        vout_val = val;
    }
    _mutex.release();
}

void LTC3884::Initialize() {
#if !HAS_LTC
    return;
#endif
#ifdef DEBUG
    utils::debug::printf("LTC3884::Initialize\n");
#endif
    uint16_t res = 0;

    // write_byte_withcheck(0x00,0xff);
    write_byte(0x00, 0xff);
    
#ifdef DEBUG
    res = read_byte(0x00);
    if (0xff != res) {
        utils::debug::printf("ltc3884 reg 0 failed\n");
    }
#endif

    // sys_hrc.wait_us(1000);
    utils::rtos::delay(1);

    write_byte(bd::dsp::LTC3884::IOUT_OC_FAULT_RESPONSE, 0x00);//0x47
#ifdef DEBUG      
    res = read_byte(bd::dsp::LTC3884::IOUT_OC_FAULT_RESPONSE);
    if (0x00 != res) {
        utils::debug::printf("ltc3884 reg 0x47 failed\n");
    }
#endif

    write_byte(bd::dsp::LTC3884::OT_FAULT_RESPONSE, 0x38); //0x50
#ifdef DEBUG      
    res = read_byte(bd::dsp::LTC3884::OT_FAULT_RESPONSE);
    if (0x38 != res) {
        utils::debug::printf("ltc3884 reg 0x50 failed\n");
    }
#endif

    write_byte(bd::dsp::LTC3884::UT_FAULT_RESPONSE, 0x38); //0x54
#ifdef DEBUG      
    res = read_byte(bd::dsp::LTC3884::UT_FAULT_RESPONSE);
    if (0x38 != res) {
        utils::debug::printf("ltc3884 reg 0x54 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VIN_UV_WARN_LIMIT, 0xca66); //0x58
#ifdef DEBUG      
    res = read_word(bd::dsp::LTC3884::VIN_UV_WARN_LIMIT);
    if (0xca66 != res) {
        utils::debug::printf("ltc3884 reg 0x58 failed\n");
    } else {
        utils::debug::printf("ltc3884 reg 0x58 suceess\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VIN_ON, 0xca5a); //0x35
#ifdef DEBUG      
    res = read_word(bd::dsp::LTC3884::VIN_ON);
    if (0xca5a != res) {
        utils::debug::printf("ltc3884 reg 0x35 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VIN_OFF, 0xca40); //0x36
#ifdef DEBUG      
    res = read_word(bd::dsp::LTC3884::VIN_OFF);
    if (0xca40 != res) {
        utils::debug::printf("ltc3884 reg 0x36 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VOUT_MAX, 0x1000); //0x24
#ifdef DEBUG      
    res = read_word(bd::dsp::LTC3884::VOUT_MAX);
    if (0x1000 != res) {
        utils::debug::printf("ltc3884 reg 0x24 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VOUT_COMMAND, 0xA66); // 0x21, 0xb32 = 0.7, 0xA66 = 0.65v, 2300 = 0.56v, old:0xb85
#ifdef DEBUG    
    res = read_word(bd::dsp::LTC3884::VOUT_COMMAND);
    if (0xA66 != res) {
        utils::debug::printf("ltc3884 reg 0x21 failed\n");
    }
#endif

    write_byte(bd::dsp::LTC3884::VOUT_UV_FAULT_RESPONSE, 0x00); //0x45
#ifdef DEBUG    
    res = read_byte(bd::dsp::LTC3884::VOUT_UV_FAULT_RESPONSE);
    if (0x00 != res) {
        utils::debug::printf("ltc3884 reg 0x45 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::VOUT_OV_FAULT_LIMIT, 0x119a); //0x40
#ifdef DEBUG    
    res = read_word(bd::dsp::LTC3884::VOUT_OV_FAULT_LIMIT);
    if (0x119a != res) {
        utils::debug::printf("ltc3884 reg 0x40 failed\n");
    }
#endif

    write_byte(bd::dsp::LTC3884::MFR_FAULT_RESPONSE, 0x00); //0xd5
#ifdef DEBUG    
    res = read_byte(bd::dsp::LTC3884::MFR_FAULT_RESPONSE);
    if (0x00 != res) {
        utils::debug::printf("ltc3884 reg 0xd5 failed\n");
    }
#endif

    write_word(bd::dsp::LTC3884::FREQUENCY_SWITCH, 0xfbe8); //  0x33, 0xfabc = 350k, 0xfbe8 = 500k, 0x28a = 650k
#ifdef DEBUG    
    res = read_word(bd::dsp::LTC3884::FREQUENCY_SWITCH);
    if (0xfbe8 != res) {
        utils::debug::printf("ltc3884 FREQUENCY_SWITCH failed\n");
    } else {
        utils::debug::printf("ltc3884 FREQUENCY_SWITCH suceess\n");
    }
#endif

    write_word(bd::dsp::LTC3884::IOUT_CAL_GAIN, 0xc9c0); // 0x38  3.5mou, old: 0xca80
#ifdef DEBUG    
    res = read_word(bd::dsp::LTC3884::IOUT_CAL_GAIN);
    if (0xc9c0 != res) {
        utils::debug::printf("ltc3884 reg IOUT_CAL_GAIN failed\n");
    }
#endif

    // write_byte(bd::dsp::LTC3884::MFR_CONFIG_ALL, 0x61);
    // res = read_byte(bd::dsp::LTC3884::MFR_CONFIG_ALL);
    // if (0x61 != res) {
    //     // utils::debug::printf("ltc3884 MFR_CONFIG_ALL failed\n");
    // } else {
    //     // utils::debug::printf("ltc3884 MFR_CONFIG_ALL suceess\n");
    // }

    write_word(UT_FAULT_LIMIT, 0xFDDA);
#ifdef DEBUG    
    res = read_word(bd::dsp::LTC3884::UT_FAULT_LIMIT);
    if (0xFDDA != res) {
        utils::debug::printf("ltc3884 reg UT_FAULT_LIMIT failed\n");
    }
#endif
    write_byte(MFR_PWM_MODE, 0xC3);
#ifdef DEBUG    
    res = read_byte(bd::dsp::LTC3884::MFR_PWM_MODE);
    if (0xC3 != res) {
        utils::debug::printf("ltc3884 reg MFR_PWM_MODE failed\n");
    }
#endif
    // write_byte(bd::dsp::LTC3884::MFR_PWM_COMP, 0x01);
    // res = read_byte(bd::dsp::LTC3884::MFR_PWM_COMP);
    // if (0x01 != res) {
    //     // utils::debug::printf("ltc3884 reg 0xd3 failed\n");
    // } else {
    //     // utils::debug::printf("ltc3884 reg 0xd3 suceess\n");
    // }

    // write_byte(bd::dsp::LTC3884::MFR_PWM_CONFIG, 0x10);
    // res = read_byte(bd::dsp::LTC3884::MFR_PWM_CONFIG);
    // if (0x10 != res) {
    //     // utils::debug::printf("ltc3884 reg MFR_PWM_CONFIG failed\n");
    // } else {
    //     // utils::debug::printf("ltc3884 reg MFR_PWM_CONFIG suceess\n");
    // }
}

float LTC3884::temperature() {
    uint16_t val = read_word(READ_TEMPERATURE_2);
    int mantissa, exponent;
    linear_5s_11s(val, mantissa, exponent);
    return (float)mantissa * pow((float)2, (float)exponent);
}

} // namespace dsp
} // namespace bd
