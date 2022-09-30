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

#include <cstring>

#include "prj_common.h"
#include <cassert>
#include <cmath>
#include <math.h>
#include <cstring>
#include <debugio.h>
#include "ADuCM410.h"
#include "FreeRTOS.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "IntLib.h"
#include "task.h"
#include "GptLib.h"

#include "app_vio.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "mcu_spi.h"
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"

#include "app_ddm.h"
#include "app_debug.h"
#include "app_msa.h"
#include "app_dip.h"
#include "app_pm.h"
#include "app_polling.h"
#include "ec_dsp.h"
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "oc_cdm.h"
#include "oc_itla.h"
#include "bd_ad5592.h"
#include "bd_ad5668.h"
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"

namespace ec {
namespace dsp {

bool dsp_is_ready() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        return dsp_canopus.isReady();
    } else /*DENEB DSP*/{ 
        return dsp_deneb.isReady();
    }    
}

void dsp_bring_up() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        dsp_canopus.dsp_bring_up();
    } else /*DENEB DSP*/{ 
        dsp_deneb.dsp_bring_up();
    }   
}

void dsp_power_up() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        dsp_canopus.dsp_power_up();
    } else /*DENEB DSP*/{ 
        dsp_deneb.dsp_power_up();
    }      
}

void dsp_power_down() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        dsp_canopus.dsp_power_down();
    } else /*DENEB DSP*/{ 
        dsp_deneb.dsp_power_down();
    }  
}

int dsp_state(void) {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        return dsp_canopus.state();
    } else /*DENEB DSP*/{ 
        return dsp_deneb.state();
    }  
}

void reset_state() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        dsp_canopus.reset_state();
    } else /*DENEB DSP*/{ 
        dsp_deneb.reset_state();
    }      
}

void avs() {
    if(sys_ddm.is_canopus()) /*CANOPUS DSP*/{  
        dsp_canopus.avs();
    } else /*DENEB DSP*/{ 
        dsp_deneb.avs();
    }      
}

DSP::DSP(mcu::spi::SPI_BasicMaster &spi, utils::rtos::mutex &mutex, mcu::gpio::ID cs_id) 
: _spi{spi}, _mutex{mutex}, _cs{cs_id}
{
    #if HAS_MODULE_HITLESS
        if (a_cfp2::hitless_flag) return;
    #endif
    _spi.baudrate(3);   //20MHz = 160MHz/2/(1+3), canopus /deneb dsp
}

void DSP::state(uint8_t state) {
    state_ = state;
    // app::debug::DDB::write(app::msa::DSP_STATE_ADDR, state);
    app::msa::MSA::internal_write(app::msa::DSP_STATE_ADDR, state);
    app::msa::MSA::internal_write_bit(0x9009, 0, state == 9 ? 1 : 0);
}

int DSP::tx(const uint8_t *data, size_t len) {
#if !HAS_DSP
    return 0;
#endif
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.tx(data, len);
    return 0;
}

int DSP::rx(uint8_t *data, size_t len) {
#if !HAS_DSP
    return 0;
#endif

    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.rx(data, len);
    return 0;
}

bool DSP::res_acquire(uint32_t timeout_ms) {

    osStatus_t mutexStatus;
    mutexStatus = _mutex.acquire(timeout_ms);
    return mutexStatus == osOK;
}

void DSP::res_release() {
    osStatus_t mutexStatus;
    mutexStatus = _mutex.release();
}

uint16_t DSP::poll_transaction(void) {
#if !HAS_DSP
    return true;
#endif
    uint8_t value = 0;
    uint8_t buf[4] = {0};
    uint8_t tempRbuf;

    value = (DSP_READ << 7) | (opcode::POLLING << 4);
    _cs.state(mcu::gpio::State::LOW);
    tx(&value, 1);
    rx(buf, 2);
    _cs.state(mcu::gpio::State::HIGH);
    return (uint16_t)(buf[0] << 8 | buf[1]);
}

bool DSP::wait_registerlevel() {
    do {
        if (poll_transaction() & (1 << 13 /* bridge_ready bit */)) {
            return true;
        }
        utils::rtos::delay(1);  
    } while (1);
    return false;
}

// registerlevel_write without polling
void DSP::bringup_registerlevel_write(uint32_t addr, uint32_t val) {
    res_acquire(WAIT);
    uint8_t buf[10] = {0};
    buf[0] = (DSP_WRITE << 7) | (opcode::REG_READ_ADDR_TRANS_OR_WRITE << 4); // head 16 bits, bit 15 dsp_write,
    // bit14-12 opcode, then 7bit write
    // number, here just write 1 addr, so
    // these bits all be 0
    buf[1] = 0; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then 7bit
    // write number, here just write 1 addr, so these bits all be 0
    buf[5] = addr; // assume dsp data struct big endian, MSB first
    buf[4] = addr >> 8;
    buf[3] = addr >> 16;
    buf[2] = addr >> 24;
    buf[9] = val; // assume big endian
    buf[8] = val >> 8;
    buf[7] = val >> 16;
    buf[6] = val >> 24;

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 10); // transmit
    _cs.state(mcu::gpio::State::HIGH);
    res_release();
}

void DSP::registerlevel_write(uint32_t addr, uint32_t val) {
    res_acquire(WAIT);
    uint8_t buf[10] = {0};

    wait_registerlevel();
    buf[0] = (DSP_WRITE << 7) | (opcode::REG_READ_ADDR_TRANS_OR_WRITE << 4); // head 16 bits, bit 15 dsp_write,
    // bit14-12 opcode, then 7bit write
    // number, here just write 1 addr, so
    // these bits all be 0
    buf[1] = 0; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then 7bit
    // write number, here just write 1 addr, so these bits all be 0
    buf[5] = addr; // assume dsp data struct big endian, MSB first
    buf[4] = addr >> 8;
    buf[3] = addr >> 16;
    buf[2] = addr >> 24;
    buf[9] = val; // assume big endian
    buf[8] = val >> 8;
    buf[7] = val >> 16;
    buf[6] = val >> 24;

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 10); // transmit
    _cs.state(mcu::gpio::State::HIGH);

    res_release();
}

void DSP::registerlevel_write_bits(uint32_t addr, uint32_t mask, uint32_t val) {
    uint32_t oldval = registerlevel_read(addr);
    oldval &=  ~mask;
    oldval |= val & mask;
    registerlevel_write(addr,oldval);
}

void DSP::registerlevel_BurstWrite(uint32_t addr, uint16_t byteNum, uint8_t *src) {
    res_acquire(WAIT);
    static uint8_t buf[518] = {0};
    uint16_t cmdHead;

    wait_registerlevel();
    cmdHead = (DSP_WRITE << 15) | (opcode::REG_READ_ADDR_TRANS_OR_WRITE << 12) | (((uint16_t)byteNum / 4 - 1) << 5);
    buf[0] = cmdHead >> 8; // head 16 bits, bit 15 dsp_write, bit14-12 opcode,
    // then 7bit write number, here just write 1 addr,
    // so these bits all be 0
    buf[1] = cmdHead; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then
    // 7bit write number, here just write 1 addr, so these
    // bits all be 0
    buf[5] = addr; // assume dsp data struct big endian, MSB first
    buf[4] = addr >> 8;
    buf[3] = addr >> 16;
    buf[2] = addr >> 24;

    memcpy(buf + 6, src, byteNum);

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, byteNum + 6);
    _cs.state(mcu::gpio::State::HIGH);

    res_release();
}

void DSP::registerlevel_SendReadAddress(uint32_t addr) {
    uint8_t buf[6] = {0};

    buf[0] = (DSP_READ << 7) | (opcode::REG_READ_ADDR_TRANS_OR_WRITE << 4); // head 16 bits, bit 15 dsp_write,
    // bit14-12 opcode, then 7bit write
    // number, here just write 1 addr, so
    // these bits all be 0
    buf[1] = 0; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then 7bit
    // write number, here just write 1 addr, so these bits all be 0
    buf[5] = addr; // assume dsp data struct big endian, MSB first
    buf[4] = addr >> 8;
    buf[3] = addr >> 16;
    buf[2] = addr >> 24;

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 6);
    _cs.state(mcu::gpio::State::HIGH);
}

uint32_t DSP::registerlevel_ReadOut(void) {
    uint8_t buf[2] = {0};
    uint8_t resBuf[4] = {0};
    uint32_t val;

    buf[0] = (DSP_READ << 7) | (opcode::REG_READ_OUT << 4); // head 16 bits, bit 15 dsp_write, bit14-12
    // opcode, then 7bit write number, here just
    // write 1 addr, so these bits all be 0
    buf[1] = 0; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then 7bit
    // write number, here just write 1 addr, so these bits all be 0

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    rx(resBuf, 4);
    _cs.state(mcu::gpio::State::HIGH);

    val = resBuf[3];
    val |= ((uint32_t)resBuf[2]) << 8;
    val |= ((uint32_t)resBuf[1]) << 16;
    val |= ((uint32_t)resBuf[0]) << 24;

    return val;
}

uint32_t DSP::registerlevel_read(uint32_t addr) {
    res_acquire(WAIT);
    uint32_t val = 0;

    wait_registerlevel();
    registerlevel_SendReadAddress(addr);
    wait_registerlevel();
    val = registerlevel_ReadOut();
    res_release();

    return val;
}

void DSP::registerlevel_BurstReadAddrSend(uint32_t addr, uint16_t byteNum) {
    uint8_t buf[6] = {0};
    uint16_t cmdHead;

    cmdHead = (DSP_READ << 15) | (opcode::REG_READ_ADDR_TRANS_OR_WRITE << 12) | (((uint16_t)byteNum / 4 - 1) << 5);

    buf[0] = cmdHead >> 8; //(DSP_READ<<7)|(REG_READ_ADDR_TRANS_OR_WRITE<<4);//head 16
    // bits, bit 15 dsp_write, bit14-12 opcode, then 7bit write
    // number, here just write 1 addr, so these bits all be 0
    buf[1] = cmdHead; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then
    // 7bit write number, here just write 1 addr, so these
    // bits all be 0
    buf[5] = addr; // assume dsp data struct big endian, MSB first
    buf[4] = addr >> 8;
    buf[3] = addr >> 16;
    buf[2] = addr >> 24;

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 6);
    _cs.state(mcu::gpio::State::HIGH);
}

void DSP::registerlevel_BurstReadOut(uint16_t byteNum, uint8_t *result) {
    uint8_t buf[2] = {0};
    uint16_t cmdHead;
    uint8_t res = 0xff;

    cmdHead = (DSP_READ << 15) | (opcode::REG_READ_OUT << 12) | (((uint16_t)byteNum / 4 - 1) << 5);
    buf[0] = cmdHead >> 8; //(DSP_READ<<7)|(REG_READ_OUT<<4);//head 16 bits,
    // bit 15 dsp_write, bit14-12 opcode, then 7bit write
    // number, here just write 1 addr, so these bits all
    // be 0
    buf[1] = cmdHead; // head 16 bits, bit 15 dsp_write, bit14-12 opcode, then
    // 7bit write number, here just write 1 addr, so these
    // bits all be 0
    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    rx(result, byteNum);
    _cs.state(mcu::gpio::State::HIGH);
}

void DSP::registerlevel_BurstRead(uint32_t addr, uint16_t byteNum, uint8_t *result) {
    res_acquire(WAIT);
    wait_registerlevel();
    registerlevel_BurstReadAddrSend(addr, byteNum);
    wait_registerlevel();
    registerlevel_BurstReadOut(byteNum, result);
    res_release();
}

//state 2-4
bool DSP::fw_download_via_hostspi() {
#if !HAS_DSP
    return 0;
#endif
    const uint32_t section[7] = {0x000000, 0x001000, 0x002000, 0x003000, 0x004000, 0x103000, 0x182C00};
    const uint32_t memory[7] = {0x10100000, 0x10900000, 0x11100000, 0x11900000, 0x10101000, 0x10200000, 0x1027FC00};
    const uint32_t size[7] = {0x04, 0x04, 0x04, 0x04, 1020, 511, 1};

    static uint8_t buf[512] = {0};
    uint16_t times = 0;

    uint32_t temp = 0;
    if(!s25fl064.dsp_fw_is_valid(sys_msa.CURRENT_DSP_IMAGE_ID())) {
        #if HAS_LOGGER
        logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_OTHER, (uint16_t)utils::log::FAULT_INFO::FAULT_OTHER_INVALID_DSP_FW);
        #endif
        app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_OTHER, 0xB024, app::msa::FAULT_OTHER, 1, false);
        task_fsm.goto_fault(app::msa::FAULT_OTHER_INVALID_DSP_FW);
        return false;
    }
    uint32_t dspBaseAddr = s25fl064.get_fw_start_address();
    dspBaseAddr += 0x100;

    // waking up memories, clear bit 12-13 5-6
    temp = registerlevel_read(0x008000B4);
    temp &= 0xFFFFCF9F;
    registerlevel_write(0x008000B4, temp);
    temp = registerlevel_read(0x008000B4);

    // stopping all uP Cores, hbhe....
    temp = registerlevel_read(0x00840000); // stop uP Core0
    temp &= 0xFFFFFFF0;                    // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840000, temp);

    temp = registerlevel_read(0x00840400); // stop uP Core1
    temp &= 0xFFFFFFF0;                    // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840400, temp);

    temp = registerlevel_read(0x00840800); // stop uP Core2
    temp &= 0xFFFFFFF0;                    // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840800, temp);

    temp = registerlevel_read(0x00840C00); // stop uP Core3
    temp &= 0xFFFFFFF0;                    // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840C00, temp);
    // stopping all uP Cores End

    // load code from flash to dsp
    // uint32_t f_crc_accum = DEFAULT_CRC32_INIT_VALUE;
    state(2);
    int y = 0;
    for (int z = 0; z < 7; z++) {
        y = 0;
        while (y < (size[z] * 1024)) {
            s25fl064.hsread(dspBaseAddr + section[z] + y, buf, 512);
            registerlevel_BurstWrite(memory[z] + y, 512, buf);
            y += 512;
        }
    }
    // loading firmware end

    // restarting all uP cores
    // reset uP core0
    temp = registerlevel_read(0x00840000);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xF;
    registerlevel_write(0x00840000, temp);
    // stop uP core0
    temp = registerlevel_read(0x00840000);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840000, temp);
    // clear runstall uP core0
    temp = registerlevel_read(0x00840000);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xa;
    registerlevel_write(0x00840000, temp);

    // reset uP core1
    temp = registerlevel_read(0x00840400);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xF;
    registerlevel_write(0x00840400, temp);
    // stop uP core1
    temp = registerlevel_read(0x00840400);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840400, temp);
    // clear runstall uP core1
    temp = registerlevel_read(0x00840400);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xa;
    registerlevel_write(0x00840400, temp);

    // reset uP core2
    temp = registerlevel_read(0x00840800);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xF;
    registerlevel_write(0x00840800, temp);
    // stop uP core2
    temp = registerlevel_read(0x00840800);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840800, temp);
    // clear runstall uP core2
    temp = registerlevel_read(0x00840800);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xa;
    registerlevel_write(0x00840800, temp);

    // reset uP core3
    temp = registerlevel_read(0x00840C00);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xF;
    registerlevel_write(0x00840C00, temp);
    // stop uP core3
    temp = registerlevel_read(0x00840C00);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xb;
    registerlevel_write(0x00840C00, temp);
    // clear runstall uP core3
    temp = registerlevel_read(0x00840C00);
    temp &= 0xFFFFFFF0; // Clear bit 0-3
    temp |= 0xa;
    registerlevel_write(0x00840C00, temp);
    // restarting all uP cores End

    state(3);
    while (!(registerlevel_read(0x0800005c) & 0x01)) { // Verify Successful FW load
        // sys_hrc.wait_us(50 * 1000);
        utils::rtos::delay(1);  
    }
    state(4);

    return true;
}

void DSP::wait_voltage_get_steady(app::vio::AIN::ID id, app::vio::DIO::ID en_id, float min, float max) {
    app::vio::AIN ain(id);
    float val;
    uint8_t times = 0;
    do {
        times++;
        val = ain.aval();
#ifdef DEBUG
        utils::debug::printf("aval=%d,dval=%d\n", (int)(val*1000), ain.dval());
#endif        
        if (val >= min && val <= max) {
            return;
        }
        utils::rtos::delay(1);  
    // } while (times <= 30);
    } while (times <= 100);
    app::vio::DIO en_pin(en_id);
    uint8_t en_state = en_pin.state() == app::vio::DIO::State::HIGH? 1: 0;
    #if HAS_LOGGER
    logger.log_AIN((uint8_t)id, val);
    logger.log_DIO((uint8_t)en_id, en_state);
    logger.log_FAULT((uint8_t)utils::log::FAULT_ID::FAULT_DSP_VCC, 0);
    #endif
    utils::debug::write_log("wait_v, id=%d, v=%d, en_pin=%d", (int)id, (int)(val * 1000), en_state);
    app::msa::MSA::set_status_latch_bit(0xB01E, app::msa::FAULT_DSP_VCC, 0xB024, app::msa::FAULT_DSP_VCC, 1, false);
    task_fsm.goto_fault();
}

void DSP::dsp_power_up() {
#if !HAS_DSP
    return;
#endif
    app::vio::DIO dsp_reset_n(app::vio::DIO::DSP_RST_N);
    dsp_reset_n.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(1);  

    ltc3884.Initialize();
    utils::rtos::delay(200);
    task_fsm.point(181);

    app::vio::DIO en_dsp_vdd18(app::vio::DIO::ID::EN_DSP_VDD18);
    en_dsp_vdd18.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDD18_ADC, app::vio::DIO::ID::EN_DSP_VDD18, 1.76f, 1.84f);
    task_fsm.point(182);

    app::vio::DIO en_dsp_vdd(app::vio::DIO::ID::EN_DSP_VDD); // enable ltc3884
    en_dsp_vdd.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(300);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDD_ADC, app::vio::DIO::ID::EN_DSP_VDD, 0.5f, 0.70f * 1.05); // HAS_DSP_DELAY
    task_fsm.point(183);

    app::vio::DIO en_dsp_vddm(app::vio::DIO::ID::EN_DSP_VDDM);
    en_dsp_vddm.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDM_ADC, app::vio::DIO::ID::EN_DSP_VDDM, 0.712f, 0.788f);
    task_fsm.point(184);
    app::vio::DIO en_dsp_vdda(app::vio::DIO::ID::EN_DSP_VDDA);
    en_dsp_vdda.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDA_ADC, app::vio::DIO::ID::EN_DSP_VDDA, 0.920f, 1.0f); // 0.985f
    task_fsm.point(185);
    app::vio::DIO en_dsp_vdda12(app::vio::DIO::ID::EN_DSP_VDDA12);
    en_dsp_vdda12.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDA12_ADC, app::vio::DIO::ID::EN_DSP_VDDA12, 1.17f, 1.23f);
#ifdef DEBUG   
    utils::debug::printf("dsp_power_up\n");
#endif    
}
//state x-> 0 
void DSP::dsp_power_down() {
#if !HAS_DSP
    return;
#endif
    state(0);
    // utils::rtos::delay(100); // notice polling and pm task to stop call dsp api

    app::vio::DIO dsp_rst_n(app::vio::DIO::ID::DSP_RST_N);
    dsp_rst_n.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10 * 1000);

    app::vio::DIO en_dsp_vdda12(app::vio::DIO::ID::EN_DSP_VDDA12);
    en_dsp_vdda12.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10 * 1000);

    app::vio::DIO en_dsp_vdda(app::vio::DIO::ID::EN_DSP_VDDA);
    en_dsp_vdda.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10 * 1000);

    app::vio::DIO en_dsp_vddm(app::vio::DIO::ID::EN_DSP_VDDM);
    en_dsp_vddm.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10 * 1000);

    app::vio::DIO en_dsp_vdd(app::vio::DIO::ID::EN_DSP_VDD);
    en_dsp_vdd.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(50 * 10000); // 1s

    app::vio::DIO en_dsp_vdd18(app::vio::DIO::ID::EN_DSP_VDD18);
    en_dsp_vdd18.state(app::vio::DIO::State::LOW);
    // sys_hrc.wait_us(10 * 1000);

    sys_msa.internal_write(0x9007, 0); // clear dsp ism lock status
    #if REDEFINE_9008
    sys_msa.flag_DspFwLoad = false; 
    sys_msa.flag_DspBringUp = false; 
    #else
    sys_msa.internal_bits_write(0x9008, 0b11 << 1, 0); // clear bit 2-1
    #endif
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

}

} // namespace dsp
} // namespace ec