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
#include <cassert>
#include <cmath>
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
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"
#include "app_wdt.h"

#if defined(MCU_MAIN) 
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
#include "bd_s25fl064.h"
#include "bd_ltc3884.h"
#include "mcu_mdio.h"
#include "util_log.h"
#include "util_apc.h"
#include "util_trace_tone.h"
#elif defined(MCU_ABC)
#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
#include "util_abc.h"
#include "util_abc_dma.h"
#endif

#ifdef DEBUG_RTOS
#include <debugio.h>
#endif

namespace app {
namespace debug {

static bool global_ddb_put_flag = false;
static uint16_t global_ddb_put_val = 0;

uint16_t DDB::_regs[DDB::DDB_SIZE];

DDB::DDB()
    : utils::ActiveObject{"DDB", osPriorityHigh, DDB_STACKSIZE} {
    initialize();
}

void DDB::initialize() {
    _regs[0] = DDB_STATUS_IDLE << 8 | DDB_IDLE_MESSAGE_READY_FOR_HOST_CMD;
}

void DDB::spin() {
    uint64_t epoch = epoch = ::sys_hrc.current();
    uint64_t span;
    uint16_t val;
    while (true) {
        _breath_ticks ++;
        if (global_ddb_put_flag) {
            val = global_ddb_put_val;
            global_ddb_put_flag = false;
            sys_ddbg.cmdDecode(val);
#if HAS_IMC_PIN && defined(MCU_ABC)
            mcu::gpio::set_imc_idle();
#endif
        } else {
#if defined(MCU_MAIN)
            utils::rtos::delay(1);
#elif defined(MCU_ABC)
//#ifdef DEBUG_RTOS
//            print_RtosTask_status();
//            utils::rtos::delay(1000);
//#endif
             vTaskDelay(1);     // osDelay() return osErrorISR
#endif
        
        }
    }
}

bool DDB::within(uint16_t addr) {
    return (addr >= DDB_BASEADDR) && (addr < DDB_BASEADDR + DDB_SIZE);
}

void DDB::write(uint16_t addr, uint16_t val) {
    if (DDB_BASEADDR != addr) {
        _regs[addr - DDB_BASEADDR] = val;
    } else {
        if ((val >> 8) <= 3) { // command id should not equal ddb status, DDB_CMD_CODE: 0x0exx 0x0fxx
            return;
        }
#if HAS_IMC_PIN && defined(MCU_ABC)
        mcu::gpio::set_imc_busy();
#endif
        _regs[0] = DDB_STATUS_CMD_IN_PROGRESS << 8 | DDB_CIP_MESSAGE_CMD_EXEC; //  0x0203;
        global_ddb_put_val = val;
        global_ddb_put_flag = true; 
    }
}

uint16_t DDB::read(uint16_t addr) {
    uint16_t val = _regs[addr - DDB_BASEADDR];
#if HAS_IMC_PIN && defined(MCU_ABC)
    //imc-abc don't change 0x9c00 val
#else
    if (DDB_BASEADDR == addr) {
        uint8_t ddb_status = _regs[0] >> 8;
        if (ddb_status == DDB_STATUS_CMD_COMPLETED_SUCCEED || ddb_status == DDB_STATUS_CMD_FAILED) {
            _regs[0] = DDB_STATUS_IDLE << 8 | DDB_IDLE_MESSAGE_READY_FOR_HOST_CMD; // 0x0001
        }
    }
#endif 
    return val;
}

void DDB::swap_big_endian_to_little(uint16_t addr, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        _regs[addr + i] = ((_regs[addr + i] & 0xff) << 8) | (_regs[addr + i] >> 8);
    }
}

void DDB::crc_insert() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = _regs[1];
    if(len > DDB_CRC_MAX_LEN) return;
    if(len == 0) {
        crc_accum = DDB_LEN0_CRC_VAL;  
    } else {
        crc_accum = Crc32_16bit(crc_accum, &(_regs[2]), len); //calc origin little-endian crc
    }
    _regs[2 + len] =  crc_accum & 0xffff;
    _regs[2 + len + 1] =  crc_accum  >> 16;   
}

bool DDB::crc_check() {
    uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    uint16_t len = _regs[1];
    if (len > DDB_CRC_MAX_LEN) return false;
    if (len == 0){
        crc_accum = DDB_LEN0_CRC_VAL;
    } else {
        crc_accum = Crc32_16bit(crc_accum, &(_regs[2]), len);
    } 
    if(_regs[2 + len] == (crc_accum & 0xffff) && _regs[2 + len + 1] == (crc_accum  >> 16) ) {
        return true;
    } else {
        return false;
    }     
}

void DDB::cmdDecode(uint16_t val) {
    // if (CRC_EN) {
    //     uint16_t len = _regs[1] + 2;
    //     uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
    //     for (int i = 0; i < len; i++) {
    //         crc_accum = Crc32_16bit(crc_accum, _regs, len);
    //     }
    //     if (((crc_accum & 0xFFFF) == _regs[len - 1]) && ((crc_accum >> 16) == _regs[len - 2])) { // CRC consistence
    //         crcConsist = true;
    //     } else {
    //         crcConsist = false;
    //     }
    // }
#if defined(MCU_MAIN)
    if (val >> 15 & 1) { // bit15: FORWARD_FLAG, forward ddb command to slave
        if (imc_master.forward_to_slave(val & 0x7fff)) {
            _regs[0] = DDB_STATUS_CMD_COMPLETED_SUCCEED << 8 | DDB_CCS_MESSAGE_NO_SPECIFIC_MSG;
        } else {
            _regs[0] = DDB_STATUS_CMD_FAILED << 8 | DDB_CF_MESSAGE_CMD_EXEC_ERR;
        }
        return;
    }
#endif
    // if (crcConsist) {
    // _regs[0] = ((uint8_t)DDB_STATUS::CMD_IN_PROGRESS << 8) | ((uint8_t)DDB_CIP_MESSAGE::CMD_EXEC);
#if HAS_IMC_CRC && defined(MCU_ABC)
    if(crc_check()) {
#endif
        int ret = 0;
        switch ((DDB_CMD_CODE)val) {
        case DDB_CMD_CODE::I2C2:
            ret = i2c2();
            break;
        case DDB_CMD_CODE::UART:
            ret = uart();
            break;
        case DDB_CMD_CODE::SPI:
            ret = spi();
            break;
        case DDB_CMD_CODE::IMC:
            ret = imc();
            break;
        case DDB_CMD_CODE::VERSION:
            ret = ver();
            break;
        case DDB_CMD_CODE::DIN:
            ret = din();
            break;
        case DDB_CMD_CODE::DOUT:
            ret = dout();
            break;
        case DDB_CMD_CODE::AIN:
            ret = ain();
            break;
        case DDB_CMD_CODE::AOUT:
            ret = aout();
            break;
        case DDB_CMD_CODE::FLASH:
            ret = flash();
            break;
        case DDB_CMD_CODE::DSP:
            ret = dsp();
            break;
        case DDB_CMD_CODE::ABC:
            ret = abc(val);
            break;
        case DDB_CMD_CODE::LASER:
            ret = laser();
            break;
        case DDB_CMD_CODE::APC:
            ret = apc_x();
            break;
    #if defined(MCU_MAIN) && TRACE_TONE_EN
        case DDB_CMD_CODE::TRACE_TONE:
            ret = trace_tone_x();
            break;
    #endif
        case DDB_CMD_CODE::CDM:
            ret = cdm(val);
            break;
        case DDB_CMD_CODE::LTC:
            ret = ltc();
            break;
    #if HAS_WDT_BREATH
        case DDB_CMD_CODE::WDT:
            ret = wdt(val);
            break;
    #endif
    #if defined(MCU_ABC)
        case DDB_CMD_CODE::UPGRADE:
            ret = upgrade();
            break;
        case DDB_CMD_CODE::ABC_MCU:
            ret = abc_mcu();
            break;
    #endif
        default:    //CMD_CODE_ERR
            ret = -1;
            break;
        }

        if (ret > 0) { // CMD_EXEC_ERR
            _regs[0] = DDB_STATUS_CMD_FAILED << 8 | DDB_CF_MESSAGE_CMD_EXEC_ERR;
        } else if (ret < 0) {   //CMD_CODE_ERR
            _regs[0] = DDB_STATUS_CMD_FAILED << 8 | DDB_CF_MESSAGE_UNKNOWN_CMD;
        } else { // DDB_CMD_DECODE_OK
            _regs[0] = DDB_STATUS_CMD_COMPLETED_SUCCEED << 8 | DDB_CCS_MESSAGE_NO_SPECIFIC_MSG;
#if HAS_IMC_CRC && defined(MCU_ABC)
            crc_insert();
#endif
        }
#if HAS_IMC_CRC && defined(MCU_ABC)
    } 
    // else {
    //     memset(_regs, 0 ,sizeof(_regs)); // clear ddb buff, so main-mcu crc_check error, then retry imc-cmd
    // }
    // } else {
    //     _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) | ((uint8_t)DDB_CF_MESSAGE::CRC_ERR);
    // }
#endif
}

#if defined(MCU_MAIN)
int DDB::i2c2() {
    utils::debug::printf("i2c2.\n");
    int subcode = _regs[2];
    uint8_t buf[16];
    if (0x01 /* Tx */ == subcode) {
        size_t len = _regs[1] - 2;
        uint16_t addr = _regs[3];
        for (int i = 0; i < len; i++)
            buf[i] = (uint8_t)_regs[4 + i];
        i2cm2.tx(addr, buf, len);
    } else if (0x02 /* Rx */ == subcode) {
        assert(_regs[1] == 3);
        uint16_t addr = _regs[3];
        size_t len = _regs[4];
        assert(len <= 16);
        i2cm2.rx(addr, buf, len);
        for (int i = 0; i < len; i++)
            _regs[2 + i] = buf[i];
        _regs[1] = len;
    } else if (0x03 /* RRx */ == subcode) {
        assert(_regs[1] == 4);
        uint16_t addr = _regs[3];
        uint8_t reg = _regs[4];
        size_t len = _regs[5];
        assert(len <= 16);
        i2cm2.rrx(addr, reg, buf, len);
        for (int i = 0; i < len; i++)
            _regs[2 + i] = buf[i];
        _regs[1] = len;
    } else {
    }
    _regs[1] = 0;
    return 0;
}
#elif defined(MCU_ABC) 
int DDB::i2c2() {
    _regs[1] = 0;
    return 0;
}
#endif
 
#if defined(MCU_MAIN)
int DDB::uart() {
    utils::debug::printf("uart.\n");
    int subcode = _regs[2];
    uint8_t buf[128];    
    if (0x01 /* Tx */ == subcode) {
        size_t len = _regs[1] - 1;
        for (int i = 0; i < len; i++) {
            buf[i] = (uint8_t)_regs[3 + i];
        }
        uart1.write(buf, len);
        _regs[1] = 0;
    } else if (0x02 /* Rx */ == subcode) {
        size_t len = _regs[3];
        bool ret = uart1.read(buf, len);
        for (int i = 0; i < len; i++) {
            _regs[2 + i] = buf[i];
        }
        _regs[1] = len;
    } else if (0x03 /* Rx */ == subcode) { // trx
        size_t send_len = _regs[1] - 2;
        size_t recv_len = _regs[3];
        for (int i = 0; i < send_len; i++) {
            buf[i] = (uint8_t)_regs[4 + i];
        }
        uart1.write(buf, send_len);
        bool ret = uart1.read(buf, recv_len);
        for (int i = 0; i < recv_len; i++) {
            _regs[2 + i] = buf[i];
        }
        _regs[1] = recv_len;
    }
    return 0;
}
#elif defined(MCU_ABC) 
int DDB::uart() {
    _regs[1] = 0;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::spi() {
    utils::debug::printf("SPI.\n");
    int subcode = _regs[2];
    uint8_t buf[16];
    uint8_t rx_buf[16];
    int port = _regs[3];
    mcu::spi::SPI_BasicMaster *spi;
    // mcu::spi::SPI_NoIsrMaster spi0(pADI_SPI0);
    // mcu::spi::SPI_NoIsrMaster spi1(pADI_SPI1);
    if (0 == port)
        spi = &spim0;
    else
        spi = &spim2;

    if (0x01 /* Tx */ == subcode) {
        size_t len = _regs[1] - 2;
        for (int i = 0; i < len; i++)
            buf[i] = (uint8_t)_regs[4 + i];
        spi->tx(buf, len);
    } else if (0x02 /* Rx */ == subcode) {
        assert(_regs[1] == 3);
        size_t len = _regs[4];
        assert(len <= 16);
        spi->rx(buf, len);
        for (int i = 0; i < len; i++)
            _regs[2 + i] = buf[i];
        _regs[1] = len;
    } else if (0x03 /* TRx */ == subcode) {
        size_t len = _regs[1] - 2;
        assert(len <= 16);
        for (int i = 0; i < len; i++)
            buf[i] = (uint8_t)_regs[4 + i];
        spi->xic(buf, rx_buf, len);
        for (int i = 0; i < len; i++)
            _regs[2 + i] = rx_buf[i];
        _regs[1] = len;
    } else if (0x04 /* Configure */ == subcode) {
        if (3 == _regs[1]) {
            spi->configure(_regs[4]);
            _regs[1] = 0;
        } else {
            _regs[2] = spi->configure();
            _regs[1] = 1;
        }
    } else if (0x05 /* Status */ == subcode) {
        _regs[2] = spi->status();
        _regs[1] = 1;
    // } else if (0x06 /* ad5592 regr */ == subcode) {

    } else {
    }
    _regs[1] = 0;
    return 0;
}
#elif defined(MCU_ABC) 
int DDB::spi() {
    // utils::debug::printf("SPI.\n");
    _regs[1] = 0;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::imc() {
    // utils::debug::printf("IMC.\n");
    imc_master.mutex_acquire();
    int subcode = _regs[2];
    if (0x01 /* REGW */ == subcode) {
        assert(_regs[1] == 3);
        uint16_t addr = _regs[3];
        uint16_t val = _regs[4];
        imc_master.regw(addr, val);
        _regs[1] = 0;
    } else if (0x02 /* REGR */ == subcode) {
        assert(_regs[1] == 2);
        uint16_t addr = _regs[3];
        _regs[2] = imc_master.regr(addr);
        _regs[1] = 1;
    } else if (0x03 /* REGW_DLD */ == subcode) {
        uint16_t addr = _regs[3];
        size_t len = _regs[1] - 2;
        imc_master.regw_dld(addr, (uint8_t *)&_regs[4], len * 2);
        _regs[1] = 0;
    } else if (0x04 /* REGR_DLD */ == subcode) {
        uint16_t addr = _regs[3];
        size_t len = _regs[4];
        imc_master.regr_dld(addr, (uint8_t *)&_regs[2], len);
        _regs[1] = ((len + 1) / 2);
    }
    imc_master.mutex_release();
    return 0;
}

#elif defined(MCU_ABC) 
int DDB::imc() {
    // utils::debug::printf("IMC.\n");
    return 0;
}
#endif

int DDB::ver() {
    // utils::debug::printf("main mcu version.\n");
    _regs[2] = utils::version::Active_exists() ? 0x1 : 0x0;
    _regs[3] = utils::version::Inactive_exists() ? 0x1 : 0x0;
    _regs[4] = utils::version::Active_version() >> 16;
    _regs[5] = utils::version::Active_version() & 0xffff;
    _regs[6] = utils::version::Inactive_version() >> 16;
    _regs[7] = utils::version::Inactive_version() & 0xffff;
    _regs[1] = 6;
    return 0;
}

int DDB::din() {
    // utils::debug::printf("din.\n");
    int id = _regs[2];
    vio::DIO dio(static_cast<vio::DIO::ID>(id));
    if (id >= (int)app::vio::DIO::ID::ID_MAX) {
        _regs[1] = 0;
        return -1;
    }
    _regs[3] = (uint16_t)dio.state();
    _regs[1] = 2;
    return 0;
}

int DDB::dout() {
    // utils::debug::printf("dout.\n");
    int id = _regs[2];
    vio::DIO dio(static_cast<vio::DIO::ID>(id));
    if (id >= (int)app::vio::DIO::ID::ID_MAX) {
        _regs[1] = 0;
        return -1;
    }
    app::vio::DIO::State sta;
    if (_regs[3])
        sta = app::vio::DIO::State::HIGH;
    else
        sta = app::vio::DIO::State::LOW;
    dio.state(sta);
    _regs[1] = 0;
    return 0;

}

int DDB::ain() {
    // utils::debug::printf("ain.\n");
    int id = _regs[2];
    if (id >= (int)app::vio::AIN::ID::ID_MAX) {
        _regs[1] = 0;
        return -1;
    }
    app::vio::AIN ain(static_cast<app::vio::AIN::ID>(id));
    _regs[3] = ain.dval();
#if defined(MCU_MAIN)
    float aval = ain.aval();
#elif defined(MCU_ABC)
    float aval = ain.aval_raw();
#endif
    memcpy(&_regs[4], &aval, sizeof(aval));
    _regs[1] = 4;
    return 0;
}

int DDB::aout() {
    // utils::debug::printf("aout.\n");
    int id = _regs[2];
    if (id >= (int)app::vio::AOUT::ID::ID_MAX) {
        _regs[1] = 0;
        return -1;
    }
    app::vio::AOUT aout(static_cast<app::vio::AOUT::ID>(id));
    if (1 /* READ */ == _regs[1]) {
        uint16_t dval;
        float aval;
#if defined(MCU_MAIN)
        aout.vals(dval, aval);
#elif defined(MCU_ABC)
        aout.vals_raw(dval, aval);
#endif
        _regs[3] = dval;
        memcpy(&_regs[4], &aval, sizeof(aval));
        _regs[1] = 4;
    } else if (2 /* DIGITAL WRITE */ == _regs[1]) {
        uint16_t v = _regs[3];
        aout.dval(v);
        _regs[1] = 0;
    } else if (3 /* ANALOG WRITE */ == _regs[1]) {
        float v;
        memcpy(&v, &_regs[3], 4);
#if defined(MCU_MAIN)
        aout.aval(v);
#elif defined(MCU_ABC)
        aout.aval_raw(v);
#endif
        _regs[1] = 0;
    } else {
        _regs[1] = 0;
        return -1;
    }
    return 0;
}


#if defined(MCU_MAIN)
int DDB::flash() {
    // utils::debug::printf("flash.\n");
    switch (_regs[2]) {
    case 0x01 /* id */: {
        uint8_t id[4];
        s25fl064.id(id);
        for (int i = 0; i < 4; i++) {
            _regs[2 + i] = id[i];
        }
        _regs[1] = 4;
    } break;
    case 0x02 /* erase_sector */: {
        s25fl064.erase_sector(_regs[3]);
        _regs[1] = 0;
    } break;
    case 0x03 /* page read */: {
        uint32_t addr = _regs[3];
        size_t len = _regs[4];
        s25fl064.hsread(addr << 8, (uint8_t *)&_regs[2], len);
        _regs[1] = ((len + 1) / 2);
    } break;
    case 0x04 /* page program */: {
        uint32_t addr = _regs[3];
        size_t len = _regs[1] - 2;
        s25fl064.program(addr << 8, (uint8_t *)&_regs[4], len * 2);
        _regs[1] = 0;
    } break;
    case 0x05 /* status */: {
        _regs[2] = s25fl064.status();
        _regs[1] = 1;
    } break;
    case 0x06 /* command */: {
        size_t len = _regs[3];
        size_t rlen = _regs[4];
        s25fl064.trx((uint8_t *)&_regs[5], len, (uint8_t *)&_regs[2], rlen);
        _regs[1] = rlen / 2;
        for (int i = 0; i < _regs[1]; i++) {
            _regs[2 + i] = __builtin_bswap16(_regs[2 + i]);
        }
    } break;
#if 0
    case 0x07 /* erase dsp area */: { // 256 sectors, 4k bytes per sector
        int j = 0;
        for (int i = 0; i < 256; i++) {
            s25fl064.erase_sector(i);
            j++;
        }
    } break;

    case 0x08 /* write dsp area*/: { // one time per page , per page 256
                                     // bytes
        //_regs[3] current page number start from 0, _regs[4:131] 128words,
        //256 bytes data, _regs[132:133] CRC
        uint16_t pageNum = _regs[3];
        uint32_t CRC32_value_check = 0xFFFFFFFF;
        uint8_t buf[256] = {0};
        uint8_t rbuf[256] = {0};
        uint16_t times = 0;
        for (int i = 0; i < 128; i++) {
            buf[2 * i] = _regs[i + 4] >> 8;
            buf[2 * i + 1] = _regs[i + 4] & 0xFF;
        }

        s25fl064.program(pageNum * 256, buf, 256);
        s25fl064.hsread(pageNum * 256, rbuf, 256);
        if (0 != memcmp(buf, rbuf, 256)) {
            times++;
            return 1;
        }
        CRC32_value_check = Crc32(CRC32_value_check, buf, 256);
        // // utils::debug::printf("regs %s :")
        uint32_t frameCrc = (_regs[132] << 16) | _regs[133];
        if (CRC32_value_check != frameCrc) {
            times++;
            return 2;
        }

    } break;
#endif
    case 0x09 /* byte read */: {
        uint32_t addr = (_regs[3]<<16) | _regs[4];
        size_t len = _regs[5];
        s25fl064.hsread(addr, (uint8_t *)&_regs[2], len);
        _regs[1] = ((len + 1) / 2);
    } break;
    case 0x0a /*new_cfg table download flag setting*/: {
        if(1==_regs[1]) /*flag set*/ {
            uint8_t success = bd::flash::S25FL064::CFG_DLD_FLAG_VAL;
            // s25fl064.program(bd::flash::S25FL064::CFG_FLAGS_ADDR + bd::flash::S25FL064::CFG_DLD_FLAG, &success, 1);
            s25fl064.sector_flags_write(    bd::flash::S25FL064::CFG_DLD_FLAG,
                                            &success,
                                            1,
                                            bd::flash::S25FL064::CFG_FLAGS_ADDR,
                                            bd::flash::S25FL064::CFG_FLAG_NUM);
        } else if (2 ==_regs[1]) /*flag write*/  {
            uint8_t flag = _regs[2] &0xff;
            // s25fl064.program(bd::flash::S25FL064::CFG_FLAGS_ADDR + bd::flash::S25FL064::CFG_DLD_FLAG, &success, 1);
            s25fl064.sector_flags_write(    bd::flash::S25FL064::CFG_DLD_FLAG,
                                            &flag,
                                            1,
                                            bd::flash::S25FL064::CFG_FLAGS_ADDR,
                                            bd::flash::S25FL064::CFG_FLAG_NUM);
        }
        _regs[1] = 0;
    } break;

    case 0x0b /*nvr table crc cal, download flag setting */: {
        if(1==_regs[1]) /*flag set*/ {
            if (s25fl064.check_nvr_crc()) {
                uint8_t success = bd::flash::S25FL064::NVR_DLD_FLAG_VAL;
                // s25fl064.program(   bd::flash::S25FL064::NVR_FLAGS_ADDR + bd::flash::S25FL064::NVR_DLD_FLAG,
                //                     &success, 1);
                s25fl064.sector_flags_write(    bd::flash::S25FL064::NVR_DLD_FLAG,
                                                &success,
                                                1,
                                                bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                                bd::flash::S25FL064::NVR_FLAG_NUM);
            }
        } else if(4 ==_regs[1]) /*flag and crc write*/  {

            uint32_t crc32 = _regs[4] | (_regs[5] << 16);
            uint8_t flag;
            s25fl064.sector_flags_write(bd::flash::S25FL064::NVR_DATA_CRC,
                                        (uint8_t*)&crc32,
                                        4,
                                        bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                        bd::flash::S25FL064::NVR_FLAG_NUM);

            if((uint8_t)(_regs[3] & 0xff) == bd::flash::S25FL064::NVR_DLD_FLAG_VAL) {
                flag = s25fl064.check_nvr_crc()? bd::flash::S25FL064::NVR_DLD_FLAG_VAL : 0xff;
            } else {
                flag = (uint8_t)(_regs[3] & 0xff);
            }
            s25fl064.sector_flags_write(    bd::flash::S25FL064::NVR_DLD_FLAG,
                                            &flag,
                                            1,
                                            bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                            bd::flash::S25FL064::NVR_FLAG_NUM);
        }
        
        _regs[1] = 0;
    } break;
    case 0x0c /*user nvr table crc cal, download flag setting */: {
        if(1==_regs[1]) /*flag set*/ {
            uint8_t success = bd::flash::S25FL064::USERNVR_DLD_FLAG_VAL;

            s25fl064.sector_flags_write(    bd::flash::S25FL064::USERNVR_DLD_FLAG,
                                            &success,
                                            1,
                                            bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                            bd::flash::S25FL064::NVR_FLAG_NUM);
        } else if(4 ==_regs[1]) /*flag and crc write*/  {
            uint16_t len_data = _regs[4];
            uint16_t crc16 = _regs[5];
            uint8_t flag;
            s25fl064.sector_flags_write(bd::flash::S25FL064::USERNVR_DATA_CRC,
                                        (uint8_t *)(&crc16),
                                        2,
                                        bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                        bd::flash::S25FL064::NVR_FLAG_NUM);

            s25fl064.sector_flags_write(bd::flash::S25FL064::USERNVR_DATA_LEN,
                                        (uint8_t *)(&len_data),
                                        2,
                                        bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                        bd::flash::S25FL064::NVR_FLAG_NUM);
            if((uint8_t)(_regs[3] & 0xff) == bd::flash::S25FL064::USERNVR_DLD_FLAG_VAL) {
                flag = s25fl064.check_usernvr_crc(len_data)? bd::flash::S25FL064::USERNVR_DLD_FLAG_VAL : 0xff;
            } else {
                flag = (uint8_t)(_regs[3] & 0xff);
            }
            s25fl064.sector_flags_write(    bd::flash::S25FL064::USERNVR_DLD_FLAG,
                                            &flag,
                                            1,
                                            bd::flash::S25FL064::NVR_FLAGS_ADDR,
                                            bd::flash::S25FL064::NVR_FLAG_NUM);
        }
        _regs[1] = 0;
    } break;

    case 0x0d /* check_dsp_crc */: {
        uint32_t len, crc_in_header, revision;
        app::msa::init_9027_902A(); //refresh dsp_version regs
        app::msa::init_D817();  //dsp encryption type
        // app::msa::init_902B();   //DDB upgrade dsp do not change dsp running image
        uint8_t image = _regs[3];
        uint32_t start_addr = image == 0 ? bd::flash::S25FL064::DSP_FW_START_ADDR : bd::flash::S25FL064::DSP_FW_START_ADDR_2ND;
        s25fl064.read(start_addr, (uint8_t *)&len, 4);
        s25fl064.read(start_addr + 4, (uint8_t *)&crc_in_header, 4);
        s25fl064.read(start_addr + 8, (uint8_t *)&revision, 4);

        uint32_t crcAccum;
        crcAccum = len == 0xffffffff ? 0x5a5a5a5a : s25fl064.crc32(start_addr + 0x100, len);
        _regs[1] = 5;
        _regs[2] = crc_in_header == crcAccum ? 1 : 0; // 1: crc ok, 0:error
        uint16_t b[2];
        memcpy(b, &crc_in_header, 4);
        _regs[3] = b[0];
        _regs[4] = b[1];
        memcpy(b, &crcAccum, 4);
        _regs[5] = b[0];
        _regs[6] = b[1];
    } break;
    #if 0 //moved to cdb 0xac00
    case 0x0e /* read Event Log */: {
        if(3==_regs[1]) {
            uint16_t index_offset = _regs[3];
            uint16_t log_count = _regs[4];
            uint16_t remain_count = 0;
            uint16_t count = logger.export_log(  (uint8_t *)(&sys_ddbg._regs[3]), 2*(512-3), index_offset, log_count, &remain_count);
            _regs[2] = remain_count;
            _regs[1] = count *10 + 1;
        }        
    } break;
    #endif
        /*    
    case 0x0e: { // program with crc
        if (1) {
            uint16_t len = _regs[1] + 2;
            uint16_t reg = 0x0F06;
            uint32_t crc_accum = 0xFFFFFFFF;
            crc_accum = Crc32_16bit(crc_accum, &reg, 1);
            crc_accum = Crc32_16bit(crc_accum, &_regs[1] , len -1);
            if (((crc_accum & 0xFFFF) == _regs[len + 1]) && ((crc_accum >> 16) == _regs[len])) { // CRC consistence
                crcConsist = true;
                // utils::debug::printf("crc ok....\n");
            } else {
                crcConsist = false;
                _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) | ((uint8_t)DDB_CF_MESSAGE::CRC_ERR);
                _regs[1] = 0;
                // utils::debug::printf("invalid crc crc_accum=%x, hi_crc = %x, low_crc = %x.\n", crc_accum, _regs[len + 1], _regs[len]);
                return 0;
            }
        }
        uint32_t addr = _regs[3];
        size_t len = _regs[1] - 2;
        s25fl064.program(addr << 8, (uint8_t *)&_regs[4], len * 2);
        _regs[1] = 0;
    } break;
*/
    case 0x0f /* record_vga_calib_log */: {
        if(4==_regs[1]) {   
            uint16_t status = _regs[3];
            uint16_t vga_type = _regs[4];
            uint16_t dsp_mode = _regs[5];
            s25fl064.record_vga_calib_log(status, vga_type, dsp_mode);
            _regs[1] = 0;
        }        
    } break;

    case 0x10 /* MCU Flash Erase */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        mcu_flash.page_erase(addr);
        _regs[1] = 0;
    } break;
    case 0x11 /* MCU Flash Program */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        auto len = _regs[1] - 3;
        mcu_flash.write_words_flow(addr, &_regs[5], len);
        _regs[1] = 0;
    } break;
    case 0x12 /* MCU Flash Copy */: {
        mcu_flash.copy_image();
        _regs[1] = 0;
    } break;
    case 0x13 /* MCU Flash Read mem_read */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        auto len = _regs[5];
        for (auto i = 0; i < len; i++)
            _regs[2 + i] = *(uint16_t *)(addr + 2 * i);
        _regs[1] = len;
    } break;
    case 0x14 /* MCU Software Reset */: {
        NVIC_SystemReset();
    } break;
    case 0x15 /* MCU CRC32 checksum */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        uint32_t len = _regs[5] | (_regs[6] << 16);
        auto chksum = mcu_flash.checksum_crc32(addr, len);
        _regs[2] = chksum & 0xffff;
        _regs[3] = chksum >> 16;
        _regs[1] = 2;
    } break;
    case 0x16 /* MCU Flash Mass Erase */: {
        uint8_t bank = _regs[3];
        // mcu_flash.mass_erase(bank);
        if(bank == 1) {
            mcu_flash.erase_standby_all();
        }
        _regs[1] = 0;
    } break;
    default:
        break;
    }
    return 0;
}
#elif defined(MCU_ABC)
int DDB::flash() {
    // utils::debug::printf("flash.\n");
    switch (_regs[2]) {
    case 0x01 /* MCU Flash set running_flag */: {
        if (1==_regs[1])/* running_flag_set() */{
            mcu_flash.running_flag_set();
            _regs[1] = 0;
        } else if (2==_regs[1])/* get running_flag */{
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;
            _regs[2] = mcu_flash.running_flag(image_no)? 1: 0;
            _regs[1] = 1;
        } else if(3==_regs[1])/* running_flag(uint8_t image_num, bool en) */{
            bool en = _regs[4]==1;
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;   
            mcu_flash.running_flag(image_no, en);
            _regs[1] = 0; 
        } 
    } break;
    case 0x02 /* MCU Flash set commit flag */: {
        if (1==_regs[1])/* commit_flag_set() */{
            mcu_flash.commit_flag_set();
            _regs[1] = 0;
        } else if(2==_regs[1])/* get commit_flag() */{
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;
            _regs[2] = mcu_flash.commit_flag(image_no)? 1: 0;
            _regs[1] = 1;  
        } else if(3==_regs[1])/* commit_flag() */{
            bool en = _regs[4]==1;
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;
            mcu_flash.commit_flag(image_no, en);
            _regs[1] = 0;
        }
    } break;
    case 0x03 /* MCU Flash set valid flag */: {
        if(2==_regs[1])/* get valid flag() */{
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;
            _regs[2] = mcu_flash.valid_flag(image_no)? 1: 0;
            _regs[1] = 1;  
        } else if(3==_regs[1])/* valid_flag() */{
            bool en = _regs[4]==1;
            mcu::flash::FLASH::IMAGE_NO image_no = _regs[3] == 0? mcu::flash::FLASH::IMAGE_NO::IMAGE_A: mcu::flash::FLASH::IMAGE_NO::IMAGE_B;
            mcu_flash.valid_flag(image_no, en);
            _regs[1] = 0;
        }
    } break;
    case 0x04: { // erase standby flash
        mcu_flash.erase_standby();
        _regs[1] = 0;
    } break;

    case 0x10 /* MCU Flash Erase, mem_erase */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        mcu_flash.page_erase(addr);
        _regs[1] = 0;
    } break;
    case 0x11 /* MCU Flash Program */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        auto len = _regs[1] - 3;
        mcu_flash.write_words_flow(addr, &_regs[5], len);
        _regs[1] = 0;
    } break;
    case 0x12 /* MCU Flash Copy */: {
        mcu_flash.copy_image();
        _regs[1] = 0;
    } break;
    case 0x13 /* MCU Flash Read, mem_read */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        auto len = _regs[5];
        for (auto i = 0; i < len; i++)
            _regs[2 + i] = *(uint16_t *)(addr + 2 * i);
        _regs[1] = len;
/*
    #ifdef DEBUG    
        utils::debug::printf("CFP2-DCO MCU-ABC\n");
        for (int i = -15; i < 50; i++) {
            int priority = NVIC_GetPriority(static_cast<IRQn_Type>(i));
            int enable = NVIC_GetEnableIRQ(static_cast<IRQn_Type>(i));
            if (priority !=0 || enable != 0) {
                utils::debug::printf("id=%d, prio=%d, enable=%d\n", i, priority, enable);
            }
        }
        #if ( configGENERATE_RUN_TIME_STATS == 1 )
        char buff[0x400];
        char *pcWriteBuffer = buff;
        vTaskGetCombinedRunTimeStats(pcWriteBuffer, 1);
        utils::debug::printf("\n %s\n", pcWriteBuffer);    
        #endif    

    #endif    
*/
    } break;
    case 0x14 /* MCU Software Reset */: {
        NVIC_SystemReset();
    } break;
    case 0x15 /* MCU CRC32 checksum */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        uint32_t len = _regs[5] | (_regs[6] << 16);
        auto chksum = mcu_flash.checksum_crc32(addr, len);
        _regs[2] = chksum & 0xffff;
        _regs[3] = chksum >> 16;
        _regs[1] = 2;
    } break;
    case 0x16 /* MCU Flash Mass Erase */: {
        uint8_t bank = _regs[3];
        // mcu_flash.mass_erase(bank);
        if(bank == 1) {
            mcu_flash.erase_standby_all();
        }
        _regs[1] = 0;
    } break;
/*
    case 0x17: {
        if (_regs[1] == 3) { // write_msa
            uint16_t addr = _regs[3];
            uint16_t val = _regs[4];
            abc_polling.write_msa(addr, val);
            _regs[1] = 0;
        } else if (_regs[1] == 2) { // read_msa
            uint16_t addr = _regs[3];
            _regs[2] = abc_polling.read_msa(addr);
            _regs[1] = 1;
        }
    } break;
*/
    default:
        break;
    }
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::dsp() {
    // utils::debug::printf("dsp.\n");
    switch (_regs[2]) {
    case 0x01 /* dsp start up */: {
        dsp_canopus.dsp_bring_up();
        _regs[1] = 0;
    } break;
    case 0x02 /* dsp api interface to mdio */: { // api frame start from
                                                 // _regs[3], payload size
                                                 // is (_regs[1] - 1)
        dsp_canopus.res_acquire(WAIT);
        uint16_t tlen = 2 * (_regs[1] - 1); // word to byte
        uint16_t rlen = 0;
        // rlen =
        //     dsp_canopus.API(tlen, (uint8_t *)&_regs[3]);
        rlen =
            dsp_canopus.API_w(tlen, (uint8_t *)&_regs[3]);

        int i = 0;
        for (i = 0; i < (rlen / 2); i++) {
            _regs[2 + i] =
                (dsp_canopus.trxbuf_[2 * i] << 8) | dsp_canopus.trxbuf_[2 * i + 1];
        }
        if (rlen % 2) {
            _regs[2 + i] = dsp_canopus.trxbuf_[2 * i] << 8;
        }
        _regs[1] = rlen / 2 + rlen % 2; // if rlen is singluar, plus 1
        dsp_canopus.res_release();
    } break;
    case 0x03 /* dsp state */: {
        _regs[2] = dsp_canopus.state();
        _regs[1] = 1;
    } break;
    case 0x04 /* Canopus Poll Transactions */: {
        _regs[2] = dsp_canopus.poll_transaction();
        _regs[1] = 1;
    } break;
    case 0x05 /* Canopus Register-Level Write Transactions */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        uint32_t val = _regs[5] | (_regs[6] << 16);
        dsp_canopus.bringup_registerlevel_write(addr, val);
    } break;
    case 0x06 /* Canopus Register-Level Read - Address Identification Transactions */: {
    } break;
    case 0x07 /* Canopus Register-Level Read - Read-Out Transactions */: {
    } break;
    case 0x08 /* Canopus High-Level Request Transactions */: {
    } break;
    case 0x09 /* Canopus High-Level Response Transactions */: {
    } break;
    case 0x0A /* Canopus Register Read Operation */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        auto val = dsp_canopus.registerlevel_read(addr);
        _regs[2] = val >> 16;
        _regs[3] = val & 0xffff;
        _regs[1] = 2;
    } break;
    case 0x0B /* Canopus Register Write Operation */: {
        uint32_t addr = _regs[3] | (_regs[4] << 16);
        uint32_t val = _regs[5] | (_regs[6] << 16);
        dsp_canopus.registerlevel_write(addr, val);
    } break;
    case 0x0C /* Canopus High-Level Request Operation */: {
    } break;
    case 0x0D /* Canopus High-Level Response Operation */: {
    } break;
    case 0x0E /* Canopus Power-Up/Down Sequences */: {
        if (_regs[3]) {
            dsp_canopus.dsp_power_up();            
        } else {
            dsp_canopus.dsp_power_down();
        }
    } break;
    case 0x0F /* Canopus Loading Firmware */: {
        dsp_canopus.fw_download_via_hostspi();
    } break;
    default:
        break;
    }
    return 0;
}
#elif defined(MCU_ABC)
int DDB::dsp() {
    // utils::debug::printf("dsp.\n");
    return 0;
}
#endif


#if defined(MCU_MAIN)
int DDB::abc(uint16_t _9c00) {
    // utils::debug::printf("ABC.\n");
    if(_regs[2] == 0x03 && _regs[1] == 2) { //abc.service set
        // clear abc successful flag
        #if REDEFINE_9008
        sys_msa.flag_AbcLock = false;
        sys_msa.check_abc_isReady_en = _regs[3]==0x3f;
        #else
        app::msa::MSA::internal_write_bit(0x9008, app::msa::Bit_9008_AbcLock, 0);
        #endif
        app::msa::MSA::internal_write_bit(0xD802, 2, _regs[3]==0x3f ? 1 : 0);
        #if HAS_LOGGER
        logger.log_CTRL(utils::log::CTRL_ID::ABC, utils::log::CTRL_INFO::SERVICE, _regs[3]==0x3f ? 1 : 0);
        #endif
    }
    if(_regs[2] == 0x12 && _regs[1] == 2) { //vga_base set
        uint16_t vga_base = _regs[3];
        sys_msa.internal_write(0xD44B, (uint16_t)(vga_base*100000.0f/0xff) + 1); //add 1 for precision loss compensation of float
    }
    if(_regs[2] == 0x24 && _regs[1] == 2) { //vga_gain_base set
        uint16_t vga_gain_base = _regs[3] > 0xff? 0xff : _regs[3];

        uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
        uint16_t vga_cfg = (uint16_t)((float)(vga_gain_base)/vga_debug_gain*100000.0f/(float)0xff) + 1; //add 1 for precision loss compensation of float
        sys_msa.internal_write(0xD44B, vga_cfg);
    }
    if(_regs[2] == 0x25 && _regs[1] == 2) { //vga_gain_base_parent set
        uint16_t vga_gain_base_parent = _regs[3] > 0xff? 0xff : _regs[3];

        uint16_t vga_debug_gain = imc_abc.vga_debug_gain();
        uint16_t vga_parent_cfg = (uint16_t)((float)(vga_gain_base_parent)/(vga_debug_gain*VGA_RATIO)*100000.0f/(float)0xff) + 1; //add 1 for precision loss compensation of float
        sys_msa.internal_write(0xD52D, vga_parent_cfg);
    }
    if(_regs[2] == 0x26 && _regs[1] == 3) { //demodCalcFactor_child set
        float demodCalcFactor_child;
        memcpy(&demodCalcFactor_child, &_regs[3], sizeof(float));
        sys_msa.internal_write_float(0xd52e, demodCalcFactor_child, pdLITTLE_ENDIAN);
    }
    if(_regs[2] == 0x27 && _regs[1] == 3) { //demodCalcFactor_parent set
        float demodCalcFactor_parent;
        memcpy(&demodCalcFactor_parent, &_regs[3], sizeof(float));
        sys_msa.internal_write_float(0xD530, demodCalcFactor_parent, pdLITTLE_ENDIAN);
    }
    imc_master.forward_to_slave(_9c00);
    return 0;
}
#elif defined(MCU_ABC)
int DDB::abc(uint16_t _9c00) {
    // utils::debug::printf("ABC.\n");
    switch (_regs[2]) {
    #if 0
    case 0x01: /* setting */ {
        if (_regs[1] == 5) {
            int freq_idx = _regs[3];
            int ampl = _regs[4];
            int theta = static_cast<int16_t>(_regs[5]);
            int iter = static_cast<int16_t>(_regs[6]);
            abc_servo.setting(freq_idx, ampl, theta, iter);
            _regs[1] = 0;
        } else if (_regs[1] == 1) {
            int freq_idx, ampl, theta, iter;
            abc_servo.setting(&freq_idx, &ampl, &theta, &iter);
            _regs[2] = freq_idx;
            _regs[3] = ampl;
            _regs[4] = theta;
            _regs[5] = iter;
            _regs[1] = 4;
        }
    } break;
    #endif
    case 0x02: /* pid */ {
        if (_regs[1] == 12) {
            int ph = _regs[3];
            float v;
            uint16_t b[2];
            b[0] = _regs[4];
            b[1] = _regs[5];
            memcpy(&v, b, 4);
            float p = v;
            b[0] = _regs[6];
            b[1] = _regs[7];
            memcpy(&v, b, 4);
            float i = v;
            b[0] = _regs[8];
            b[1] = _regs[9];
            memcpy(&v, b, 4);
            float d = v;
            b[0] = _regs[0xa];
            b[1] = _regs[0xb];
            memcpy(&v, b, 4);
            float i_min = v;
            b[0] = _regs[0xc];
            b[1] = _regs[0xd];
            memcpy(&v, b, 4);
            float i_max = v;
            abc_mzms[ph].gain(p, i, d);
            abc_mzms[ph].integral_range(i_min, i_max);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            float p = abc_mzms[ph].gain_P();
            uint16_t b[2];
            memcpy(b, &p, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            float i = abc_mzms[ph].gain_I();
            memcpy(b, &i, 4);
            _regs[4] = b[0];
            _regs[5] = b[1];
            float d = abc_mzms[ph].gain_D();
            memcpy(b, &d, 4);
            _regs[6] = b[0];
            _regs[7] = b[1];
            float i_min = abc_mzms[ph].integral_MIN();
            memcpy(b, &i_min, 4);
            _regs[8] = b[0];
            _regs[9] = b[1];
            float i_max = abc_mzms[ph].integral_MAX();
            memcpy(b, &i_max, 4);
            _regs[0xa] = b[0];
            _regs[0xb] = b[1];
            _regs[1] = 10;
        }
    } break;
    case 0x03: /* service */ {
        if (_regs[1] == 2) { //set
            uint16_t sta = _regs[3];
#ifdef DEBUG
            abc_control._start_ticks = sys_hrc.current();
            utils::debug::printf("abc start...");
#endif
            for (int i = 0; i < 6; i++) {
                if (sta & (1 << i)) {
                    abc_mzms[i].active(true);
                } else {
                    abc_mzms[i].active(false);
                }
            }
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            uint16_t sta = 0x0;
            for (int i = 0; i < 6; i++) {
                if (abc_mzms[i].active()) {
                    sta |= 1 << i;
                }
            }
            _regs[2] = sta;
            _regs[1] = 1;
        }
    } break;
    case 0x04: /* Polarity */ {
        if (_regs[1] == 3) {    //set
            int ph = _regs[3];
            int polarity = _regs[4] ? +1 : -1;
            abc_mzms[ph].polarity(polarity);
            _regs[1] = 0;
        } else if (_regs[1] == 2) { //get
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].polarity() == 1 ? 1 : 0;
            _regs[1] = 1;
        }
    } break;
    case 0x05: /* Range */ {
        int ph = _regs[3];
        if (_regs[1] == 6) {    //set
            float v;
            uint16_t b[2];
            b[0] = _regs[4];
            b[1] = _regs[5];
            memcpy(&v, b, 4);
            float out_min = v;
            b[0] = _regs[6];
            b[1] = _regs[7];
            memcpy(&v, b, 4);
            float out_max = v;
            // if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
            abc_mzms[ph].range(out_min, out_max);
            // } else {
            //     abc_mzms_bf[ph].range(out_min, out_max);
            // }
            _regs[1] = 0;
        } else if (_regs[1] == 2) { //get
            float out_min, out_max;
            // if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
            abc_mzms[ph].range(&out_min, &out_max);
            // } else {
            //     abc_mzms_bf[ph].range(&out_min, &out_max);
            // }
            uint16_t b[2];
            memcpy(b, &out_min, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            memcpy(b, &out_max, 4);
            _regs[4] = b[0];
            _regs[5] = b[1];
            _regs[1] = 4;
        }
    } break;
    // case 0x06: /* Step */ {
    //     int ph = _regs[3];
    //     if (_regs[1] == 4) {
    //         float v;
    //         uint16_t b[2];
    //         b[0] = _regs[4];
    //         b[1] = _regs[5];
    //         memcpy(&v, b, 4);
    //         float step = v;
    //         abc_mzms_bf[ph].step(step);
    //     } else if (_regs[1] == 2) {
    //         float step;
    //         step = abc_mzms_bf[ph].step();
    //         uint16_t b[2];
    //         memcpy(b, &step, 4);
    //         _regs[2] = b[0];
    //         _regs[3] = b[1];
    //         _regs[1] = 2;
    //     }
    // } break;
    // case 0x07: /* Algorithm */ {
    //     if (_regs[1] == 2) {
    //         int algo = _regs[3];
    //         abc_control.algo(algo);
    //     } else if (_regs[1] == 1) {
    //         _regs[2] = abc_control.algo();
    //         _regs[1] = 1;
    //     }
    // } break;
    #if 0
    case 0x08: /* Dither Phases */ {
        if (_regs[1] == 5) {    //set
            int ch = _regs[3];
            int ph = _regs[4];
            int freq = _regs[5];
            int ampl = _regs[6];
            if (ch == 0)
                abc_servo.dither1(ph, freq, ampl);
            else
                abc_servo.dither2(ph, freq, ampl);
            _regs[1] = 0;
        } else if (_regs[1] == 2) { //get
            int ch = _regs[3];
            if (ch == 0)
                _regs[2] = abc_servo.dither1();
            else
                _regs[2] = abc_servo.dither2();
            _regs[1] = 1;
        }
    } break;
    #endif
    case 0x09: /* Dither Enable */ {
        if (_regs[1] == 2) {
            int ena = _regs[3];
            abc_servo.enable_dither(ena);
            _regs[1] = 0;
        } else if (_regs[1] == 1) {
            _regs[2] = abc_servo.enable_dither();
            _regs[1] = 1;
        }
    } break;
    #if 0
    case 0x0a: /* Demod */ {
        float i, q;
        abc_servo.demod_now(_regs[3], i, q);
        uint16_t b[2];
        memcpy(b, &i, 4);
        _regs[2] = b[0];
        _regs[3] = b[1];
        memcpy(b, &q, 4);
        _regs[4] = b[0];
        _regs[5] = b[1];
        _regs[1] = 4;

    } break;
    #endif
    case 0x0b: /* current demod per phase */ {
        int ph = _regs[3];
        float curr_demod;
        // if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
        curr_demod = abc_mzms[ph].curr_demod();
        // } else {
        //     curr_demod = abc_mzms_bf[ph].curr_demod();
        // }
        uint16_t b[2];
        memcpy(b, &curr_demod, 4);
        _regs[2] = b[0];
        _regs[3] = b[1];
        _regs[1] = 2;
    } break;
    #if 0
    case 0x0c: /* Method */ {
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int method = _regs[4];
            abc_mzms[ph].method(method);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].method();
            _regs[1] = 1;
        }
    } break;
    #endif
    case 0x0d: /* Target */ {
        if (_regs[1] == 4) {
            int ph = _regs[3];
            float t;
            uint16_t b[2];
            b[0] = _regs[4];
            b[1] = _regs[5];
            memcpy(&t, b, 4);
            abc_mzms[ph].target(t);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            auto target = abc_mzms[ph].target();
            uint16_t b[2];
            memcpy(b, &target, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            _regs[1] = 2;
        }
    } break;
    case 0x0e: /* Theta per phase */ {
        if (_regs[1] == 3) {    //set
            int ph = _regs[3];
            int t = _regs[4];
            abc_mzms[ph].theta(t);
            _regs[1] = 0;
        } else if (_regs[1] == 2) { //get
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].theta();
            _regs[1] = 1;
        }
    } break;
    #if 0
    case 0x0f: /* Demodulation Table */ {
        float *data;
        int length;
        data = abc_servo.demod_table(_regs[3], length);
        uint16_t b[2];
        for (int i = 0; i < length; i++) {
            memcpy(b, data + i, 4);
            _regs[2 + i * 2] = b[0];
            _regs[3 + i * 2] = b[1];
        }
        _regs[1] = length * 2;
    } break;
    #endif
    case 0x10: /* stage */ {
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int t = _regs[4];
            abc_mzms[ph].stage(t);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].stage();
            _regs[1] = 1;
        }
    } break;
    case 0x11: {
        if (_regs[1] == 2) { /* stage_set_all */
            int t = _regs[3];
            for (int i = 0; i < 6; i++) {
                abc_mzms[i].stage(t);
            }
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* stage_get_all */
            uint16_t sta = 0x0;
            for (int i = 0; i < 6; i++) {
                if (abc_mzms[i].stage()) {
                    sta |= 1 << i;
                }
            }
            _regs[2] = sta;
            _regs[1] = 1;
        }
    } break;
    case 0x12: {  //vga_base
        if (_regs[1] == 2) { /* set vga_base  */
            abc_control.vga_base = _regs[3];
            abc_control.vga_gain_base= abc_control.vga_base * vga_debug_gain; //sync
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* get vga_base */
            _regs[2] = abc_control.vga_base;
            _regs[1] = 1;
        }
    } break;
    case 0x13: /* servo method */ {
        if (_regs[1] == 2) {
            uint8_t method = _regs[3];
            abc_servo.ServoMethod(method);
            _regs[1] = 0;
        } else if (_regs[1] == 1) {
            _regs[2] = abc_servo.ServoMethod();
            _regs[1] = 1;
        }
    } break;    
    case 0x14: /* _en_dac_set */ {
        if (_regs[1] == 2) {
            uint8_t enable = _regs[3];
            if (enable == 0)
            {
                abc_servo.enDacSet(false);
            }
            else
            {
                abc_servo.enDacSet(true);
            }
            _regs[1] = 0;
        } else if (_regs[1] == 1) {
            _regs[2] = abc_servo.enDacSet();
            _regs[1] = 1;
        }
    } break;  
    case 0x15: /* pid initialize all*/ {
        if (_regs[1] == (1 + 13*2 + 2*2)) {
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
            DDM_ABC_PID abc_pid[2];
            for(int j=0; j<2; j++) {
                memcpy(&(abc_pid[j]), &_regs[0x03 + j*(sizeof(DDM_ABC_PID)/2)], sizeof(DDM_ABC_PID));
            }
            for(uint8_t i = 0; i < 6; i++) {
                if (0 == i || 3 == i) /*parent*/ {   
                    abc_mzms[i].fineThresh(abc_pid[0].fineThresh);         
                    abc_mzms[i].theta(abc_pid[0].theta);
                    abc_mzms[i].DitherAmp(abc_pid[0].ditherAmp);   //dither amp , unit mV
                    abc_mzms[i].polarity(abc_pid[0].polarity);
                    abc_mzms[i].gain(abc_pid[0].p, abc_pid[0].i, abc_pid[0].d);
                    abc_mzms[i].integral_range(-1*abc_pid[0].i_range, abc_pid[0].i_range);
                } else /*child*/ {    
                    abc_mzms[i].fineThresh(abc_pid[1].fineThresh);           
                    abc_mzms[i].theta(abc_pid[1].theta);
                    abc_mzms[i].DitherAmp(abc_pid[1].ditherAmp);   //dither amp , unit mV
                    abc_mzms[i].polarity(abc_pid[1].polarity);
                    abc_mzms[i].gain(abc_pid[1].p, abc_pid[1].i, abc_pid[1].d);
                    abc_mzms[i].integral_range(-1*abc_pid[1].i_range, abc_pid[1].i_range);
                }
            }
            memcpy( &abc_polling.demodCalcFactor_child, &_regs[3+13*2], sizeof(float)); //13 =sizeof(DDM_ABC_PID)/2
            memcpy( &abc_polling.demodCalcFactor_parent, &_regs[3+13*2 +2], sizeof(float));
            _regs[1] = 0;
        } else {
            _regs[1] = 0;
            return -1;
        }
    } break;
    #if !ABC_GPT
    case 0x16: /* dma Demodulation Table */ { 
        #if 0
        uint8_t ph = _regs[3];
        uint16_t length;
        uint16_t *data;
        
        data = abc_mzms[ph].Dma_Demod_Table(length);
        for (int i = 0; i < length; i++) {            
            _regs[2 + i] = data[i];            
        }
        _regs[1] = length;
        #endif

        float *data;
        uint16_t length;
        data = abc_servo.Dma_Demod_Table(length);
        for (int i = 0; i < length; i++) {
            memcpy(&_regs[2 + i * 2], data + i, 4);
        }
        _regs[1] = length * 2;
    } break;
    #endif
#if ABC_DEBUG
    case 0x17: /* clear abc log */ { 
        abc_debug.log_clear();
        _regs[1] = 0;
    } break;
    case 0x18: /* clear abc demod tab */ { 
        abc_debug.demod_tab_clear();
        _regs[1] = 0;
    } break;
    case 0x19 /* read abc Log */: {
        if(3==_regs[1]) {
            uint16_t index_offset = _regs[3];
            uint16_t log_count = _regs[4];
            uint16_t remain_count = 0;
            uint16_t count = abc_debug.export_abc_log(  (uint8_t *)(&_regs[3]), 2*(DDB_SIZE-5), index_offset, log_count, &remain_count); //_regs[510,511] reserved for CRC
            _regs[2] = remain_count;
            _regs[1] = count *16 + 1; //sizeof log / sizeof(uint16_t)= 16
        }        
    } break;
    case 0x1a /*enable abc log*/ :{
        if (_regs[1] == 2) { //set
            bool en = 0 != _regs[3];
            abc_debug.log_en(en);
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            _regs[2] = abc_debug.log_en();
            _regs[1] = 1;
        }

    } break;
    case 0x1b /*abc log length*/ :{
        if (_regs[1] == 1) { //get
            _regs[2] = abc_debug.log_length();
            _regs[1] = 1;
        }
    } break;
    case 0x1c /* read abc demod raw data */: {
        if(4==_regs[1]) {
            uint16_t index_offset = _regs[3];
            uint16_t data_count = _regs[4];
            uint16_t data_type = _regs[5]; //type:0 raw data uint16, 1:iir data float
            uint16_t remain_count, count = 0;
            if(0 == data_type)  {//type:0 raw data uint16
                count = abc_debug.export_abc_tab(  (uint8_t *)(&_regs[3]), 2*(DDB_SIZE-5), index_offset, data_count, &remain_count, 0); //_regs[510,511] reserved for CRC
            } else { //1:iir data float
                count = abc_debug.export_abc_tab(  (uint8_t *)(&_regs[3]), 2*(DDB_SIZE-5), index_offset, data_count, &remain_count, 1); //_regs[510,511] reserved for CRC
            }
            _regs[2] = remain_count;
            if(0 == data_type)  {//type:0 raw data uint16
                _regs[1] = count + 1; //sizeof (uint16_t) / sizeof(uint16_t)= 1
            } else { //1:iir data float
                _regs[1] = count*2 + 1; //sizeof (float&uint32_t) / sizeof(uint16_t)= 2
            }
        }        
    } break;
    case 0x1d /*enable abc demod record*/ :{
        if (_regs[1] == 2) { //set
            bool en = 0 != _regs[3];
            abc_debug.en_demod_copy = en;
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            _regs[2] = abc_debug.en_demod_copy? 1: 0;
            _regs[1] = 1;
        }

    } break;
    case 0x1e /*abc demod phase*/ :{
        if (_regs[1] == 2) { //set
            abc_debug.demod_tab_ph(_regs[3]);
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            _regs[2] = abc_debug.demod_tab_ph();
            _regs[1] = 1;
        }

    } break;

#endif
    #if !ABC_GPT
    case 0x1f /*gParentDemodFilterCoeff*/ :{
        if (_regs[1] == 7) { //set
            memcpy(&gParentDemodFilterCoeff.fDen[1], &_regs[3], sizeof(float));
            memcpy(&gParentDemodFilterCoeff.fDen[2], &_regs[5], sizeof(float));
            memcpy(&gParentDemodFilterCoeff.fGain, &_regs[7], sizeof(float));
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            memcpy(&_regs[2], &gParentDemodFilterCoeff.fDen[1],sizeof(float));
            memcpy(&_regs[4], &gParentDemodFilterCoeff.fDen[2],sizeof(float));
            memcpy(&_regs[6], &gParentDemodFilterCoeff.fGain,sizeof(float));
            _regs[1] = 6;
        }
    } break;
    case 0x20 /*gChildDemodFilterCoeff*/ :{
        if (_regs[1] == 7) { //set
            memcpy(&gChildDemodFilterCoeff.fDen[1], &_regs[3], sizeof(float));
            memcpy(&gChildDemodFilterCoeff.fDen[2], &_regs[5], sizeof(float));
            memcpy(&gChildDemodFilterCoeff.fGain, &_regs[7], sizeof(float));
            _regs[1] = 0;
        } else if (_regs[1] == 1) { //get
            memcpy(&_regs[2], &gChildDemodFilterCoeff.fDen[1],sizeof(float));
            memcpy(&_regs[4], &gChildDemodFilterCoeff.fDen[2],sizeof(float));
            memcpy(&_regs[6], &gChildDemodFilterCoeff.fGain,sizeof(float));
            _regs[1] = 6;
        }
    } break;
    #endif
    case 0x21: /* dither amp */ {
        if (_regs[1] == 3) { //set
            int ph = _regs[3];
            abc_mzms[ph].DitherAmp(_regs[4]);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {     //get
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].DitherAmp();
            _regs[1] = 1;
        }
    } break;
    case 0x22: /* vga_debug_gain */ {
        if (_regs[1] == 2) { //set
            uint16_t vga_debug_gain_old = vga_debug_gain;   
            uint16_t vga_gain_base_old = abc_polling.vga_gain_base_new;   
            uint16_t vga_gain_base_parent_old = abc_polling.vga_gain_base_parent_new;   
            vga_debug_gain = _regs[3];
            uint16_t vga_gain_base_new = vga_gain_base_old * vga_debug_gain/vga_debug_gain_old;
            uint16_t vga_gain_base_parent_new = vga_gain_base_parent_old * vga_debug_gain/vga_debug_gain_old;
            abc_polling.vga_gain_base_new = vga_gain_base_new >0xff? 0xff: vga_gain_base_new; 
            abc_polling.vga_gain_base_parent_new = vga_gain_base_parent_new >0xff? 0xff: vga_gain_base_parent_new; 

            abc_control.vga_gain_base = abc_polling.vga_gain_base_new * VGA_DEBUG_GAIN_OLDVAL / vga_debug_gain; //sync
            abc_control.vga_gain_base_parent = abc_polling.vga_gain_base_parent_new * VGA_DEBUG_GAIN_OLDVAL / vga_debug_gain; //sync
            _regs[1] = 0;
        } else if (_regs[1] == 1) {     //get
            _regs[2] = vga_debug_gain;
            _regs[1] = 1;
        }
    } break;

    case 0x23: /* support_debug */ {
        if (_regs[1] == 1) {     //get
            _regs[2] = 0xdddd * ABC_DEBUG;
            _regs[1] = 1;
        }
    } break;

    case 0x24: {  //vga_gain_base
        if (_regs[1] == 2) { /* set vga_gain_base  */
            if (_regs[3] > 0xff) {
                abc_polling.vga_gain_base_new = 0xff;
            } else if (_regs[3] ==0) {
                abc_polling.vga_gain_base_new = 1;
            } else {
                abc_polling.vga_gain_base_new = _regs[3];
            }
            abc_control.vga_gain_base = abc_polling.vga_gain_base_new * VGA_DEBUG_GAIN_OLDVAL / vga_debug_gain; //old val sync
            abc_control.vga_gain_base = 0== abc_control.vga_gain_base? 1: abc_control.vga_gain_base; // limit
            abc_control.vga_base = abc_polling.vga_gain_base_new/vga_debug_gain; //old val sync
            abc_control.vga_base = 0== abc_control.vga_base? 1: abc_control.vga_base; //limit
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* get vga_gain_base */
            _regs[2] = abc_polling.vga_gain_base_new;
            _regs[1] = 1;
        }
    } break;
    case 0x25: {  //vga_gain_base_parent
        if (_regs[1] == 2) { /* set vga_gain_base_parent  */
            if (_regs[3] > 0xff) {
                abc_polling.vga_gain_base_parent_new = 0xff;
            } else if (_regs[3] ==0) {
                abc_polling.vga_gain_base_parent_new = 1;
            } else {
                abc_polling.vga_gain_base_parent_new = _regs[3];
            }
            abc_control.vga_gain_base_parent = abc_polling.vga_gain_base_parent_new * VGA_DEBUG_GAIN_OLDVAL / vga_debug_gain; //old val sync
            abc_control.vga_gain_base_parent = 0== abc_control.vga_gain_base_parent? 1: abc_control.vga_gain_base_parent;  // limit
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* get vga_gain_base_parent */
            _regs[2] = abc_polling.vga_gain_base_parent_new;
            _regs[1] = 1;
        }
    } break;
    case 0x26: {  //demodCalcFactor_child
        if (_regs[1] == 3) { /* set demodCalcFactor_child  */
            memcpy(&abc_polling.demodCalcFactor_child, &_regs[3], sizeof(float));
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* get demodCalcFactor_child */
            memcpy(&_regs[2], &abc_polling.demodCalcFactor_child, sizeof(float));
            _regs[1] = 2;
        }
    } break;
    case 0x27: {  //demodCalcFactor_parent
        if (_regs[1] == 3) { /* set demodCalcFactor_parent  */
            memcpy(&abc_polling.demodCalcFactor_parent, &_regs[3], sizeof(float));
            _regs[1] = 0;
        } else if (_regs[1] == 1) { /* get demodCalcFactor_parent */
            memcpy(&_regs[2], &abc_polling.demodCalcFactor_parent, sizeof(float));
            _regs[1] = 2;
        }
    } break;
    }; //end of switch
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::laser() {
#if 1  // hhb for flash size  
    // utils::debug::printf("LASER.\n");
    uint8_t regAddr;
    uint32_t ret = 0;
    switch (_regs[2]) {
    case 1: { // length is 1, means read
        regAddr = _regs[3];
        ret = itla.read(regAddr);
        // if (regAddr == 0x42) {
        //     utils::debug::printf("LASER42=%x\n", ret);
        // }
        _regs[1] = 2;            // payload size
        _regs[2] = ret >> 16;    // paload
        _regs[3] = ret & 0xFFFF; // paload
    } break;
    case 2: { // length is 2, means write
        regAddr = _regs[3];
        ret = itla.write(regAddr, _regs[4]);
        _regs[1] = 2;            // payload size
        _regs[2] = ret >> 16;    // paload
        _regs[3] = ret & 0xFFFF; // paload
    } break;
    case 3: { // ITLA DIS
        app::vio::DIO itla_dis_n(app::vio::DIO::ID::ITLA_DIS);
        if (1 == _regs[3]) {
            itla_dis_n.state(app::vio::DIO::State::HIGH);
            sys_hrc.wait_us(1000 * 500);
            itla.write(0x32, 8); //soft enable
        } else if (0 == _regs[3]) {
            // itla_dis_n.state(app::vio::DIO::State::LOW);
        }
        _regs[1] = 0;
    } break;
    case 4: { // ITLA OIF RST
        app::vio::DIO itla_rst_n(app::vio::DIO::ID::ITLA_OIF_RST_N);
        if (1 == _regs[3]) {
            itla_rst_n.state(app::vio::DIO::State::HIGH);
        } else if (0 == _regs[3]) {
            itla_rst_n.state(app::vio::DIO::State::LOW);
        }
        _regs[1] = 0;
    } break;
    case 5: { // ITLA initialize
        itla.Initialize();
        utils::rtos::delay(1000);
        itla.write(oc::itla::ITLA::CMD_RESET_ENABLE, 0x08); // set itla en register after dis pin pull high several seconds, then itla output open
        utils::rtos::delay(10);
        itla.wait_wip(30);
        sys_msa.check_itla_isReady_en = true;
        _regs[1] = 0;
    } break;
    case 6: { // ITLA upgrade start
        #if HAS_ITLA_DOWNLOAD
        if (!itla.download_start()) {
            _regs[1] = 0;
            return -1;
        }
        #endif
        _regs[1] = 0;
    } break;
    case 7: { // ITLA upgrade download_block
        #if HAS_ITLA_DOWNLOAD
        //1.check crc
        size_t len = _regs[1] - 3;
        if(len > 128) {
            _regs[1] = 0;
            return -1;
        }
        uint32_t crc_origin = (_regs[3+len] << 16)| _regs[3+len+1]; //big-endian
        uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
        crc_accum = Crc32_16bit(crc_accum, &_regs[3], len);  //buck data block crc check(big-endian)
        if(crc_origin != crc_accum) {
            _regs[1] = 0;
            return -1;
        }
        //2.swap big-endian to little-endian
        sys_ddbg.swap_big_endian_to_little(3, len); 
        //3.download_block
        if (!itla.download_block((uint8_t *)&_regs[3], len * 2)) {
            _regs[1] = 0;
            return -1;
        }
        #endif
        _regs[1] = 0;

    } break;  
    case 8: { // ITLA upgrade complete
        #if HAS_ITLA_DOWNLOAD
        if (!itla.download_complete()) {
            _regs[1] = 0;
            return -1;
        }
        #endif
        _regs[1] = 0;
    } break;   
    case 9: { // ITLA release
        
        uint32_t fw_ver =  itla.get_release();
        _regs[2] = (fw_ver >> 24) & 0x00ff;
        _regs[3] = (fw_ver >> 16) & 0x00ff;
        _regs[4] = (fw_ver >> 8) & 0x00ff;
        _regs[5] = (fw_ver >> 0) & 0x00ff;
        _regs[1] = 4;
    } break;  
    case 0xA: { // ITLA baud_rate
        if(1==_regs[1]) /*read*/{
            uint32_t baud = itla.baud_rate();
            _regs[2] = baud & 0xffff;
            _regs[3] = baud >>16;
            _regs[1] = 2;
        } else if (3==_regs[1]) /*write*/{
            uint32_t baud_set =  _regs[3] | (_regs[4] << 16);
            if (itla.baud_rate(baud_set)) {
                _regs[1]= 0;
            }
        }

    } break; 
    case 11: { // length is 1, means read
        regAddr = _regs[3];
        ret = itla.read(regAddr, true);
        _regs[1] = 2;            // payload size
        _regs[2] = ret >> 16;    // paload
        _regs[3] = ret & 0xFFFF; // paload
    } break;
    default: {
        _regs[1] = 0;
    } break;
    }
#endif
    return 0;
}
#elif defined(MCU_ABC)
int DDB::laser() {
    // utils::debug::printf("ITLA.\n");
    _regs[1] = 0;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::cdm(uint16_t _9c00) {
    // utils::debug::printf("CDM.\n");
    switch (_regs[2]) {
    case 0x01 /* TEC Service */: {
        if (_regs[1] == 1 /* READ */) {
            _regs[2] = oc_cdm.tec.active();
            _regs[1] = 1;
        } else if (_regs[1] == 2 /* WRITE */) {
            oc_cdm.tec.active((bool)_regs[3]);
            _regs[1] = 0;
        }
    } break;
    case 0x02 /* TEC Target */: {
        if (_regs[1] == 1 /* READ */) {
            float v = oc_cdm.tec.target();
            uint16_t b[2];
            memcpy(b, &v, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            _regs[1] = 2;
        } else if (_regs[1] == 3 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            oc_cdm.tec.target(v);
            _regs[1] = 0;
        }
    } break;
    case 0x03 /* TEC PID */: {
        if (_regs[1] == 1 /* READ */) {
            float p = oc_cdm.tec.gain_P();
            uint16_t b[2];
            memcpy(b, &p, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            float i = oc_cdm.tec.gain_I();
            memcpy(b, &i, 4);
            _regs[4] = b[0];
            _regs[5] = b[1];
            float d = oc_cdm.tec.gain_D();
            memcpy(b, &d, 4);
            _regs[6] = b[0];
            _regs[7] = b[1];
            float i_min = oc_cdm.tec.integral_MIN();
            memcpy(b, &i_min, 4);
            _regs[8] = b[0];
            _regs[9] = b[1];
            float i_max = oc_cdm.tec.integral_MAX();
            memcpy(b, &i_max, 4);
            _regs[0xa] = b[0];
            _regs[0xb] = b[1];
            _regs[1] = 10;
        } else if (_regs[1] == 11 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            float p = v;
            b[0] = _regs[5];
            b[1] = _regs[6];
            memcpy(&v, b, 4);
            float i = v;
            b[0] = _regs[7];
            b[1] = _regs[8];
            memcpy(&v, b, 4);
            float d = v;
            b[0] = _regs[9];
            b[1] = _regs[0xa];
            memcpy(&v, b, 4);
            float i_min = v;
            b[0] = _regs[0xb];
            b[1] = _regs[0xc];
            memcpy(&v, b, 4);
            float i_max = v;
            oc_cdm.tec.gain(p, i, d);
            oc_cdm.tec.integral_range(i_min, i_max);
            _regs[1] = 0;
        }
    } break;
    case 0x06 /* TEC Period */: {
        if (_regs[1] == 1 /* READ */) {
            _regs[2] = oc_cdm.tec.period();
            _regs[1] = 1;
        } else if (_regs[1] == 2 /* WRITE */) {
            oc_cdm.tec.period(_regs[3]);
            _regs[1] = 0;
        }
    } break;
    case 0x07 /* TEC current PID outputs */: {
        float p = oc_cdm.tec.current_P();
        uint16_t b[2];
        memcpy(b, &p, 4);
        _regs[2] = b[0];
        _regs[3] = b[1];
        float i = oc_cdm.tec.current_I();
        memcpy(b, &i, 4);
        _regs[4] = b[0];
        _regs[5] = b[1];
        float d = oc_cdm.tec.current_D();
        memcpy(b, &d, 4);
        _regs[6] = b[0];
        _regs[7] = b[1];
        _regs[1] = 6;
    } break;
    case 0x08: { //IMC_CDM_DRV register
        utils::imc::IMC_CDM_DRV imc_cdm_drv;
        if (0x02 /* READ */ == _regs[1]) {
            _regs[2] = imc_cdm_drv.regr(_regs[3]);
            _regs[1] = 1;
        } else if (0x03 /* WRITE */ == _regs[1]) {
            uint32_t regv = _regs[3] << 16 | _regs[4];
            imc_cdm_drv.regw(regv);
            _regs[1] = 0;
        }
    } break;
    default: {
        if(0x05 == _regs[2] && 0x03 == _regs[1] ) {  //regw
            uint32_t regw_addr_val = (_regs[3]<<16) | _regs[4];
            if (oc::cdm::CDM::MACOM_DRV == oc_cdm.drvType) {
                if(regw_addr_val == 0x05240001) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 1);
                } else if (regw_addr_val == 0x05240000) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 0);
                } 
            } else if (oc::cdm::CDM::INPHI_DRV == oc_cdm.drvType) {
                if(regw_addr_val == 0x040c0001) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 1);
                } else if (regw_addr_val == 0x040c0000) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 0);
                } 
            } else if (oc::cdm::CDM::NEOSEMI_DRV == oc_cdm.drvType) {

                if(regw_addr_val == 0x040c000f) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 1);
                } else if (regw_addr_val == 0x040c0000) {
                    app::msa::MSA::internal_write_bit(0xD802, 3, 0);
                } 
            }
        }
        imc_master.forward_to_slave(_9c00);
    } break;
    }
    return 0;
}
#elif defined(MCU_ABC)
int DDB::cdm(uint16_t _9c00) {
    // utils::debug::printf("CDM.\n");
    switch (_regs[2]) {
    case 0x04 /* Driver SPI */: {
        int subcode = _regs[3];
        uint8_t buf[8], rx_buf[8];
        if (0x01 /* Tx */ == subcode) {
            size_t len = _regs[1] - 3;
            for (int i = 0; i < len; i++)
                buf[i] = (uint8_t)_regs[4 + i];
            spim0.tx(buf, len);
            _regs[1] = 0;
        } else if (0x02 /* Rx */ == subcode) {
            assert(_regs[1] == 3);
            size_t len = _regs[4];
            assert(len <= 16);
            spim0.rx(buf, len);
            for (int i = 0; i < len; i++)
                _regs[2 + i] = buf[i];
            _regs[1] = len;
        } else if (0x03 /* TRx */ == subcode) {
            // size_t len = _regs[1] - 2;
            // // assert(len <= 16);
            // for (int i = 0; i < len; i++)
            //     buf[i] = (uint8_t)_regs[4 + i];
            // spim0.xic(buf, rx_buf, len);
            // for (int i = 0; i < len; i++)
            //     _regs[2 + i] = rx_buf[i];
            // _regs[1] = len;
        } else if (0x04 /* Configure */ == subcode) {
            if (3 == _regs[1]) {
                spim0.configure(_regs[4]);
                _regs[1] = 0;
            } else {
                _regs[2] = spim0.configure();
                _regs[1] = 1;
            }
        } else if (0x05 /* Status */ == subcode) {
            _regs[2] = spim0.status();
            _regs[1] = 1;
        } else {
            _regs[1] = 0;
            return -1;
        }
    } break;
    case 0x05 /* Driver Register */: {
        if (0x02 /* READ */ == _regs[1]) {
            _regs[2] = cdm_driver.regr(_regs[3]);
            _regs[1] = 1;
        } else if (0x03 /* WRITE */ == _regs[1]) {
            uint32_t regv = _regs[3] << 16 | _regs[4];
            cdm_driver.regw(regv);
            _regs[1] = 0;
        } else {
            _regs[1] = 0;
            return -1;
        }
    } break; 
    case 0x09 /* initialize config param */: {
        if (10 == _regs[1]) {
            memcpy(cdm_driver.Gain, &_regs[3], 4*sizeof(uint16_t));
            memcpy(cdm_driver.PeakingDetector, &_regs[7], 4*sizeof(uint16_t));
            cdm_driver.PeakControl = _regs[11];
            cdm_driver.initialized_cfg = true;
            _regs[1] = 0;
        } else {
            _regs[1] = 0;
            return -1;
        }
    } break;
    default:
        _regs[1] = 0;
        return -1;
        // break;
    }
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::ltc() {
#if 1 // hhb for flash size
    // utils::debug::printf("Ltc3884.\n");
    uint16_t regAddr;
    uint16_t val;
    uint32_t ret = 0;
    switch (_regs[2]) {
    case 1: { // read byte
        regAddr = _regs[3];
        ret = ltc3884.read_byte(regAddr);
        _regs[1] = 1;   // payload size
        _regs[2] = ret; // paload

    } break;
    case 2: { // read word
        regAddr = _regs[3];
        ret = ltc3884.read_word(regAddr);
        _regs[1] = 1;   // payload size
        _regs[2] = ret; // paload
    } break;
    case 3: { // write byte
        regAddr = _regs[3];
        val = _regs[4];
        ltc3884.write_byte(regAddr, val & 0xFF);
    } break;
    case 4: { // write word
        regAddr = _regs[3];
        val = _regs[4];
        ltc3884.write_word(regAddr, val);
    } break;
    case 5: { // ltc initialize
        ltc3884.Initialize();
        _regs[1] = 0;
    } break;
#if 1
    case 6: { // clear MDIO.ReadyFlag  0xb050.bit15
        sys_msa.internal_write_bit(0xB050, 15, 1);
        _regs[1] = 0;
    } break;

#endif
    default:
        _regs[1] = 0;
        break;
    }
#endif
    return DDB_CMD_DECODE_OK;
}
#elif defined(MCU_ABC)
int DDB::ltc() {
    // utils::debug::printf("Ltc3884.\n");
    _regs[1] = 0;
    return DDB_CMD_DECODE_OK;
}
#endif


#if defined(MCU_ABC)
int DDB::upgrade() {
    // utils::debug::printf("Upgrade.\n");
    uint16_t regAddr;
    uint16_t val;
    uint32_t ret = 0;
    switch (_regs[2]) {
    case 1: { // upgrade start
        // mcu_flash.erase_standby_all();
        fwDownloadAddr = mcu::flash::FLASH::INACTIVE_IMAGE_BASE;
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
            // mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);  // Image Running: Image A
            // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);   // Image Committed: Image A 
            // mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image

        } else if (mcu::flash::FLASH::IMAGE_NO::IMAGE_B == mcu_flash.image_running_at()) {
            // mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);  // Image Running: Image B
            // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);   // Image Committed: Image B 
            // mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image
        }
        mcu_flash.erase_standby_all();
        _regs[1] = 0;
    } break;
    case 2: { // block done
        uint16_t len = _regs[1] - 3;
        uint32_t crc = _regs[3 + len] | (_regs[3 + len + 1] << 16);
        if (fwDownloadAddr + len * 2 > mcu::flash::FLASH::MAX_DOWNLOAD_CODE_ADR) {
            _regs[2] = 0;
        } else {
            auto chkcrc = Crc32(DEFAULT_CRC32_INIT_VALUE, (uint8_t *)(_regs + 3), len * 2);
            if (crc == chkcrc) {            
                mcu_flash.write_words_flow(fwDownloadAddr, _regs + 3, len); //bin file data start from 4
                fwDownloadAddr += len * 2;
                _regs[2] = 1;
            } else {
                _regs[2] = 0;
            }
        }
        _regs[1] = 1;
    } break;
    case 3: { // download complete
        //raw CRC in slave_bin-tail
        uint32_t rawCrcVal = *((uint32_t *)(fwDownloadAddr - 4));
        //re-calculate the real-CRC 
        uint32_t slave_len = fwDownloadAddr - mcu::flash::FLASH::INACTIVE_IMAGE_BASE - mcu::flash::FLASH::FW_BIN_TAIL_LEN;
        uint32_t crcAccum = mcu_flash.checksum_crc32(mcu::flash::FLASH::INACTIVE_IMAGE_BASE, slave_len, 256);
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
            mcu_flash.image_crc(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, crcAccum);
            mcu_flash.image_size(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, slave_len);
        } else {
            mcu_flash.image_crc(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, crcAccum);
            mcu_flash.image_size(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, slave_len);
        }
        // if (rawCrcVal != crcAccum) { //CRC Image Err
        if (rawCrcVal != crcAccum && rawCrcVal != ~crcAccum) { //CRC Image Err
            _regs[2] = 0;                                      //crc err
        } else {
            if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
                mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid 
            } else {
                mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid 
            }
            _regs[2] = 1; //crc consistent
        }
        _regs[1] = 1;
    } break;

    case 4: {                   // run image A
        // mcu_flash.trial_run_first_flag_set();
        // mcu_flash.trial_run_image();
        a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_A;
        a_cfp2::trial_run_state_flag = true;

        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: running
        _regs[1] = 0;
        crc_insert();
        NVIC_SystemReset();
    } break;

    case 5: {                   // run image B       
        // mcu_flash.trial_run_first_flag_set();
        // mcu_flash.trial_run_image();
        a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_B;
        a_cfp2::trial_run_state_flag = true;

        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image A: running
        _regs[1] = 0;
        crc_insert();
        NVIC_SystemReset();
    } break;
    case 6: {                    // commit A
        // mcu_flash.k2b0_write(0); //after switch image A trial run, so commit need to set k2b0 to 0
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_A);
        // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);
        _regs[1] = 0;
    } break;
    case 7: {                    // commit B
        // mcu_flash.k2b0_write(0); //after switch image B trial run, so commit need to set k2b0 to 0
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_B);
        // mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);
        _regs[1] = 0;
    } break;
    case 8: { // current version
        auto ver_active = utils::version::Active_version();
        auto ver_inactive = utils::version::Inactive_version();
        _regs[2] = ver_active & 0xffff;
        _regs[3] = ver_active >> 16;
        _regs[4] = ver_inactive & 0xffff;
        _regs[5] = ver_inactive >> 16;
        _regs[6] = utils::version::image_A_version() & 0xffff;
        _regs[7] = utils::version::image_A_version() >> 16;
        _regs[8] = utils::version::image_B_version() & 0xffff;
        _regs[9] = utils::version::image_B_version() >> 16;
        _regs[10] = (uint16_t)mcu_flash.image_running_at();  //0:A ,1:B
        _regs[1] = 9;
    } break;
    case 9: { // fwDownloadAddr
        if (1 == _regs[1]) {
            _regs[2] = fwDownloadAddr;
            _regs[3] = fwDownloadAddr >> 16;
            _regs[1] = 2;
        } else if (3 == _regs[1]) {
            fwDownloadAddr = _regs[4] << 16 | _regs[3];
            _regs[1] = 0;
        }
    } break;
    case 10: { // copy_image
        mcu_flash.copy_image();
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at()) {
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Copy A TO B, Image B: Valid 
        } else {
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Copy B TO A, Image A: Valid 
        }
    } break;
    case 11: {                   // run image A, force no hitless
        // mcu_flash.trial_run_first_flag_set();
        // mcu_flash.trial_run_image();
        a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_A;
        a_cfp2::trial_run_state_flag = true;

        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: running
        _regs[1] = 0;
        crc_insert();
        a_cfp2::hitless_state.magic_word = 0;  //force no hitless
        NVIC_SystemReset();
    } break;

    case 12: {                   // run image B, force no hitless       
        // mcu_flash.trial_run_first_flag_set();
        // mcu_flash.trial_run_image();
        a_cfp2::trial_run_swap_flag = a_cfp2::SWAP_TO_B;
        a_cfp2::trial_run_state_flag = true;

        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image A: running
        _regs[1] = 0;
        crc_insert();
        a_cfp2::hitless_state.magic_word = 0;  //force no hitless
        NVIC_SystemReset();
    } break;
    default:
        break;
    }

    return ret;
}

int DDB::abc_mcu() {
    switch (_regs[2]) {
    case 1: {
        mcu::gpio::ABC_Process_Lowpwr();
        _regs[1] = 0;
    } break;
    case 2: {//IMC_ABC_MCU::dis_polling(bool dis)  //todo: move to abc_msa
        abc_polling.dis_polling =  _regs[3] ==1? true: false;
        _regs[1] = 0;
    } break;
    default:
        _regs[1] = 0;
        break;
    }
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::apc_x() { // uint16_t _9c00
    // utils::debug::printf("APC.\n");
    // _regs[2]: sub cmd, _regs[1]: payload size
    switch (_regs[2]) {
    case 0x01 /* Service */: {
        if (_regs[1] == 1 /* READ */) {
            _regs[2] = apc.active();
            _regs[1] = 1;
        } else if (_regs[1] == 2 /* WRITE */) {
            apc.active((bool)_regs[3]);
            _regs[1] = 0;
        }
    } break;
    case 0x02 /* Target */: {
        if (_regs[1] == 1 /* READ */) {
            float v = apc.target();
            uint16_t b[2];
            memcpy(b, &v, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            _regs[1] = 2;
        } else if (_regs[1] == 3 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            apc.target(v);
            _regs[1] = 0;
        }
    } break; 
    case 0x03 /* APC PID */: {
        if (_regs[1] == 1 /* READ */) {
            float p = apc.gain_P();
            uint16_t b[2];
            memcpy(b, &p, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            float i = apc.gain_I();
            memcpy(b, &i, 4);
            _regs[4] = b[0];
            _regs[5] = b[1];
            float d = apc.gain_D();
            memcpy(b, &d, 4);
            _regs[6] = b[0];
            _regs[7] = b[1];
            float i_min = apc.integral_MIN();
            memcpy(b, &i_min, 4);
            _regs[8] = b[0];
            _regs[9] = b[1];
            float i_max = apc.integral_MAX();
            memcpy(b, &i_max, 4);
            _regs[0xa] = b[0];
            _regs[0xb] = b[1];
            _regs[1] = 10;
        } else if (_regs[1] == 11 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            float p = v;
            b[0] = _regs[5];
            b[1] = _regs[6];
            memcpy(&v, b, 4);
            float i = v;
            b[0] = _regs[7];
            b[1] = _regs[8];
            memcpy(&v, b, 4);
            float d = v;
            b[0] = _regs[9];
            b[1] = _regs[0xa];
            memcpy(&v, b, 4);
            float i_min = v;
            b[0] = _regs[0xb];
            b[1] = _regs[0xc];
            memcpy(&v, b, 4);
            float i_max = v;
            apc.gain(p, i, d);
            apc.integral_range(i_min, i_max);
            _regs[1] = 0;
        }
    } break;
#if 0 
    case 0x06 /* APC Period */: {
        if (_regs[1] == 1 /* READ */) {
            _regs[2] = apc.period();
            _regs[1] = 1;
        } else if (_regs[1] == 2 /* WRITE */) {
            apc.period(_regs[3]);
            _regs[1] = 0;
        }
    } break;
    case 0x07: /* stage */ {
        if (_regs[1] == 2) {
            int t = _regs[3];
            apc.stage(t);
        } else if (_regs[1] == 1) {
            _regs[2] = apc.stage();
            _regs[1] = 1;
        }
    } break;
#endif
    case 0x08 /* APC-SOA.Service */: {
        if (_regs[1] == 1 /* READ */) {
            _regs[2] = apc_soa.active();
            _regs[1] = 1;
        } else if (_regs[1] == 2 /* WRITE */) {
            apc_soa.active((bool)_regs[3]);
            _regs[1] = 0;
        }
    } break;
   case 0x09 /* APC-SOA Target */: {
        if (_regs[1] == 1 /* READ */) {
            float v = apc_soa.target();
            uint16_t b[2];
            memcpy(b, &v, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            _regs[1] = 2;
        } else if (_regs[1] == 3 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            apc_soa.target(v);
            _regs[1] = 0;
        }
    } break; 
    case 0x0A /* APC-SOA PID */: {
        if (_regs[1] == 1 /* READ */) {
            float p = apc_soa.gain_P();
            uint16_t b[2];
            memcpy(b, &p, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            float i = apc_soa.gain_I();
            memcpy(b, &i, 4);
            _regs[4] = b[0];
            _regs[5] = b[1];
            float d = apc_soa.gain_D();
            memcpy(b, &d, 4);
            _regs[6] = b[0];
            _regs[7] = b[1];
            float i_min = apc_soa.integral_MIN();
            memcpy(b, &i_min, 4);
            _regs[8] = b[0];
            _regs[9] = b[1];
            float i_max = apc_soa.integral_MAX();
            memcpy(b, &i_max, 4);
            _regs[0xa] = b[0];
            _regs[0xb] = b[1];
            _regs[1] = 10;
        } else if (_regs[1] == 11 /* WRITE */) {
            float v;
            uint16_t b[2];
            b[0] = _regs[3];
            b[1] = _regs[4];
            memcpy(&v, b, 4);
            float p = v;
            b[0] = _regs[5];
            b[1] = _regs[6];
            memcpy(&v, b, 4);
            float i = v;
            b[0] = _regs[7];
            b[1] = _regs[8];
            memcpy(&v, b, 4);
            float d = v;
            b[0] = _regs[9];
            b[1] = _regs[0xa];
            memcpy(&v, b, 4);
            float i_min = v;
            b[0] = _regs[0xb];
            b[1] = _regs[0xc];
            memcpy(&v, b, 4);
            float i_max = v;
            apc_soa.gain(p, i, d);
            apc_soa.integral_range(i_min, i_max);
            _regs[1] = 0;
        }
    } break;
    }
    return 0;
}
#elif defined(MCU_ABC)
int DDB::apc_x() { // uint16_t _9c00
    // utils::debug::printf("APC.\n");
    return 0;
}
#endif

#if defined(MCU_MAIN)
#if TRACE_TONE_EN    
int DDB::trace_tone_x() {
    // utils::debug::printf("trace_tone_x.\n");
    // _regs[2]: sub cmd, _regs[1]: payload size
    // switch (_regs[2]) {
    // case 0x01 /* Service */:
    //     if (_regs[1] == 1 /* READ */) {
    //         _regs[2] = trace_tone.active();
    //         _regs[1] = 1;
    //     } else if (_regs[1] == 2 /* WRITE */) {
    //         trace_tone.active((bool)_regs[3]);
    //         _regs[1] = 0;
    //     }
    //     break;
    // case 0x02 /* Target */:
    //     if (_regs[1] == 1 /* READ */) {
    //         float v = trace_tone.target();
    //         uint16_t b[2];
    //         memcpy(b, &v, 4);
    //         _regs[2] = b[0];
    //         _regs[3] = b[1];
    //         _regs[1] = 2;
    //     } else if (_regs[1] == 3 /* WRITE */) {
    //         float v;
    //         uint16_t b[2];
    //         b[0] = _regs[3];
    //         b[1] = _regs[4];
    //         memcpy(&v, b, 4);
    //         trace_tone.target(v);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x03 /* TEC PID */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         float p = trace_tone.gain_P();
    //         uint16_t b[2];
    //         memcpy(b, &p, 4);
    //         _regs[2] = b[0];
    //         _regs[3] = b[1];
    //         float i = trace_tone.gain_I();
    //         memcpy(b, &i, 4);
    //         _regs[4] = b[0];
    //         _regs[5] = b[1];
    //         float d = trace_tone.gain_D();
    //         memcpy(b, &d, 4);
    //         _regs[6] = b[0];
    //         _regs[7] = b[1];
    //         float i_min = trace_tone.integral_MIN();
    //         memcpy(b, &i_min, 4);
    //         _regs[8] = b[0];
    //         _regs[9] = b[1];
    //         float i_max = trace_tone.integral_MAX();
    //         memcpy(b, &i_max, 4);
    //         _regs[0xa] = b[0];
    //         _regs[0xb] = b[1];
    //         _regs[1] = 10;
    //     } else if (_regs[1] == 11 /* WRITE */) {
    //         float v;
    //         uint16_t b[2];
    //         b[0] = _regs[3];
    //         b[1] = _regs[4];
    //         memcpy(&v, b, 4);
    //         float p = v;
    //         b[0] = _regs[5];
    //         b[1] = _regs[6];
    //         memcpy(&v, b, 4);
    //         float i = v;
    //         b[0] = _regs[7];
    //         b[1] = _regs[8];
    //         memcpy(&v, b, 4);
    //         float d = v;
    //         b[0] = _regs[9];
    //         b[1] = _regs[0xa];
    //         memcpy(&v, b, 4);
    //         float i_min = v;
    //         b[0] = _regs[0xb];
    //         b[1] = _regs[0xc];
    //         memcpy(&v, b, 4);
    //         float i_max = v;
    //         trace_tone.gain(p, i, d);
    //         trace_tone.integral_range(i_min, i_max);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x06 /* TEC Period */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         _regs[2] = trace_tone.period();
    //         _regs[1] = 1;
    //     } else if (_regs[1] == 2 /* WRITE */) {
    //         trace_tone.period(_regs[3]);
    //         _regs[1] = 0;
    //     }
    //     break;
    // default:
    //     break;
    // }
    return 0;
}
#endif //TRACE_TONE_EN

#if defined (DEBUG_RTOS)
void DDB::print_RtosTask_status(){
    char tasks_buf[512];
    memset(tasks_buf, 0, 512);
    strcat((char *)tasks_buf, "Task_name\tStatus\tPrio\tStack\tID\r\n" );
    strcat((char *)tasks_buf, "---------------------------------------------\r\n");
    vTaskList((char *)(tasks_buf + strlen(tasks_buf)));
    strcat((char *)tasks_buf, "\r\n---------------------------------------------\r\n");
    strcat((char *)tasks_buf, "X: RUNNING, B: Blocked, R: Ready, D: Deleted, S: Suspended\r\n");
    debug_printf("%s",tasks_buf);
}
#endif  //DEBUG_RTOS

#endif //MCU_MAIN

#if HAS_WDT_BREATH
#if defined(MCU_MAIN)
int DDB::wdt(uint16_t _9c00) {
    switch (_regs[2]) {
        case 0x0001: /* enable */ {
            if (_regs[1] == 2) { //set
                bool en = _regs[3]==1;
                wdt_task.wdg_enable(en);
                wdt_task.init();
                _regs[1] = 0;
            } else if (_regs[1] == 1) { // get
                _regs[2] = wdt_task.wdg_enable();
                _regs[1] = 1;
            } 
        } break;
        default: {
            imc_master.forward_to_slave(_9c00);
        } break;
    }    
    return 0;
}
#elif defined(MCU_ABC)

int DDB::wdt(uint16_t _9c00) {
    switch (_regs[2]) {
        case 0x0100: /* enable */ {
            if (_regs[1] == 2) { //set
                bool en = _regs[3]==1;
                wdt_task.wdg_enable(en);
                wdt_task.init();
                _regs[1] = 0;
            } else if (_regs[1] == 1) { // get
                _regs[2] = wdt_task.wdg_enable();
                _regs[1] = 1;
            }
        } break;
        default: break;        
    }
    return 0;
}
#endif

#endif

} // namespace debug
} // namespace app
