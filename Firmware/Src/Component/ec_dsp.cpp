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

DSP::DSP(mcu::spi::SPI_BasicMaster &spi, utils::rtos::mutex &mutex, mcu::gpio::ID cs_id) 
: _spi{spi}, _mutex{mutex}, _cs{cs_id}
{
    _spi.baudrate(3);   //20MHz = 160MHz/2/(1+3), canopus /deneb dsp
}

void DSP::state(uint8_t state) {
    state_ = state;
    app::debug::DDB::write(0x9d7f, state);
    app::msa::MSA::internal_write_bit(0x9009, 0, state == 9 ? 1 : 0);
}

int DSP::tx(const uint8_t *data, size_t len) {
#if !HAS_DSP
    return 0;
#endif
    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.tx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
}

int DSP::rx(uint8_t *data, size_t len) {
#if !HAS_DSP
    return 0;
#endif

    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    _spi.rx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
}

bool DSP::res_acquire(uint32_t timeout_ms) {
// #if DSP_MUTEX_EN
    osStatus_t mutexStatus;
    mutexStatus = _mutex.acquire(timeout_ms);
    return mutexStatus == osOK;
// #else
//     utils::rtos::kernel::lock();
// #endif
}

void DSP::res_release() {
// #if DSP_MUTEX_EN
    osStatus_t mutexStatus;
    mutexStatus = _mutex.release();
// #else
//     utils::rtos::kernel::unlock();
// #endif
}

uint16_t DSP::API_w(int len, uint8_t *tx) {
    auto rsize = api(len, tx);
    return rsize;
}

uint16_t DSP::api(int len, uint8_t *tx) {
    return api_sub(len, tx, (uint8_t *)(&rsp_));
}

uint16_t DSP::api1(int len, uint8_t *tx, uint8_t *rx) {
    return api_sub(len, tx, rx);
}

uint16_t DSP::api_sub(int len, uint8_t *tx, uint8_t *rsp_ptr) {
    memset(trxbuf_, 0, sizeof(trxbuf_));
    memcpy(trxbuf_, tx, len);
    uint16_t tsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_LENGTH + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_LENGTH]);
    uint16_t rsize = (uint16_t)((trxbuf_[DSP_FRAME_TX_POS_MAXRESP + 1] << 8) | trxbuf_[DSP_FRAME_TX_POS_MAXRESP]);
    highlevel_request_response(tsize, rsize);
    memcpy(rsp_ptr, trxbuf_, rsize);
    RspHeader *rspHeader = (RspHeader *)rsp_ptr;
    ArgHeader *argHeader = (ArgHeader *)tx;

#ifdef DEBUG
    // if (argHeader->Command == 0x141 || argHeader->Command == 0x20A)
    if (0) {
        utils::debug::printf("tx:");
        for (int i = 0; i < len; i++) {
            utils::debug::printf("%02x ", tx[i]);
        }
        utils::debug::printf("\n");

        uint8_t *rx_str = (uint8_t *)rspHeader;
        utils::debug::printf("rx:");
        for (int i = 0; i < rspHeader->Length; i++) {
            utils::debug::printf("%02x ", rx_str[i]);
        }
        utils::debug::printf("\n");
    }
#endif

    // if (rspHeader->Length != rsize || rspHeader->Status != 0) {
    if (rspHeader->Length > rsize || rspHeader->Status != 0) { // real length should <= max response        
#ifdef DEBUG
        utils::debug::printf("dsp, req[len]=0x%x, req[cmd]=0x%x, rsp[len]=0x%x, rsp[status]=0x%x, rsp[info]=0x%x \n",
                             argHeader->Length,
                             argHeader->Command,
                             rspHeader->Length,
                             rspHeader->Status,
                             rspHeader->Info);
#endif
#if HAS_LOGGER
        // logger.log_DSP(argHeader, rspHeader);
#endif

        if (rspHeader->Status != 3) {
            utils::debug::write_log("dsp tx:");
            for (int i = 0; i < len; i++) {
                utils::debug::write_log("%02x ", tx[i]);
            }

            uint8_t *rx = (uint8_t *)rspHeader;
            utils::debug::write_log("rx:");
            uint16_t rx_len = rspHeader->Length > 0x30 ? 0x30 : rspHeader->Length;
            for (int i = 0; i < rx_len; i++) {
                utils::debug::write_log("%02x ", rx[i]);
            }
            logStop = true;
            // task_fsm.goto_fault();
        }
    }
    // return rsize;
    return rspHeader->Length;
}

bool DSP::is_highlevel(void) {
#if !HAS_DSP
    return true;
#endif
    uint8_t value = 0;
    uint8_t buf[2] = {0};
    value = (DSP_READ << 7) | (opcode::POLLING << 4);
    _cs.state(mcu::gpio::State::LOW);
    tx(&value, 1);
    rx(buf, 2);
    _cs.state(mcu::gpio::State::HIGH);
    if (buf[1] & 0x10 /* BIT 4 */) {
        return true;
    }
    return false;
}

bool DSP::wait_highlevel_forever() {
    do {
        if (is_highlevel()) {
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_DSP_WHLIP,0);//flag
            return true;
        }
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_DSP_WHLIP,1);//flag
        // sys_hrc.wait_us(100 * 1000);
        utils::rtos::delay(1);  
    } while (1);
    return false;
}

bool DSP::wait_highlevel() {
    do {
        if (is_highlevel()) {
            sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_DSP_WHLIP,0);//flag
            return true;
        }
        sys_msa.internal_write_bit(0x9321,app::msa::FLAG_9321_DSP_WHLIP,1);//flag
        // sys_hrc.wait_us(50 * 1000);
        utils::rtos::delay(1);  
    } while (1);
    return false;
}
void DSP::highlevel_request(size_t tSize) {
    uint16_t temp = 0;
    uint8_t buf[2] = {0};
    uint8_t tempBuf[4] = {0};
    uint16_t ii;
    uint16_t size;

    size = tSize / 4; // means how many words (32 bits)

    if (size > (MAX_BUFSIZ / 4)) {
        size = MAX_BUFSIZ / 4; // 128
    }

    temp = (DSP_WRITE << 15) | (opcode::HL_REQUEST << 12) | ((size - 1) << 5);

    buf[0] = temp >> 8;
    buf[1] = temp;

    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&trxbuf_, 4 * size);

    wait_highlevel();

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    tx(trxbuf_, tSize);
    _cs.state(mcu::gpio::State::HIGH);
}

void DSP::highlevel_response(size_t rSize) {
    uint16_t temp = 0;
    uint8_t buf[2] = {0};

    uint16_t ii;
    uint16_t size;

    size = rSize / 4; // means how many 32bits
    if (size > (MAX_BUFSIZ / 4)) {
        size = MAX_BUFSIZ / 4; // 128
    }
    temp = (DSP_READ << 15) | (opcode::HL_RESPONSE << 12) | ((size - 1) << 5); // rSize/4 means how many 32bits

    buf[0] = temp >> 8;
    buf[1] = temp;

    memset(trxbuf_, 0, MAX_BUFSIZ);

    if (setTranceiverMode) {
        wait_highlevel_forever();
        setTranceiverMode = false;

    } else {
        wait_highlevel();
    }

    _cs.state(mcu::gpio::State::LOW);
    tx(buf, 2);
    rx(trxbuf_, rSize);
    _cs.state(mcu::gpio::State::HIGH);

    app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&trxbuf_, 4 * size);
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

uint8_t DSP::fw_download_via_hostspi() {
#if !HAS_DSP
    return 0;
#endif
    const uint32_t section[7] = {0x000000, 0x001000, 0x002000, 0x003000, 0x004000, 0x103000, 0x182C00};
    const uint32_t memory[7] = {0x10100000, 0x10900000, 0x11100000, 0x11900000, 0x10101000, 0x10200000, 0x1027FC00};
    const uint32_t size[7] = {0x04, 0x04, 0x04, 0x04, 1020, 511, 1};

    static uint8_t buf[512] = {0};
    uint16_t times = 0;

    uint32_t temp = 0;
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

bool DSP::echo_test() {
#if !HAS_DSP
    return true;
#endif
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_Echo_arg_t *arg = (IPHI_Echo_arg_t *)&arg_;
    arg->header.Length = 0x200;
    arg->header.Command = 0x1;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x1FC;
    arg->header.Reserved = 0;
    for (int i = 0; i < 504; i++) {
        arg->data[i] = i / 2;
    }
    api(arg->header.Length, (uint8_t *)arg);
    res_release();

    IPHI_Echo_rsp_t *rsp = (IPHI_Echo_rsp_t *)&rsp_;
    if (0 != rsp->header.Status) {
        return false;
    }
    for (int i = 0; i < 504; i++) {
        if (rsp->data[i] != i / 2) {
            return false;
        }
    }
    return true;
}

void DSP::dsp_bring_up() {
#if !HAS_DSP
    return;
#endif
    state(0);
    dsp_power_up();
    task_fsm.point(186);
    step_start_dsp();
    task_fsm.point(187);
    step_config_dsp();
    task_fsm.point(188);
    // ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, sys_ddm.dsp_vdd);
    // avs_query_finished = true;
    avs_init();

    app::msa::init_900C();
    app::msa::init_901A();

    SetOtnMaintenanceSignalConfig(sys_ddm.dsp_use_channel_1, 1);
    SetOtnMaintenanceSignalConfig(sys_ddm.dsp_use_channel_2, 1);

    SetFlexOMaintenanceSignalConfig(sys_ddm.dsp_use_channel_1, 1);
    SetFlexOMaintenanceSignalConfig(sys_ddm.dsp_use_channel_2, 1);

    ControlTask(26, 1);
    ControlTask(27, 1);
    ControlTask(28, 1);
    ControlTask(31, 1);
    SetOpticalMonitorTriggerSource(0, 0);

#ifdef HAS_DSP_DELAY      
    TriggerMonitors(); // to reset OCM and Error counters 
    utils::rtos::delay(600); // DSP_DELAY
#endif

    if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_16QAM_PS) {
        const uint16_t cal_osnr_vector[] = {
            2454, 2472, 2488, 2505, 2523, 2542, 2562, 2582,
            2600, 2620, 2641, 2663, 2679, 2700, 2721, 2741,
            2764, 2786, 2819, 2857, 2887, 2907, 2922, 2927,
            2937, 2944, 2950, 2951, 2957, 2963, 2963, 2963};
        SetOpticalMonitorsConfig(0, 0, (uint16_t *)cal_osnr_vector);

        const uint16_t real_osnr_vector[] = {
            3904, 3968, 4032, 4096, 4160, 4224, 4288, 4352,
            4416, 4480, 4544, 4608, 4672, 4736, 4800, 4864,
            4928, 4992, 5120, 5248, 5376, 5504, 5632, 5760,
            5888, 6016, 6144, 6272, 6400, 6528, 6656, 6656};
        SetOpticalMonitorsConfig(0, 1, (uint16_t *)real_osnr_vector);
    } else if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK) {
        const uint16_t cal_osnr_vector_qpsk[] = {
            1319, 1337, 1355, 1374, 1394, 1414, 1443, 1456,
            1477, 1497, 1526, 1541, 1563, 1587, 1609, 1629,
            1657, 1675, 1692, 1717, 1742, 1761, 1777, 1798,
            1831, 1865, 1893, 1918, 1942, 1963, 1986, 2002};
        SetOpticalMonitorsConfig(0, 0, (uint16_t *)cal_osnr_vector_qpsk);

        const uint16_t real_osnr_vector_qpsk[] = {
            3520, 3584, 3648, 3712, 3776, 3840, 3904, 3968,
            4032, 4096, 4160, 4224, 4288, 4352, 4416, 4480,
            4544, 4608, 4672, 4736, 4800, 4864, 4928, 4992,
            5120, 5248, 5376, 5504, 5632, 5760, 5888, 6016};
        SetOpticalMonitorsConfig(0, 1, (uint16_t *)real_osnr_vector_qpsk);
    }

#if HAS_QUICK_LOF
    for (int channel = 0; channel < 4; channel++) {
        for (int map_level = 0; map_level < 4; map_level++) {
            SetOtnOhpHardwareAlarmsInterfacesConfig(channel, map_level, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
        }
    }
    SetOtnHardwareAlarmsInterfacesConfig(0, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer A, 1:ingress, otu_dlof, SSF0 -> p0.3 PLAI3
    SetOtnHardwareAlarmsInterfacesConfig(1, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer B, 1:ingress, otu_dlof, SSF1 -> p1.2 PLAI6
    SetOtnHardwareAlarmsInterfacesConfig(2, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer C, 1:ingress, otu_dlof, SSF2 -> p1.3 PLAI7
    SetOtnHardwareAlarmsInterfacesConfig(3, CANOPUS_IPHI_DIRECTION_DIRECTION__INGRESS, CANOPUS_IPHI_HARDWARE_PINS_HARDWARE_PINS__SSF, 0, 0, 1, 0); // 0:framer D, 1:ingress, otu_dlof, SSF3 -> p3.3 PLAI15

    // SetGpio(0, IPHI_GPIO_DIRECTION_OUTPUT, IPHI_GPIO_STATUS_LOW); // GPIO0 -> p1.3 
    // SetGpio(1, IPHI_GPIO_DIRECTION_OUTPUT, IPHI_GPIO_STATUS_LOW); // GPIO1 -> p3.3 
    // SetGpioMap(0x12345678, 0, 0, IPHI_GPIO_DIRECTION_OUTPUT);
    // SetGpioMap(0x12345678, 1, 1, IPHI_GPIO_DIRECTION_OUTPUT);
#if HAS_PLA0_INT
    NVIC_EnableIRQ(PLA0_IRQn);      //DISable in debug
#else
    NVIC_DisableIRQ(PLA0_IRQn);         //DISable in debug
#endif
    // DISABLE IRQ when leaving READY
#endif
    state(9);
    task_fsm.point(189);
}


void DSP::wait_voltage_get_steady(app::vio::AIN::ID id, float min, float max) {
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
    #if HAS_LOGGER
        logger.log_AIN((uint8_t)id, times, val);
    #endif
        utils::rtos::delay(1);  
    } while (times <= 30);
    utils::debug::write_log("wait_v,id=%d,v=%d", (int)id, (int)(val * 1000));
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
    task_fsm.point(182);
    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDD18_ADC, 1.76f, 1.84f);

    app::vio::DIO en_dsp_vdd(app::vio::DIO::ID::EN_DSP_VDD); // enable ltc3884
    en_dsp_vdd.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  
    task_fsm.point(183);
    // wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDD_ADC, 0.5f, 0.65f * 1.05);
    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDD_ADC, 0.5f, 0.70f * 1.05); // HAS_DSP_DELAY

    app::vio::DIO en_dsp_vddm(app::vio::DIO::ID::EN_DSP_VDDM);
    en_dsp_vddm.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDM_ADC, 0.712f, 0.788f);
    task_fsm.point(184);
    app::vio::DIO en_dsp_vdda(app::vio::DIO::ID::EN_DSP_VDDA);
    en_dsp_vdda.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDA_ADC, 0.920f, 1.0f); // 0.985f
    task_fsm.point(185);
    app::vio::DIO en_dsp_vdda12(app::vio::DIO::ID::EN_DSP_VDDA12);
    en_dsp_vdda12.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    wait_voltage_get_steady(app::vio::AIN::ID::DSP_VDDA12_ADC, 1.17f, 1.23f);
#ifdef DEBUG   
    utils::debug::printf("dsp_power_up\n");
#endif    
}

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
    sys_msa.internal_bits_write(0x9009, 0b1111 << 2, 0); // clear bit 5-2

}

uint8_t DSP::step_start_dsp() {
#if !HAS_DSP
    return 0;
#endif
    uint16_t temp;
    app::vio::DIO dsp_reset_n(app::vio::DIO::DSP_RST_N);
    dsp_reset_n.state(app::vio::DIO::State::LOW);
    utils::rtos::delay(100);  

    dsp_reset_n.state(app::vio::DIO::State::HIGH);
    utils::rtos::delay(30);  

    // Bring up Host SPI Communication
    bringup_registerlevel_write(0x00800C1C, 0xFFFFFFFF);
    bringup_registerlevel_write(0x00800C20, 0x0003FFFF);
    bringup_registerlevel_write(0x00800004, 0x00000000);
    bringup_registerlevel_write(0x00800004, 0x30000000);
    utils::rtos::delay(50);  
    // from now on, register-level function is ready

    fw_download_via_hostspi();

    // API Echo
    if (true == echo_test()) {
        state(5);
    } else {
        state(6);
#ifdef DEBUG
        utils::debug::write_log("echo failed");
#endif
        while (1) {
            utils::rtos::delay(100);
        }
    }
}

uint8_t DSP::step_config_dsp() {
    utils::rtos::delay(1);  

    if (is_hitless && sys_msa.read(0x9020) == 0 && sys_msa.read(0x9021) == 0 && sys_msa.read(0x9022) == 0 && sys_msa.read(0x9023) == 0) { // just avoid goto fault when upgrade from 2.d.39 to 2.d.3c which used 9014,9015,9020-9023
        sys_ddm.loadRegisterFromConfig(true);
    }

    uint16_t regv;
    regv = sys_msa.read(0x9014);
    uint8_t line_fec = regv >> 8;
    uint8_t pilot_symbol_separation = regv & 0xff;
    regv = sys_msa.read(0x9015);
    uint8_t line_shaping = LINE_SHAPING(regv);
    uint32_t bcd_mode = BCD_MODE(regv) * 100;
    regv = sys_msa.read(0x900B);
    uint8_t line_modulation = (regv >> 8) & 0xf;
    if (1 == line_modulation || 3 == line_modulation || 4 == line_modulation)
        line_modulation = 4;
    else if (0 == line_modulation || 5 == line_modulation || 6 == line_modulation || 8 == line_modulation || 9 == line_modulation || 15 == line_modulation)
        line_modulation = 8;
    else if (7 == line_modulation)
        line_modulation = 6;
    else
        line_modulation = 8;
    uint8_t ltx_osr = (regv >> 5) & 0x3;
    uint8_t lrx_osr = (regv >> 3) & 0x3;
    uint8_t host_modulation = HOST_MODULATION(regv);

    uint8_t signal_type[4];
    uint8_t line_mapping[4];
    uint8_t hrx_mapping[4];
    uint8_t htx_mapping[4];
    for (int dual = 0; dual < 4; dual++) {
        uint16_t regv = sys_msa.read(0x9020 + dual);
        signal_type[dual] = (regv >> 0) & 0xf;
        line_mapping[dual] = (regv >> 4) & 0xf;
        htx_mapping[dual] = (regv >> 8) & 0x3;
        hrx_mapping[dual] = (regv >> 10) & 0x3;
    }
    
    SetHostBallMap(hrx_mapping, htx_mapping);

    SetOverrideDefaultConfig(12, 0); // for ZTE
    
    SetTransceiverMode(0, line_fec, pilot_symbol_separation, line_shaping,
                       line_modulation, bcd_mode, ltx_osr, lrx_osr, 0,
                       signal_type, line_mapping, host_modulation);

#if HAS_OTUC1
    regv = sys_msa.read(0x9062);
    if (regv >> 2 & 1) {
        SetFlexoGroupConfigWrapper(regv);
    }
#endif

    if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_16QAM_PS) {
        protection_switch_over_timeout_issue(); // just for 200G-16QAM-PS
        dsp_mode_16qam_ps();
    } else if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_400ZR) {
        dsp_mode_400zr();
    } else if (sys_ddm.dsp_mode == ec::dsp::dsp_mode::DSP_MODE_200G_QPSK) {
        dsp_mode_200g_qpsk();
    } else {
        dsp_mode_200g_qpsk();
    }

    sys_ddm.set_host_lane_use_flag();

    app::msa::cb_B011_func(sys_msa.read(0xB011), sys_msa.theB011ValOld);
    app::msa::cb_B012_func(sys_msa.read(0xB012), sys_msa.theB012ValOld);
    app::msa::cb_B014_func(sys_msa.read(0xB014), sys_msa.theB014ValOld);
    app::msa::cb_9F02_func(sys_msa.read(0x9F02), sys_msa.the9F02ValOld);

    state(8);
    return 0;
}

void DSP::protection_switch_over_timeout_issue() {
    register_bit_write(0x898000ec,19, 0, 8);
    register_bit_write(0x898000f0,19, 0,31);
    register_bit_write(0x898000e0,19, 0,31);
    register_bit_write(0x898000e4,19, 0,31);
    register_bit_write(0x89800130,24,21, 8);
    register_bit_write(0x89800130,28,25, 8);
    register_bit_write(0x89800134, 3, 0, 8);
}

void DSP::dsp_mode_200g_qpsk() {
    uint8_t lane;
    uint16_t uint16Val;
    for (lane = 0; lane < 4; lane++) {
        SetLineEgressHighSrPulseShaping(lane, sys_ddm.roll_off_factor[lane], sys_ddm.pulse_shaping_filter[lane]);
    }

    for (lane = 0; lane < 4; lane++) {
        SetLineEgressHighSrLaneAmplitude(lane, sys_ddm.amplitude[lane]);
    }

    for (lane = 0; lane < 4; lane++) {
        SetLineEgressHighSrLaneSkew(lane, sys_ddm.skew[lane]);
    }
    

#if 0 // on-demand
    for (lane = 0; lane < 4; lane++) {
        SetLineEgressHighSrPreEmphasis(lane,
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][0],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][1],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][2],
                                       sys_ddm.high_sr_pre_emphasis_enable[lane],
                                       0,
                                       0,
                                       0,
                                       0);
    }
#else   
    for (lane = 0; lane < 4; lane++) {
        SetLineEgressHighSrPreEmphasis(lane,
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][0],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][1],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][2],
                                       sys_ddm.high_sr_pre_emphasis_enable[lane],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][3],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][4],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][5],
                                       sys_ddm.high_sr_pre_emphasis_coefficients[lane][6]);
    }
#endif 

    SetLineIngressSkew(0, sys_ddm.polarization_h_skew_phase_i);
    SetLineIngressSkew(1, sys_ddm.polarization_v_skew_phase_i);

    // SetHostIngressLanePolarity(sys_ddm.host_ingress_lane_polarity);
    SetHostIngressLanePolarity(sys_msa.read(0x907D) & 0xff); // on-demand
    if (uint16Val = sys_msa.read(0x907C) & 0xff) {
        SetHostEgressLanePolarity(uint16Val);
    }

    if (uint16Val = sys_msa.read(0x9073) & 0xff) {
        for (uint8_t i = 0; i < 4; i++) {
            dsp_canopus.SetLineEgressLaneMute(i, (uint16Val >> i & 1) ? 1 : 0);
        }
    }
    SetLineIngressFleCdRangeWrapper();
    for (lane = 0; lane < 8; lane++) {
        SetHostIngressFilterCoefficients(lane, sys_ddm.host_ingress_filter_coefficients[lane], sys_ddm.low_eye[lane], sys_ddm.high_eye[lane]);
    }
    // SetHostIngressFilterCoefficientsWrapper();

    SetLineIngressAgcConfigWrapper();
}
void DSP::dsp_mode_400zr() {
    uint8_t lane;
    // utils::debug::printf("SetLineEgressLowSrLaneSkew\n");
    // SetLineEgressLowSrLaneSkew(0, 0);
    SetLineEgressLowSrLaneSkew(1, (int16_t)(-0.11 * 512) & 0xffff);
    SetLineEgressLowSrLaneSkew(2, (int16_t)(-0.37 * 512) & 0xffff);
    SetLineEgressLowSrLaneSkew(3, (int16_t)(-0.54 * 512) & 0xffff);

    // utils::debug::printf("SetLineEgressLowSrFilterCoefficients\n");
    int16_t coefs[7] = {0, 0, int(-0.1 * 128) & 0x1ff, int(0.7 * 128) & 0x1ff, int(-0.1 * 128) & 0x1ff, 0, 0};
    for (lane = 0; lane < 4; lane++) {
        SetLineEgressLowSrFilterCoefficients(lane, coefs);
    }

    // utils::debug::printf("SetLineEgressLowSrLaneAttenuation\n");
    SetLineEgressLowSrLaneAttenuation(0, int(65536 * 0.60));
    SetLineEgressLowSrLaneAttenuation(1, int(65536 * 0.60));
    SetLineEgressLowSrLaneAttenuation(2, int(65536 * 0.60));
    SetLineEgressLowSrLaneAttenuation(3, int(65536 * 0.60));

    // utils::debug::printf("SetLineIngressSkew\n");
    SetLineIngressSkew(0, -4);
    SetLineIngressSkew(1, 9);
}

void DSP::dsp_mode_16qam_ps() {
    dsp_mode_200g_qpsk();
}

bool DSP::avs_query_finished = true;

void DSP::avs_init() {
    avs_query_finished = true;
    sys_msa.internal_write_bit(0x901E, 1, 0);
}

void DSP::avs() {
#if !HAS_DSP
    return;
#endif
    if (!dsp_canopus.isReady() || app::msa::MSA::DISABLE_AVS())
        return;
    IPHI_ControlAvs_rsp_t _poll_slow_buf;
    IPHI_ControlAvs_rsp_t *rsp; // = (IPHI_ControlAvs_rsp_t*)&_rsp;
    uint16_t avs_step_dac = ltc3884.get_dac_by_mv(sys_ddm.avs_step);
    uint16_t current_vddc_mv = (uint16_t)ltc3884.get_mv_by_dac(ltc3884.vout_val);

    if (avs_query_finished) {
        rsp = dsp_canopus.ControlAvs(1, sys_ddm.avs_step, current_vddc_mv, 0, 2 * sys_ddm.avs_ratio / 10, 0, (IPHI_ControlAvs_rsp_t*)&_poll_slow_buf); // start avs
        avs_query_finished = false;
    } else {
        rsp = dsp_canopus.ControlAvs(0, sys_ddm.avs_step, current_vddc_mv, 0, 2 * sys_ddm.avs_ratio / 10, 0, (IPHI_ControlAvs_rsp_t*)&_poll_slow_buf); // query avs
        if (rsp->AVSStatus != CANOPUS_IPHI_CONTROL_AVS_STATUS_AVS_FINISHED) {
            return;
        }
        avs_query_finished = true;
        switch (rsp->Flag) {
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_GOOD:
#ifdef DEBUG
            utils::debug::printf("good \n");
#endif
            sys_msa.internal_write_bit(0x901E, 1, 1);
            break;
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_LOW:
#ifdef DEBUG
            utils::debug::printf("decrease,vout=%d,step_dac=%d,avs_ratio=%d\n", ltc3884.vout_val, avs_step_dac, sys_ddm.avs_ratio);
#endif
            if (ltc3884.vout_val - avs_step_dac >= ltc3884.get_dac_by_mv(0.540f * 1000)) { // 540, 0.54v minimum
                ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, ltc3884.vout_val - avs_step_dac);
            }
            break;
        case CANOPUS_IPHI_CONTROL_AVS_FLAG_AVS_HIGH:
#ifdef DEBUG
            utils::debug::printf("increase,vout=%d,step_dac=%d,avs_ratio=%d\n", ltc3884.vout_val, avs_step_dac, sys_ddm.avs_ratio);
#endif
            if (ltc3884.vout_val + avs_step_dac <=
                ltc3884.get_dac_by_mv(0.7f * 1.05 * 1000)) { //maximum 0.648v->0.7v
                ltc3884.write_word(bd::dsp::LTC3884::VOUT_COMMAND, ltc3884.vout_val + avs_step_dac);
            }
            break;
        }
    }
}

////**************** Canopus offical APIs ***************////
// 2.0 Host Egress Interface
bool DSP::SetHostEgressLanePolarity(uint8_t polarity) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostEgressLanePolarity_arg_t *arg = (IPHI_SetHostEgressLanePolarity_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x10C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarity = polarity;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
IPHI_GetHostEgressLaneStatus_rsp_t *DSP::GetHostEgressLaneStatus(uint8_t lane, IPHI_GetHostEgressLaneStatus_rsp_t* data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostEgressLaneStatus_arg_t *arg = (IPHI_GetHostEgressLaneStatus_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0xf7;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
IPHI_GetHostPulseResponse_rsp_t *DSP::GetHostPulseResponse(uint8_t lane, IPHI_GetHostPulseResponse_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostPulseResponse_arg_t *arg = (IPHI_GetHostPulseResponse_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x230;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 80;
    arg->header.Reserved = 0;
    arg->lane = lane;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (IPHI_GetHostPulseResponse_rsp_t *)&rsp_;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
IPHI_GetHostRxStatus_rsp_t *DSP::GetHostRxStatus(uint8_t lane, IPHI_GetHostRxStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostRxStatus_arg_t *arg = (IPHI_GetHostRxStatus_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x222;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 68;
    arg->header.Reserved = 0;
    arg->lane = lane;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (IPHI_GetHostRxStatus_rsp_t *)&rsp_;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

// 3.0 Host Ingress Interface
bool DSP::SetHostIngressLanePolarity(uint8_t polarity) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostIngressLanePolarity_arg_t *arg = (IPHI_SetHostIngressLanePolarity_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x110;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarity = polarity;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetHostIngressLaneMute(uint8_t dual, uint8_t mute) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostIngressLaneMute_arg_t *arg = (IPHI_SetHostIngressLaneMute_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x114;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->mute = mute;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetHostIngressFilterCoefficients(
    uint8_t lane, int16_t *coefficients, uint16_t low_eye, uint16_t high_eye) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostIngressFilterCoefficients_arg_t *arg = (IPHI_SetHostIngressFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 0x14;
    arg->header.Command = 0x112;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->coefficients[0] = coefficients[0];
    arg->coefficients[1] = coefficients[1];
    arg->coefficients[2] = coefficients[2];
    arg->low_eye = low_eye;
    arg->high_eye = high_eye;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetHostIngressFilterCoefficients_rsp_t *DSP::GetHostIngressFilterCoefficients(uint8_t lane) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostIngressFilterCoefficients_arg_t *arg = (IPHI_GetHostIngressFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x113;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 16;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetHostIngressFilterCoefficients_rsp_t *)&rsp_;
}



#if 0
int16_t host_ingress_filter_coefficients[8][3];
uint16_t low_eye[8];
uint16_t high_eye[8];

void DSP::SetHostIngressFilterCoefficientsWrapper() {
    uint32_t startAddr = bd::flash::S25FL064::CFG_START_ADDR_COMMON;
    uint8_t lane;

    if (sys_ddm.isSingleConfig()) {
        for (int lane = 0; lane < 8; lane++) {
            host_ingress_filter_coefficients[lane][0] = -50;
            host_ingress_filter_coefficients[lane][1] = 700;
            host_ingress_filter_coefficients[lane][2] = 50;
            low_eye[lane] = 1000;
            high_eye[lane] = 2000;
        }
    } else {
        for (lane = 0; lane < 8; lane++) {
            host_ingress_filter_coefficients[lane][0] = sys_ddm.getConfigInt16(startAddr, bd::flash::S25FL064::coefficients_0 + lane * 10, 2, 1, -50);
            host_ingress_filter_coefficients[lane][1] = sys_ddm.getConfigInt16(startAddr, bd::flash::S25FL064::coefficients_1 + lane * 10, 2, 1, 700);
            host_ingress_filter_coefficients[lane][2] = sys_ddm.getConfigInt16(startAddr, bd::flash::S25FL064::coefficients_2 + lane * 10, 2, 1, 50);
            low_eye[lane] = sys_ddm.getConfigUInt16(startAddr, bd::flash::S25FL064::low_eye + lane * 10, 2, 1, 1000);
            high_eye[lane] = sys_ddm.getConfigUInt16(startAddr, bd::flash::S25FL064::high_eye + lane * 10, 2, 1, 2000);
        }

        // is new value is empty, move old to new
        if (low_eye[7] == 0xffff && high_eye[7] == 0xffff) {
            for (lane = 0; lane < 8; lane++) {
                host_ingress_filter_coefficients[lane][0] = sys_ddm.deleted_host_ingress_filter_coefficients[0];
                host_ingress_filter_coefficients[lane][1] = sys_ddm.deleted_host_ingress_filter_coefficients[1];
                host_ingress_filter_coefficients[lane][2] = sys_ddm.deleted_host_ingress_filter_coefficients[2];
                low_eye[lane] = sys_ddm.deleted_low_eye;
                high_eye[lane] = sys_ddm.deleted_high_eye;
            }
        }

        for (lane = 0; lane < 8; lane++) {
            if (low_eye[lane] < 500 || low_eye[lane] > 1500) {
                low_eye[lane] = 1000;
            }
            if (high_eye[lane] < 1500 || high_eye[lane] > 2500) {
                high_eye[lane] = 2000;
            }
        }
    }

    for (lane = 0; lane < 8; lane++) {
        SetHostIngressFilterCoefficients(lane, host_ingress_filter_coefficients[lane], low_eye[lane], high_eye[lane]);
    }
}
#endif

    // 4.0 Line Egress Interface

bool DSP::SetLineEgressLowSrLaneAttenuation(uint8_t lane, uint16_t attenuation) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *arg = (IPHI_SetLineEgressLowSrLaneAttenuation_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x128;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->attenuation = attenuation;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
bool DSP::SetLineEgressLowSrFilterCoefficients(uint8_t lane, int16_t *coefficients) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *arg = (IPHI_SetLineEgressLowSrFilterCoefficients_arg_t *)&arg_;
    arg->header.Length = 0x18;
    arg->header.Command = 0x11c;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->coefficients[0] = coefficients[0];
    arg->coefficients[1] = coefficients[1];
    arg->coefficients[2] = coefficients[2];
    arg->coefficients[3] = coefficients[3];
    arg->coefficients[4] = coefficients[4];
    arg->coefficients[5] = coefficients[5];
    arg->coefficients[6] = coefficients[6];
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
 
bool DSP::SetLineEgressLowSrLaneSkew(uint8_t lane, int16_t skew) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressLowSrLaneSkew_arg_t *arg = (IPHI_SetLineEgressLowSrLaneSkew_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x120;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->skew = skew;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
 
bool DSP::SetLineEgressHighSrLaneSkew(uint8_t lane, int16_t skew) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressHighSrLaneSkew_arg_t *slehsls_arg = (IPHI_SetLineEgressHighSrLaneSkew_arg_t *)&arg_;
    slehsls_arg->header.Length = 12;
    slehsls_arg->header.Command = 0x11E;
    slehsls_arg->header.Tag = 0;
    slehsls_arg->header.MaxResponse = 4;
    slehsls_arg->header.Reserved = 0;
    slehsls_arg->lane = lane;
    slehsls_arg->skew = skew;
    api(slehsls_arg->header.Length, (uint8_t *)slehsls_arg);
    res_release();
    return true;
}

bool DSP::SetLineEgressHighSrPulseShaping(uint8_t lane, uint8_t roll_off_factor, uint8_t pulse_shaping_filter) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressHighSrPulseShaping_arg_t *slehsps_arg = (IPHI_SetLineEgressHighSrPulseShaping_arg_t *)&arg_;
    slehsps_arg->header.Length = 12;
    slehsps_arg->header.Command = 0x122;
    slehsps_arg->header.Tag = 0;
    slehsps_arg->header.MaxResponse = 4;
    slehsps_arg->header.Reserved = 0;
    slehsps_arg->lane = lane;
    slehsps_arg->roll_off_factor = roll_off_factor;
    slehsps_arg->pulse_shaping_filter = pulse_shaping_filter;
    api(slehsps_arg->header.Length, (uint8_t *)slehsps_arg);
    res_release();
    return true;
}    

IPHI_GetLineEgressHighSrPulseShaping_rsp_t *DSP::GetLineEgressHighSrPulseShaping(uint8_t lane) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineEgressHighSrPulseShaping_arg_t *arg = (IPHI_GetLineEgressHighSrPulseShaping_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x123;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetLineEgressHighSrPulseShaping_rsp_t *)&rsp_;
}    

bool DSP::SetLineEgressHighSrPreEmphasis(uint8_t lane,
                                             int8_t coefficients_28,
                                             int8_t coefficients_29,
                                             int8_t coefficients_30,
                                             uint8_t enable,
                                             int8_t coefficients_26,
                                             int8_t coefficients_27,
                                             int8_t coefficients_31,
                                             int8_t coefficients_32) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressHighSrPreEmphasis_arg_t *slehspe_arg = (IPHI_SetLineEgressHighSrPreEmphasis_arg_t *)&arg_;
    slehspe_arg->header.Length = 0x48;
    slehspe_arg->header.Command = 0x124;
    slehspe_arg->header.Tag = 0;
    slehspe_arg->header.MaxResponse = 4;
    slehspe_arg->header.Reserved = 0;
    slehspe_arg->lane = lane;
    memset(slehspe_arg->coefficients, 0, 60);
    slehspe_arg->coefficients[26] = coefficients_26;
    slehspe_arg->coefficients[27] = coefficients_27;
    slehspe_arg->coefficients[28] = coefficients_28;
    slehspe_arg->coefficients[29] = coefficients_29;
    slehspe_arg->coefficients[30] = coefficients_30;
    slehspe_arg->coefficients[31] = coefficients_31;
    slehspe_arg->coefficients[32] = coefficients_32;
    slehspe_arg->enable = enable;
    api(slehspe_arg->header.Length, (uint8_t *)slehspe_arg);
    res_release();
    return true;
}

IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *DSP::GetLineEgressHighSrPreEmphasis(uint8_t lane) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineEgressHighSrPreEmphasis_arg_t *arg = (IPHI_GetLineEgressHighSrPreEmphasis_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x125;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x44;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetLineEgressHighSrPreEmphasis_rsp_t *)&rsp_;
}

bool DSP::SetLineEgressHighSrLaneAmplitude(uint8_t lane, uint16_t amplitude) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *slehsla_arg = (IPHI_SetLineEgressHighSrLaneAmplitude_arg_t *)&arg_;
    slehsla_arg->header.Length = 12;
    slehsla_arg->header.Command = 0x126;
    slehsla_arg->header.Tag = 0;
    slehsla_arg->header.MaxResponse = 4;
    slehsla_arg->header.Reserved = 0;
    slehsla_arg->lane = lane;
    slehsla_arg->amplitude = amplitude;
    api(slehsla_arg->header.Length, (uint8_t *)slehsla_arg);
    res_release();
    return true;
}

bool DSP::SetLineEgressLaneMute(uint8_t lane, uint8_t mute) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineEgressLaneMute_arg_t *arg = (IPHI_SetLineEgressLaneMute_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x12C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->mute = mute;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
    // 5.0 Line Ingress Interface
bool DSP::SetLineIngressSkew(uint8_t polarization, int16_t skew_phase_i) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineIngressSkew_arg_t *arg = (IPHI_SetLineIngressSkew_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x12E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->polarization = polarization;
    arg->skew_phase_i = skew_phase_i;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
bool DSP::SetLineIngressFleCdRange(int32_t min_cd, int32_t max_cd) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineIngressFleCdRange_arg_t *arg = (IPHI_SetLineIngressFleCdRange_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x138;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->min_cd = min_cd;
    arg->max_cd = max_cd;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

void DSP::SetLineIngressFleCdRangeWrapper() { // on-demand
    int32_t min_cd = (sys_msa.read(0x9017) << 16) | sys_msa.read(0x9018);
    int32_t max_cd = (sys_msa.read(0x9019) << 16) | sys_msa.read(0x901A);
    if (min_cd != 0 && max_cd != 0) {
        dsp_canopus.SetLineIngressFleCdRange(min_cd, max_cd);
    } else if (min_cd != 0) {
        IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(min_cd, rsp->max_cd);
    } else if (max_cd != 0) {
        IPHI_GetLineIngressFleCdRange_rsp_t *rsp = dsp_canopus.GetLineIngressFleCdRange();
        dsp_canopus.SetLineIngressFleCdRange(rsp->min_cd, max_cd);
    }
}

IPHI_GetLineIngressFleCdRange_rsp_t *DSP::GetLineIngressFleCdRange() {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineIngressFleCdRange_arg_t *arg = (IPHI_GetLineIngressFleCdRange_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x139;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xc;
    arg->header.Reserved = 0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetLineIngressFleCdRange_rsp_t *)&rsp_;
}
bool DSP::SetLineIngressAgcConfig(uint8_t lane, uint8_t signal_ref, uint16_t signal_gain, uint16_t signal_max, uint16_t signal_min, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineIngressAgcConfig_arg_t *arg = (IPHI_SetLineIngressAgcConfig_arg_t *)&arg_;
    arg->header.Length = 0x14;
    arg->header.Command = 0x13c;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->signal_reference = signal_ref;
    arg->signal_gain = signal_gain;
    arg->signal_max = signal_max;
    arg->signal_min = signal_min;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
bool DSP::SetLineIngressLosConfig(uint8_t lane, uint8_t signal_dn, uint8_t signal_up, uint8_t signal_high, uint8_t mode, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLineIngressLosConfig_arg_t *arg = (IPHI_SetLineIngressLosConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x13a;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    arg->signal_detect_dn = signal_dn;
    arg->signal_detect_up = signal_up;
    arg->signal_detect_high = signal_high;
    arg->mode = mode;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
void DSP::SetLineIngressAgcConfigWrapper() {
    uint8_t sig_ref[4];
    uint8_t los_thres[4];

    sig_ref[0] = sys_msa.read(0x9078) & 0xff;
    sig_ref[1] = sys_msa.read(0x9078) >> 8;
    sig_ref[2] = sys_msa.read(0x9079) & 0xff;
    sig_ref[3] = sys_msa.read(0x9079) >> 8;

    los_thres[0] = sys_msa.read(0x907e) & 0xff;
    los_thres[1] = sys_msa.read(0x907e) >> 8;
    los_thres[2] = sys_msa.read(0x907f) & 0xff;
    los_thres[3] = sys_msa.read(0x907f) >> 8;

    for (int lane = 0; lane < 4; lane++) {
        SetLineIngressAgcConfig(lane, sig_ref[lane], 256, 511, 0, 1);
        SetLineIngressLosConfig(lane, los_thres[lane], los_thres[lane] + 2, 66, 1, 1);
    }
}

IPHI_GetLineIngressDspStatus_rsp_t *DSP::GetLineIngressDspStatus(IPHI_GetLineIngressDspStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineIngressDspStatus_arg_t *arg = (IPHI_GetLineIngressDspStatus_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x13F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x1C;
    arg->header.Reserved = 0;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

IPHI_GetLineIngressAgcStatus_rsp_t *DSP::GetLineIngressAgcStatus(IPHI_GetLineIngressAgcStatus_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineIngressAgcStatus_arg_t *arg = (IPHI_GetLineIngressAgcStatus_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x13E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

bool DSP::ReStartLineIngressDsp(uint8_t action) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ReStartLineIngressDsp_arg_t *arg = (IPHI_ReStartLineIngressDsp_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1f5;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->action = action;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 6.1 Framer - Configuration 
bool DSP::SetOtnOhpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t map_level, uint8_t hardware_pin_select,
                                           uint8_t ddeg_bus, uint8_t dtim_bus, uint8_t diae_bus, uint8_t dbiae_bus, 
                                           uint8_t dbdi_bus, uint8_t dltc_bus, uint8_t dais_bus, uint8_t doci_bus, 
                                           uint8_t dlck_bus, uint8_t dmsim, uint8_t dplm, uint8_t dcsf) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *arg = (IPHI_SetOtnOhpHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x18;
    arg->header.Command = 0x149;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->hardware_pin_select = hardware_pin_select;
    arg->ddeg_bus = ddeg_bus;
    arg->dtim_bus = dtim_bus;
    arg->diae_bus = diae_bus;
    arg->dbiae_bus = dbiae_bus;
    arg->dbdi_bus = dbdi_bus;
    arg->dltc_bus = dltc_bus;
    arg->dais_bus = dais_bus;
    arg->doci_bus = doci_bus;
    arg->dlck_bus = dlck_bus;
    arg->dmsim = dmsim;
    arg->dplm = dplm;
    arg->dcsf = dcsf;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}
#if HAS_QUICK_LOF
bool DSP::SetOtnHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t direction, uint8_t hardware_pin_select, uint8_t otu_dloflane,
                                           uint8_t otu_dlol, uint8_t otu_dlof, uint8_t otu_dlom) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *arg = (IPHI_SetOtnHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x145;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->hardware_pin_select = hardware_pin_select;
    arg->otu_dloflane = otu_dloflane;
    arg->otu_dlol = otu_dlol;
    arg->otu_dlof = otu_dlof;
    arg->otu_dlom = otu_dlom;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}
#endif

bool DSP::SetOtnGmpHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, 
            uint8_t odu_map1_dloflom, uint8_t odu_map2_dloflom, uint8_t gmp_host_dloomfi, 
            uint8_t gmp_map1_dloomfi, uint8_t gmp_map2_dloomfi) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *arg = (IPHI_SetOtnGmpHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x147;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->hardware_pin_select = hardware_pin_select;
    arg->odu_map1_dloflom = odu_map1_dloflom;
    arg->odu_map2_dloflom = odu_map2_dloflom;
    arg->gmp_host_dloomfi = gmp_host_dloomfi;
    arg->gmp_map1_dloomfi = gmp_map1_dloomfi;
    arg->gmp_map2_dloomfi = gmp_map2_dloomfi;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}

bool DSP::SetFlexOHardwareAlarmsInterfacesConfig(uint8_t channel, uint8_t hardware_pin_select, 
            uint8_t flexo_dlol, uint8_t flexo_dlom, uint8_t flexo_dloflom, uint8_t flexo_drdi, uint8_t flexo_dgidm, uint8_t flexo_dpmm) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *arg = (IPHI_SetFlexOHardwareAlarmsInterfacesConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x14D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->hardware_pin_select = hardware_pin_select;
    arg->flexo_dlol = flexo_dlol;
    arg->flexo_dlom = flexo_dlom;
    arg->flexo_dloflom = flexo_dloflom;
    arg->flexo_drdi = flexo_drdi;
    arg->flexo_dgidm = flexo_dgidm;
    arg->flexo_dpmm = flexo_dpmm;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}

#if HAS_OTUC1
bool DSP::SetFlexoGroupConfig(uint8_t *channel_sync) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetFlexoGroupConfig_arg_t *arg =
        (IPHI_SetFlexoGroupConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x151;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel_sync[0] = channel_sync[0];
    arg->channel_sync[1] = channel_sync[1];
    arg->channel_sync[2] = channel_sync[2];
    arg->channel_sync[3] = channel_sync[3];    
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

void DSP::SetFlexoGroupConfigWrapper(uint16_t regv) {
    uint8_t channel_sync[4];
    channel_sync[0] =  regv >> 3 & 1; // frame D
    channel_sync[1] =  regv >> 4 & 1; 
    channel_sync[2] =  regv >> 5 & 1;
    channel_sync[3] =  regv >> 6 & 1; // frame A
    SetFlexoGroupConfig(channel_sync);
}
#endif

bool DSP::SetOtnMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtnMaintenanceSignalConfig_arg_t *arg = (IPHI_SetOtnMaintenanceSignalConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x236;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->maintenance_signal = maintenance_signal;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetFlexOMaintenanceSignalConfig(uint8_t channel, uint8_t maintenance_signal) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetFlexOMaintenanceSignalConfig_arg_t *arg = (IPHI_SetFlexOMaintenanceSignalConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x239;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->maintenance_signal = maintenance_signal;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 6.2 Framer - Overhead Processor

bool DSP::SetFlexOOhpSourceMode(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid, uint8_t avail) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetFlexOOhpSourceMode_arg_t *arg = (IPHI_SetFlexOOhpSourceMode_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x1be;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    for (int i = 0; i < 8; i++)
        arg->phy_map_value[i] = phy_map[i];
    arg->gid_value = gid;
    arg->pid_value = pid;
    arg->avail_value = avail;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
IPHI_GetFlexOOhpSourceMode_rsp_t *DSP::GetFlexOOhpSourceMode(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetFlexOOhpSourceMode_arg_t *arg = (IPHI_GetFlexOOhpSourceMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1bf;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x2c;
    arg->header.Reserved = 0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetFlexOOhpSourceMode_rsp_t *)&rsp_;
}

bool DSP::SetFlexOOhpSinkFieldsExpected(uint8_t channel, uint32_t *phy_map, uint32_t gid, uint8_t pid) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *arg = (IPHI_SetFlexOOhpSinkFieldsExpected_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x1c0;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    for (int i = 0; i < 8; i++)
        arg->phy_map_expected[i] = phy_map[i];
    arg->gid_expected = gid;
    arg->pid_expected = pid;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *DSP::GetFlexOOhpSinkFieldsAccepted(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *arg = (IPHI_GetFlexOOhpSinkFieldsAccepted_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x213;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x2c;
    arg->header.Reserved = 0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetFlexOOhpSinkFieldsAccepted_rsp_t *)&rsp_;
}
    // 6.3 Framer - Ethernet
#if HAS_ETHERNET

IPHI_ReadEthernetPacketTrap_rsp_t *DSP::ReadEthernetPacketTrap(uint8_t channel, uint8_t direction, uint8_t clean_memory) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ReadEthernetPacketTrap_arg_t *arg = (IPHI_ReadEthernetPacketTrap_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x19A;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x108;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->clean_memory = clean_memory;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_ReadEthernetPacketTrap_rsp_t *)&rsp_;
}        

bool DSP::SetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction, uint64_t mac_source_address, uint64_t mac_source_address_mask, 
                                          uint64_t mac_destination_address, uint64_t mac_destination_address_mask, uint16_t mac_ethertype,
                                          uint16_t mac_ethertype_mask) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetEthernetPacketTrapConfig_arg_t *arg =
        (IPHI_SetEthernetPacketTrapConfig_arg_t *)&arg_;
    arg->header.Length = 0x30;
    arg->header.Command = 0x198;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->mac_source_address = mac_source_address;
    arg->mac_source_address_mask = mac_source_address_mask;
    arg->mac_destination_address = mac_destination_address;
    arg->mac_destination_address_mask = mac_destination_address_mask;
    arg->mac_ethertype = mac_ethertype;
    arg->mac_ethertype_mask = mac_ethertype_mask;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
IPHI_GetEthernetPacketTrapConfig_rsp_t *DSP::GetEthernetPacketTrapConfig(uint8_t channel, uint8_t direction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetPacketTrapConfig_arg_t *arg = (IPHI_GetEthernetPacketTrapConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x199;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x28;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetPacketTrapConfig_rsp_t *)&rsp_;
}

#if 0
bool DSP::SetEthernetFec(uint8_t channel, uint8_t bypass_correction_enable, uint8_t bypass_indication_enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetEthernetFec_arg_t *arg =
        (IPHI_SetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x196;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->bypass_correction_enable = bypass_correction_enable;
    arg->bypass_indication_enable = bypass_indication_enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}    
IPHI_GetEthernetFec_rsp_t *DSP::GetEthernetFec(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetFec_arg_t *arg = (IPHI_GetEthernetFec_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x197;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetFec_rsp_t *)&rsp_;
}
 
bool DSP::SetEthernetMaxFrameLength(uint8_t channel, uint8_t direction, uint16_t max_packet_length,
                                        uint16_t max_broad_multi_length, uint16_t max_jabber_length) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetEthernetMaxFrameLength_arg_t *arg =
        (IPHI_SetEthernetMaxFrameLength_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x19B;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    arg->max_packet_length = max_packet_length;
    arg->max_broad_multi_length = max_broad_multi_length;
    arg->max_jabber_length = max_jabber_length;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}


IPHI_GetEthernetMaxFrameLength_rsp_t *DSP::GetEthernetMaxFrameLength(uint8_t channel, uint8_t direction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetMaxFrameLength_arg_t *arg = (IPHI_GetEthernetMaxFrameLength_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x19C;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0xC;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetMaxFrameLength_rsp_t *)&rsp_;
}

bool DSP::SetEthernetIdleTrafficTimer(uint8_t channel, uint16_t timer_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetEthernetIdleTrafficTimer_arg_t *arg =
        (IPHI_SetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x22E;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->timer_value = timer_value;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
IPHI_GetEthernetIdleTrafficTimer_rsp_t *DSP::GetEthernetIdleTrafficTimer(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetIdleTrafficTimer_arg_t *arg = (IPHI_GetEthernetIdleTrafficTimer_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x22F;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetIdleTrafficTimer_rsp_t *)&rsp_;
}
bool DSP::SetPcsFramePauseConfig(uint64_t frame_pause_source_address, uint64_t frame_pause_destination_address, uint8_t	frame_pause_enable,
	                                 uint8_t frame_pause_time_override_enable, uint16_t	frame_pause_time_override_value, uint8_t frame_pause_gap_override_enable,
	                                 uint8_t frame_pause_gap_override_value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetPcsFramePauseConfig_arg_t *arg =
        (IPHI_SetPcsFramePauseConfig_arg_t *)&arg_;
    arg->header.Length = 0x20;
    arg->header.Command = 0x215;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->frame_pause_source_address = frame_pause_source_address;
    arg->frame_pause_destination_address = frame_pause_destination_address;
    arg->frame_pause_enable = frame_pause_enable;
    arg->frame_pause_time_override_enable = frame_pause_time_override_enable;
    arg->frame_pause_time_override_value = frame_pause_time_override_value;
    arg->frame_pause_gap_override_enable = frame_pause_gap_override_enable;
    arg->frame_pause_gap_override_value = frame_pause_gap_override_value;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
 
IPHI_GetPcsFramePauseConfig_rsp_t *DSP::GetPcsFramePauseConfig() {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetPcsFramePauseConfig_arg_t *arg = (IPHI_GetPcsFramePauseConfig_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x216;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x1C;
    arg->header.Reserved = 0x0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetPcsFramePauseConfig_rsp_t *)&rsp_;
}

bool DSP::SetEthernetBjAmConfig(uint8_t	channel, uint8_t four_lane_pmd) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetEthernetBjAmConfig_arg_t *arg =
        (IPHI_SetEthernetBjAmConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x23D;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x4;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->four_lane_pmd = four_lane_pmd;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetEthernetBjAmConfig_rsp_t *DSP::GetEthernetBjAmConfig(uint8_t channel) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetBjAmConfig_arg_t *arg = (IPHI_GetEthernetBjAmConfig_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x23E;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetBjAmConfig_rsp_t *)&rsp_;
}
#endif  // 0

#endif  //HAS_ETHERNET
    // 6.4 Framer - Overhead Access

    // 7.1 Operation - Configuration
bool DSP::SetHostBallMap(uint8_t *hrx_mapping, uint8_t *htx_mapping) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostBallMap_arg_t *arg = (IPHI_SetHostBallMap_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x103;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->hrx_mapping[0] = hrx_mapping[0];
    arg->hrx_mapping[1] = hrx_mapping[1];
    arg->hrx_mapping[2] = hrx_mapping[2];
    arg->hrx_mapping[3] = hrx_mapping[3];
    arg->htx_mapping[0] = htx_mapping[0];
    arg->htx_mapping[1] = htx_mapping[1];
    arg->htx_mapping[2] = htx_mapping[2];
    arg->htx_mapping[3] = htx_mapping[3];
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetHostBallMap_rsp_t *DSP::GetHostBallMap(void) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostBallMap_arg_t *arg = (IPHI_GetHostBallMap_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x104;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetHostBallMap_rsp_t *)&rsp_;
}

bool DSP::SetTransceiverMode(uint8_t path, uint8_t line_fec, uint8_t pilot_symbol_separation, uint8_t line_shaping,
                                 uint8_t line_modulation, uint32_t bcd_mode, uint8_t ltx_osr, uint8_t lrx_osr, uint32_t reference_clock,
                                 uint8_t *signal_type, uint8_t *line_mapping, uint8_t host_modulation) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetTransceiverMode_arg_t *arg = (IPHI_SetTransceiverMode_arg_t *)&arg_;
    arg->header.Length = 0x20;
    arg->header.Command = 0x100;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    //  arg->path = path;
    arg->line_fec = line_fec;
    arg->pilot_symbol_separation = pilot_symbol_separation;
    arg->line_shaping = line_shaping;
    arg->line_modulation = line_modulation;
    arg->bcd_mode = bcd_mode;
    arg->ltx_osr = ltx_osr;
    arg->lrx_osr = lrx_osr;
    //  arg->reference_clock = reference_clock;
    arg->signal_type[0] = signal_type[0];
    arg->signal_type[1] = signal_type[1];
    arg->signal_type[2] = signal_type[2];
    arg->signal_type[3] = signal_type[3];
    arg->line_mapping[0] = line_mapping[0];
    arg->line_mapping[1] = line_mapping[1];
    arg->line_mapping[2] = line_mapping[2];
    arg->line_mapping[3] = line_mapping[3];
    arg->host_modulation = host_modulation;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}


bool DSP::ControlTask(uint8_t bRoutineSelect, uint8_t bAction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ControlTask_arg_t *arg = (IPHI_ControlTask_arg_t *)&arg_;
    arg->header.Length = 16;
    arg->header.Command = 0x2;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->bRoutineSelect = bRoutineSelect;
    arg->bAction = bAction;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
#ifdef HAS_DSP_DELAY      
    utils::rtos::delay(500); // DSP_DELAY
#endif    
    return true;
}

IPHI_ControlAvs_rsp_t *DSP::ControlAvs(
    uint8_t Ctrl, uint8_t Vstep, uint16_t CurrentV, uint8_t AVSAnalysisMode, uint8_t AVSRate, uint8_t Prv, IPHI_ControlAvs_rsp_t *data) {
    res_acquire(WAIT);
#ifdef DEBUG
    // utils::debug::printf("real AVSRate=%d \n", AVSRate);
#endif
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ControlAvs_arg_t *arg = (IPHI_ControlAvs_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x211;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x18;
    arg->header.Reserved = 0;
    arg->Ctrl = Ctrl;
    arg->Vstep = Vstep;
    arg->CurrentV = CurrentV;
    arg->AVSAnalysisMode = AVSAnalysisMode;
    arg->AVSRate = AVSRate;
    arg->Prv = Prv;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
    // 7.2 Operation-Alarm
IPHI_GetOtnOhpAlarms_rsp_t *DSP::GetOtnOhpAlarms(uint8_t channel, uint8_t map_level, IPHI_GetOtnOhpAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetOtnOhpAlarms_arg_t *arg = (IPHI_GetOtnOhpAlarms_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x161;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x10;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t*)data);
    res_release();
    return data;
}

IPHI_GetOtnAlarms_rsp_t *DSP::GetOtnAlarms(uint8_t channel, uint8_t direction, IPHI_GetOtnAlarms_rsp_t *data) {
    // if (!res_acquire(NOWAIT))
    //     return NULL;
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetOtnAlarms_arg_t *arg = (IPHI_GetOtnAlarms_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x15F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

IPHI_GetOtnGmpAlarms_rsp_t *DSP::GetOtnGmpAlarms(uint8_t channel, IPHI_GetOtnGmpAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetOtnGmpAlarms_arg_t *arg = (IPHI_GetOtnGmpAlarms_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x160;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xc;
    arg->header.Reserved = 0;
    arg->channel = channel;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t*)data);
    res_release();
    return data;
}

#if HAS_ETHERNET    
IPHI_GetEthernetAlarms_rsp_t *DSP::GetEthernetAlarms(uint8_t channel, uint8_t direction, IPHI_GetEthernetAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetAlarms_arg_t *arg = (IPHI_GetEthernetAlarms_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x162;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
#endif

IPHI_GetFlexOAlarms_rsp_t *DSP::GetFlexOAlarms(uint8_t channel, IPHI_GetFlexOAlarms_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetFlexOAlarms_arg_t *arg = (IPHI_GetFlexOAlarms_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x163;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 12;
    arg->header.Reserved = 0;
    arg->channel = channel;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

    // 7.3 Operation-Performance Monitors
bool DSP::SetPerformanceMonitorTriggerSource(uint8_t trigger_source) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetPerformanceMonitorTriggerSource_arg_t *argp = (IPHI_SetPerformanceMonitorTriggerSource_arg_t *)&arg_;
    argp->header.Length = 12;
    argp->header.Command = 0x16A;
    argp->header.Tag = 0;
    argp->header.MaxResponse = 4;
    argp->header.Reserved = 0;
    argp->trigger_source = trigger_source;
    api(argp->header.Length, (uint8_t *)argp);
    res_release();
    return true;
}


IPHI_GetOtnOhpPmCounters_rsp_t *DSP::GetOtnOhpPmCounters(uint8_t channel, uint8_t map_level, uint8_t layer_level, IPHI_GetOtnOhpPmCounters_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetOtnOhpPmCounters_arg_t *arg = (IPHI_GetOtnOhpPmCounters_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x168;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x18;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->map_level = map_level;
    arg->layer_level = layer_level;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t*)data);
    res_release();
    return data;
}

IPHI_GetErrorCorrectionStatistics_rsp_t *DSP::GetErrorCorrectionStatistics(uint8_t channel, uint8_t direction, IPHI_GetErrorCorrectionStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetErrorCorrectionStatistics_arg_t *arg = (IPHI_GetErrorCorrectionStatistics_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x167;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 132;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
#if HAS_ETHERNET
IPHI_GetEthernetCounters_rsp_t *DSP::GetEthernetCounters(uint8_t channel, uint8_t direction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetEthernetCounters_arg_t *arg = (IPHI_GetEthernetCounters_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x169;
    arg->header.Tag = 0x0;
    arg->header.MaxResponse = 0x8C;
    arg->header.Reserved = 0x0;
    arg->channel = channel;
    arg->direction = direction;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetEthernetCounters_rsp_t *)&rsp_;
}
#endif

    // 7.4 Operation-Optical Monitors
bool DSP::SetOpticalMonitorTriggerSource(uint8_t trigger_source, uint8_t interval) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOpticalMonitorTriggerSource_arg_t *arg = (IPHI_SetOpticalMonitorTriggerSource_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x20A;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->trigger_source = trigger_source;
    arg->interval = interval;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
#ifdef HAS_DSP_DELAY      
    utils::rtos::delay(500); // DSP_DELAY
#endif    
    return true;
}

IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *DSP::GetLineOpticalChannelMonitorsAll(IPHI_GetLineOpticalChannelMonitorsAll_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetLineOpticalChannelMonitorsAll_arg_t *arg = (IPHI_GetLineOpticalChannelMonitorsAll_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x141;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0xA8;
    arg->header.Reserved = 0;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
bool DSP::SetOpticalMonitorsConfig(uint8_t action, uint8_t lut, uint16_t *vectors) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOpticalMonitorsConfig_arg_t *arg = (IPHI_SetOpticalMonitorsConfig_arg_t *)&arg_;
    arg->header.Length = 0x4C;
    arg->header.Command = 0x219;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->action = action;
    arg->lut = lut;
    for (int i = 0; i < 32; i++)
        arg->arg_array[i] = vectors[i];
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 7.5 Operation - Firmware
IPHI_ReadFirmwareInformation_rsp_t *DSP::ReadFirmwareInformation(void) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ReadFirmwareInformation_arg_t *arg = (IPHI_ReadFirmwareInformation_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x1e1;
    arg->header.Tag = 0;
    // arg->header.MaxResponse = 0x50;
    arg->header.MaxResponse = 0x5c;
    arg->header.Reserved = 0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_ReadFirmwareInformation_rsp_t *)&rsp_;
}

bool DSP::TriggerMonitors(void) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_TriggerMonitors_arg_t *arg = (IPHI_TriggerMonitors_arg_t *)&arg_;
    arg->header.Length = 8;
    arg->header.Command = 0x16C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 7.6 Operation - Reset
bool DSP::ResetTransceiver(uint8_t path) {
    res_acquire(WAIT);
    // IPHI_SetOpticalMonitorTriggerSource_arg_t *arg =
    //     (IPHI_SetOpticalMonitorTriggerSource_arg_t *)&arg_;
    // arg->header.Length = 12;
    // arg->header.Command = 0x20A;
    // arg->header.Tag = 0;
    // arg->header.MaxResponse = 4;
    // arg->header.Reserved = 0;
    // arg->trigger_source = trigger_source;
    // arg->interval = interval;
    // api(12, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::RelinkHostEgress(uint8_t lane) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_RelinkHostEgress_arg_t *arg = (IPHI_RelinkHostEgress_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0xF6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 7.7 Operation - Temperature
IPHI_GetTemperature_rsp_t *DSP::GetTemperature(
    uint8_t sensor_id_0, uint8_t sensor_id_1, uint8_t sensor_id_2, uint8_t sensor_id_3, IPHI_GetTemperature_rsp_t *data) {
    if (!res_acquire(NOWAIT))
        return NULL;
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetTemperature_arg_t *arg = (IPHI_GetTemperature_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1e6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    arg->sensor_id_0 = sensor_id_0;
    arg->sensor_id_1 = sensor_id_1;
    arg->sensor_id_2 = sensor_id_2;
    arg->sensor_id_3 = sensor_id_3;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

    // 8.1 Test Features - Test Patterns
bool DSP::SetPcsTestPatternGeneratorConfig(
    uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetPcsTestPatternGeneratorConfig_arg_t *arg = (IPHI_SetPcsTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x17f;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->pcs_signal_type = pcs_signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetPcsTestPatternCheckerConfig(
    uint8_t channel, uint8_t direction, uint8_t pcs_signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetPcsTestPatternCheckerConfig_arg_t *arg = (IPHI_SetPcsTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x181;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->pcs_signal_type = pcs_signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
bool DSP::SetOtuServerTestPatternGeneratorConfig(uint8_t channel, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *arg = (IPHI_SetOtuServerTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17A;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->signal_type = signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetOtuServerTestPatternCheckerConfig(uint8_t channel, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *arg = (IPHI_SetOtuServerTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17C;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->signal_type = signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
bool DSP::SetCoreCfecTestPatternCheckerConfig(uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *arg = (IPHI_SetCoreCfecTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x18b;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_type = signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetCoreCfecTestPatternGeneratorConfig(uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *arg = (IPHI_SetCoreCfecTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x189;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_type = signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetOtuClientTestPatternGeneratorConfig(
    uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t keep_incoming_fs, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *arg = (IPHI_SetOtuClientTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x176;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->signal_type = signal_type;
    arg->keep_incoming_fs = keep_incoming_fs;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetOtuClientTestPatternCheckerConfig(
    uint8_t channel, uint8_t direction, uint8_t signal_type, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *arg = (IPHI_SetOtuClientTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x178;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    arg->signal_type = signal_type;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetHostUnframedTestPatternGeneratorConfig(
    uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *arg =
        (IPHI_SetHostUnframedTestPatternGeneratorConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x16D;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->prbs_type_1 = prbs_type_1;
    arg->prbs_type_2 = prbs_type_2;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

bool DSP::SetHostUnframedTestPatternCheckerConfig(
    uint8_t dual, uint8_t prbs_type_1, uint8_t prbs_type_2, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *arg = (IPHI_SetHostUnframedTestPatternCheckerConfig_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x16F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->dual = dual;
    arg->prbs_type_1 = prbs_type_1;
    arg->prbs_type_2 = prbs_type_2;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *DSP::GetHostUnframedTestPatternCheckerStatistics(
    uint8_t lane, IPHI_GetHostUnframedTestPatternCheckerStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *arg =
        (IPHI_GetHostUnframedTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x175;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x14;
    arg->header.Reserved = 0;
    arg->lane = lane;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *DSP::GetOtuTestPatternCheckerStatistics(
    uint8_t channel, uint8_t direction, IPHI_GetOtuTestPatternCheckerStatistics_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetOtuTestPatternCheckerStatistics_arg_t *arg = (IPHI_GetOtuTestPatternCheckerStatistics_arg_t *)&arg_;
    arg->header.Length = 12;
    arg->header.Command = 0x17E;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 68;
    arg->header.Reserved = 0;
    arg->channel = channel;
    arg->direction = direction;
    api1(arg->header.Length, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}
    // 8.2 Test Features - Internal Loopbacks
bool DSP::SetLoopbackMode(uint8_t lpbk_mode, uint8_t channel, uint8_t enable) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetLoopbackMode_arg_t *arg = (IPHI_SetLoopbackMode_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x105;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->lpbk_mode = lpbk_mode;
    arg->channel = channel;
    arg->enable = enable;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

    // 8.3 Test Features - Internal Data Capture

bool DSP::RunDiagnosticUnitCapture(uint8_t signal_source) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_RunDiagnosticUnitCapture_arg_t *arg = (IPHI_RunDiagnosticUnitCapture_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1d9;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->signal_source = signal_source;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetDiagnosticUnitCaptureData_rsp_t *DSP::GetDiagnosticUnitCaptureData() {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetDiagnosticUnitCaptureData_arg_t *arg = (IPHI_GetDiagnosticUnitCaptureData_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x1DA;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x188;
    arg->header.Reserved = 0;
    api_sub(arg->header.Length, (uint8_t *)arg, (uint8_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]));
    res_release();
    return (IPHI_GetDiagnosticUnitCaptureData_rsp_t *)(&sys_ddbg._regs[app::debug::DDB::DDB_SIZE - 0x100]);
}

    // 8.4 Test Features - GPIO
bool DSP::SetGpio(uint8_t gpio_id, uint8_t gpio_direction, uint8_t gpio_status) { 
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetGpio_arg_t *arg = (IPHI_SetGpio_arg_t *)&arg_;
    arg->header.Length = 0xC;
    arg->header.Command = 0x1DB;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->gpio_id = gpio_id;
    arg->gpio_direction = gpio_direction;
    arg->gpio_status = gpio_status;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}

bool DSP::SetGpioMap(uint32_t register_addr, uint8_t gpio_id, uint8_t bit_number, uint8_t gpio_direction) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetGpioMap_arg_t *arg = (IPHI_SetGpioMap_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1DD;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->register_addr = register_addr;
    arg->gpio_id = gpio_id;
    arg->bit_number = bit_number;
    arg->gpio_direction = gpio_direction;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;                                                                                                                      
}
    // 8.5 Test Features - Register R/W
IPHI_ReadRegister_rsp_t *DSP::ReadRegister(uint32_t address, IPHI_ReadRegister_rsp_t *data) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ReadRegister_arg_t *arg = (IPHI_ReadRegister_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x1e4;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    arg->address = address;
    // api(arg->header.Length, (uint8_t *)arg);
    // res_release();
    // return (IPHI_ReadRegister_rsp_t *)&rsp_;

    api1(0xc, (uint8_t *)arg, (uint8_t *)data);
    res_release();
    return data;
}

bool DSP::WriteRegister(uint32_t address, uint32_t value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_WriteRegister_arg_t *arg = (IPHI_WriteRegister_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1e3;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 8;
    arg->header.Reserved = 0;
    arg->address = address;
    arg->value = value;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}
uint32_t DSP::read_register(uint32_t address) {
    IPHI_ReadRegister_rsp_t _tmp;    
    IPHI_ReadRegister_rsp_t *rsp = ReadRegister(address, &_tmp);
    return rsp->value;
}

void DSP::write_bit_field(uint32_t address, uint32_t mask, uint32_t value) {
    uint32_t read = read_register(address);
    read &= ~mask;
    read |= (value & mask);
    WriteRegister(address, value);
}

void DSP::register_bit_write(uint32_t addrs, uint8_t bit_end, uint8_t bit_init, uint32_t data) {
    uint32_t read = read_register(addrs);
    uint32_t mask = app::msa::MSA::get_mask(bit_end, bit_init);
    read &= ~mask;
    read |= (data << bit_init) & mask;
    WriteRegister(addrs, read);
}
    // 8.6 Test Features - Miscelaneous
IPHI_ExceptionBacktrace_rsp_t *DSP::ExceptionBacktrace(uint8_t processorId) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_ExceptionBacktrace_arg_t *arg = (IPHI_ExceptionBacktrace_arg_t *)&arg_;
    arg->header.Length = 0xc;
    arg->header.Command = 0x6;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x88;
    arg->header.Reserved = 0;
    arg->processorId = processorId;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_ExceptionBacktrace_rsp_t *)&rsp_;
}

bool DSP::SetOverrideDefaultConfig(uint8_t param_index, uint32_t value) {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_SetOverrideDefaultConfig_arg_t *arg =
        (IPHI_SetOverrideDefaultConfig_arg_t *)&arg_;
    arg->header.Length = 0x10;
    arg->header.Command = 0x1EE;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 4;
    arg->header.Reserved = 0;
    arg->param_index = param_index;
    arg->value = value;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return true;
}

IPHI_GetDisruptionTime_rsp_t *DSP::GetDisruptionTime() {
    res_acquire(WAIT);
    memset(&arg_, 0, sizeof(CanopusApi_arg_t));
    IPHI_GetDisruptionTime_arg_t *arg = (IPHI_GetDisruptionTime_arg_t *)&arg_;
    arg->header.Length = 0x8;
    arg->header.Command = 0x23F;
    arg->header.Tag = 0;
    arg->header.MaxResponse = 0x8;
    arg->header.Reserved = 0;
    api(arg->header.Length, (uint8_t *)arg);
    res_release();
    return (IPHI_GetDisruptionTime_rsp_t *)&rsp_;
}

////**************** Canopus offical APIs ***************////





} // namespace dsp
} // namespace ec