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

#if defined(MCU_MAIN) 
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
#endif

namespace app {
namespace debug {

static bool global_ddb_put_flag = false;
static uint16_t global_ddb_put_val = 0;

uint16_t DDB::_regs[DDB::DDB_SIZE];

bool DDB::within(uint16_t addr) {
    return (addr >= DDB_BASEADDR) && (addr < DDB_BASEADDR + DDB_SIZE);
};

void DDB::write(uint16_t addr, uint16_t val) {
    if (DDB_BASEADDR != addr) {
        _regs[addr - DDB_BASEADDR] = val;
    } else {
        _regs[0] = 0x0203;
        global_ddb_put_val = val;
        global_ddb_put_flag = true; // MDIO stress-test
    }
};

uint16_t DDB::read(uint16_t addr) {
    uint16_t val = _regs[addr - DDB_BASEADDR];
    if (DDB_BASEADDR == addr) {
        DDB_STATUS status = static_cast<DDB_STATUS>(_regs[0] >> 8);
        if (DDB_STATUS::CMD_COMPLETED_SUCCEED == status ||
            DDB_STATUS::CMD_FAILED == status) {
            _regs[0] = 0x0001;
        }
    }
    return val;
}

void DDB::swap_big_endian_to_little(uint16_t addr, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        _regs[addr + i] = ((_regs[addr + i] & 0xff) << 8) | (_regs[addr + i] >> 8);
    }
}
void DDB::initialize(){
    _ddb_status = DDB_STATUS::IDLE;
    _ddb_msg = (uint8_t)DDB_IDLE_MESSAGE::READY_FOR_HOST_CMD;
    _regs[0] = 0x0001; // DDB Status: bit9-8=0b00 Idle, DDB Message:
                       // bit7-0=0b01 Ready for host command
}
int DDB::i2c1() {
    // utils::debug::printf("i2c1.\n");
    // int subcode = _regs[2];
    // uint8_t buf[16];
    // if (0x01 /* Tx */ == subcode) {
    //     size_t len = _regs[1] - 2;
    //     uint16_t addr = _regs[3];
    //     for (int i = 0; i < len; i++)
    //         buf[i] = (uint8_t)_regs[4 + i];
    //     i2cm1.tx(addr, buf, len);
    // } else if (0x02 /* Rx */ == subcode) {
    //     assert(_regs[1] == 3);
    //     uint16_t addr = _regs[3];
    //     size_t len = _regs[4];
    //     assert(len <= 16);
    //     i2cm1.rx(addr, buf, len);
    //     for (int i = 0; i < len; i++)
    //         _regs[2 + i] = buf[i];
    //     _regs[1] = len;
    // } else if (0x03 /* RRx */ == subcode) {
    //     assert(_regs[1] == 4);
    //     uint16_t addr = _regs[3];
    //     uint8_t reg = _regs[4];
    //     size_t len = _regs[5];
    //     assert(len <= 16);
    //     i2cm1.rrx(addr, reg, buf, len);
    //     for (int i = 0; i < len; i++)
    //         _regs[2 + i] = buf[i];
    //     _regs[1] = len;
    // } else {
    // }
    _regs[1] = 0;
    return 0;
}

#if defined(MCU_MAIN)
int DDB::spi() {
    // utils::debug::printf("SPI.\n");
    // int subcode = _regs[2];
    // uint8_t buf[16];
    // uint8_t rx_buf[16];
    // int port = _regs[3];
    // mcu::spi::SPI_NoIsrMaster *spi;
    // mcu::spi::SPI_NoIsrMaster spi0(pADI_SPI0);
    // mcu::spi::SPI_NoIsrMaster spi1(pADI_SPI1);
    // if (0 == port)
    //     spi = &spi0;
    // else
    //     spi = &spi1;

    // if (0x01 /* Tx */ == subcode) {
    //     size_t len = _regs[1] - 2;
    //     for (int i = 0; i < len; i++)
    //         buf[i] = (uint8_t)_regs[4 + i];
    //     spi->tx(buf, len);
    // } else if (0x02 /* Rx */ == subcode) {
    //     assert(_regs[1] == 3);
    //     size_t len = _regs[4];
    //     assert(len <= 16);
    //     spi->rx(buf, len);
    //     for (int i = 0; i < len; i++)
    //         _regs[2 + i] = buf[i];
    //     _regs[1] = len;
    // } else if (0x03 /* TRx */ == subcode) {
    //     size_t len = _regs[1] - 2;
    //     assert(len <= 16);
    //     for (int i = 0; i < len; i++)
    //         buf[i] = (uint8_t)_regs[4 + i];
    //     spi->xic(buf, rx_buf, len);
    //     for (int i = 0; i < len; i++)
    //         _regs[2 + i] = rx_buf[i];
    //     _regs[1] = len;
    // } else if (0x04 /* Configure */ == subcode) {
    //     if (3 == _regs[1]) {
    //         spi->configure(_regs[4]);
    //         _regs[1] = 0;
    //     } else {
    //         _regs[2] = spi->configure();
    //         _regs[1] = 1;
    //     }
    // } else if (0x05 /* Status */ == subcode) {
    //     _regs[2] = spi->status();
    //     _regs[1] = 1;
    // } else {
    // }
    _regs[1] = 0;
    return 0;
}
#else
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
    } else {
    }
    imc_master.mutex_release();
    return 0;
}
#else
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

#if defined(MCU_MAIN)
int DDB::din() {
    // utils::debug::printf("din.\n");
    int id = _regs[2];
    vio::DIO dio(static_cast<vio::DIO::ID>(id));
    _regs[3] = (uint16_t)dio.state();
    _regs[1] = 2;
    return 0;
}
#else
int DDB::din() {
    // utils::debug::printf("din, id=%d \n", _regs[2]);
    int id = _regs[2];
    mcu::gpio::Pin din(static_cast<mcu::gpio::ID>(id));
    _regs[3] = (uint16_t)din.state();
    _regs[1] = 2;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::dout() {
    // utils::debug::printf("dout.\n");
    int id = _regs[2];
    vio::DIO dio(static_cast<vio::DIO::ID>(id));
    app::vio::DIO::State sta;
    if (_regs[3])
        sta = app::vio::DIO::State::HIGH;
    else
        sta = app::vio::DIO::State::LOW;
    dio.state(sta);
    _regs[1] = 0;
    return 0;
}
#else
int DDB::dout() {
    // utils::debug::printf("dout, id=%d, state=%d\n", _regs[2], _regs[3]);
    int id = _regs[2];
    mcu::gpio::Pin din(static_cast<mcu::gpio::ID>(id));
    mcu::gpio::State sta;
    if (_regs[3])
        sta = mcu::gpio::State::HIGH;
    else
        sta = mcu::gpio::State::LOW;
    din.state(sta);
    _regs[1] = 0;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::ain() {
    // utils::debug::printf("ain.\n");
    int id = _regs[2];
    if (id < (int)app::vio::AIN::ID::ID_MAX) {
        app::vio::AIN ain(static_cast<app::vio::AIN::ID>(id));
        _regs[3] = ain.dval();
        float aval = ain.aval();
        memcpy(&_regs[4], &aval, sizeof(aval));
        _regs[1] = 4;
    } else {
        _regs[1] = 0;
    }
    return 0;
}
#else
int DDB::ain() {
    // utils::debug::printf("ain.\n");
    int id = _regs[2];
    if (id < (int)mcu::adc::ID::ID_MAX) {
        _regs[3] = mcu_adc.dval(id);
        float aval = mcu_adc.aval(id);
        memcpy(&_regs[4], &aval, sizeof(aval));
    } else {
    }
    _regs[1] = 4;
    return 0;
}
#endif

#if defined(MCU_MAIN)
int DDB::aout() {
    // utils::debug::printf("aout.\n");
    int id = _regs[2];
    if (id >= (int)app::vio::AOUT::ID::ID_MAX) {
        _regs[1] = 0;
        return 0;
    }
    app::vio::AOUT aout(static_cast<app::vio::AOUT::ID>(id));
    if (1 /* READ */ == _regs[1]) {
        uint16_t dval;
        float aval;
        aout.vals(dval, aval);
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
        aout.aval(v);
        _regs[1] = 0;
    } else {
        _regs[1] = 0;
    }
    return 0;
}
#else
int DDB::aout() {
    // utils::debug::printf("aout.\n");
    int id = _regs[2];
    int args = _regs[1];
    if (1 /* READ */ == _regs[1]) {
        if (id < (int)mcu::dac::ID::ID_MAX) {
            _regs[3] = mcu_vdac.dval(id);
            float aval = mcu_vdac.aval(id);
            memcpy(&_regs[4], &aval, sizeof(aval));
            _regs[1] = 4;
        } else if (id < (int)DDB::AOUT_ID::ABC_VGA_R) {
            _regs[3] = ad5668.dval(id - (int)mcu::dac::ID::ID_MAX);
            float aval = ad5668.aval(id - (int)mcu::dac::ID::ID_MAX);
            memcpy(&_regs[4], &aval, sizeof(aval));
            _regs[1] = 4;
        } else {
            _regs[3] = ad5274.dval();
            float aval = ad5274.aval();
            memcpy(&_regs[4], &aval, sizeof(aval));
            _regs[1] = 4;
        }
    } else if (2 /* DIGITAL WRITE */ == _regs[1]) {
        if (id < (int)mcu::dac::ID::ID_MAX) {
            uint16_t v = _regs[3];
            // utils::debug::printf("aout. v = %04x\n", v);
            mcu_vdac.dval(id, v);
        } else if (id < (int)DDB::AOUT_ID::ABC_VGA_R) {
            uint16_t v = _regs[3];
            // utils::debug::printf("aout. v = %04x\n", v);
            ad5668.dval(id - (int)mcu::dac::ID::ID_MAX, v);
        } else {
            uint16_t v = _regs[3];
            ad5274.dval(v);
        }
        _regs[1] = 0;
    } else if (3 /* ANALOG WRITE */ == _regs[1]) {
        if (id < (int)mcu::dac::ID::ID_MAX) {
            float v;
            memcpy(&v, &_regs[3], 4);
            // utils::debug::printf("aout. v = %f\n", v);
            mcu_vdac.aval(id, v);
        } else if (id < (int)DDB::AOUT_ID::ABC_VGA_R) {
            float v;
            memcpy(&v, &_regs[3], 4);
            // utils::debug::printf("aout. v = %f\n", v);
            ad5668.aval(id - (int)mcu::dac::ID::ID_MAX, v);
        } else {
            float v;
            memcpy(&v, &_regs[3], 4);
            ad5274.aval(v);
        }
        _regs[1] = 0;
    } else {
        _regs[1] = 0;
    }
    return 0;
}
#endif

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
    case 0x03 /* read */: {
        uint32_t addr = _regs[3];
        size_t len = _regs[4];
        s25fl064.hsread(addr << 8, (uint8_t *)&_regs[2], len);
        _regs[1] = ((len + 1) / 2);
    } break;
    case 0x04 /* program */: {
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
    case 0x07 /* erase dsp area */: { // 256 sectors, 4k bytes per sector
        int j = 0;
        for (int i = 0; i < 256; i++) {
            s25fl064.erase_sector(i);
            j++;
        }
    } break;
#if 0 // by hbhe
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

    case 0x0b /*nvr table crc cal, flag setting, nvr_crccal_flgaset */: {
        if (s25fl064.check_nvr_crc()) {
            uint8_t success = 0x5a;
            s25fl064.program(bd::flash::S25FL064::NVR_DATA_FLAG, &success, 1);
        }
    } break;
    case 0x0c /*cfg table crc cal, download flag setting*/: {
        uint8_t success = 0x5a;
        s25fl064.program(bd::flash::S25FL064::CFG_TABLE_DATA_FLAG, &success, 1);
    } break;
    case 0x0d /* check_dsp_crc */: {
        uint32_t len, crc_in_header, revision;
        // uint32_t start_addr = s25fl064.get_fw_start_address();
        uint8_t image = _regs[3];
        uint32_t start_addr = image == 0 ? bd::flash::S25FL064::DSP_FW_START_ADDR : bd::flash::S25FL064::DSP_FW_START_ADDR_2ND;
        s25fl064.read(start_addr, (uint8_t *)&len, 4);
        s25fl064.read(start_addr + 4, (uint8_t *)&crc_in_header, 4);
        s25fl064.read(start_addr + 8, (uint8_t *)&revision, 4);
        if (0 == revision) {
            app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&len, 4);
            app::ddm::DDM::changeDoubleWordOrder((uint8_t *)&crc_in_header, 4);
        }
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
        mcu_flash.mass_erase(bank);
        _regs[1] = 0;
    } break;
    default:
        break;
    }
    return 0;
}
#else
int DDB::flash() {
    // utils::debug::printf("flash.\n");
    switch (_regs[2]) {
    case 0x01 /* MCU Flash set running_flag */: {
        bool en = _regs[4]==1;
        uint16_t img_num = _regs[3];    
        if(img_num == 0)  mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, en);  // Image Running: Image A
        else mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, en);  // Image Running: Image A
        _regs[1] = 0;
    } break;
    case 0x02 /* MCU Flash set commit flag */: {
        bool en = _regs[4]==1;
        uint16_t img_num = _regs[3];
        if(img_num == 0)  mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, en);  // Image Running: Image A
        else mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, en);  // Image Running: Image A
        _regs[1] = 0;
    } break;
    case 0x03 /* MCU Flash set valid flag */: {
        bool en = _regs[4]==1;
        uint16_t img_num = _regs[3];
        if(img_num == 0)  mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A, en);  // Image Running: Image A
        else mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B, en);  // Image Running: Image A
        _regs[1] = 0;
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
        mcu_flash.mass_erase(bank);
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
#else
int DDB::dsp() {
    // utils::debug::printf("dsp.\n");
    return 0;
}
#endif

#if defined(MCU_ABC)
int DDB::abc(uint16_t _9c00) {
    // utils::debug::printf("ABC.\n");
    switch (_regs[2]) {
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
        if (_regs[1] == 2) {
            uint16_t sta = _regs[3];
#ifdef DEBUG
            abc_control._start_ticks = sys_hrc.current();
            utils::debug::printf("abc start...");
#endif
            for (int i = 0; i < 6; i++) {
                if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
                    if (sta & (1 << i)) {
                        abc_mzms[i].active(true);
                    } else {
                        abc_mzms[i].active(false);
                    }
                } else {
                    if (sta & (1 << i)) {
                        abc_mzms_bf[i].active(true);
                    } else {
                        abc_mzms_bf[i].active(false);
                    }
                }
            }
        } else if (_regs[1] == 1) {
            uint16_t sta = 0x0;
            for (int i = 0; i < 6; i++) {
                if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
                    if (abc_mzms[i].active()) {
                        sta |= 1 << i;
                    }
                } else {
                    if (abc_mzms_bf[i].active()) {
                        sta |= 1 << i;
                    }
                }
            }
            _regs[2] = sta;
            _regs[1] = 1;
        }
    } break;
    case 0x04: /* Polarity */ {
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int polarity = _regs[4] ? +1 : -1;
            abc_mzms[ph].polarity(polarity);
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].polarity() == 1 ? 1 : 0;
            _regs[1] = 1;
        }
    } break;
    case 0x05: /* Range */ {
        int ph = _regs[3];
        if (_regs[1] == 6) {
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
            if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
                abc_mzms[ph].range(out_min, out_max);
            } else {
                abc_mzms_bf[ph].range(out_min, out_max);
            }
        } else if (_regs[1] == 2) {
            float out_min, out_max;
            if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
                abc_mzms[ph].range(&out_min, &out_max);
            } else {
                abc_mzms_bf[ph].range(&out_min, &out_max);
            }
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
    case 0x06: /* Step */ {
        int ph = _regs[3];
        if (_regs[1] == 4) {
            float v;
            uint16_t b[2];
            b[0] = _regs[4];
            b[1] = _regs[5];
            memcpy(&v, b, 4);
            float step = v;
            abc_mzms_bf[ph].step(step);
        } else if (_regs[1] == 2) {
            float step;
            step = abc_mzms_bf[ph].step();
            uint16_t b[2];
            memcpy(b, &step, 4);
            _regs[2] = b[0];
            _regs[3] = b[1];
            _regs[1] = 2;
        }
    } break;
    case 0x07: /* Algorithm */ {
        if (_regs[1] == 2) {
            int algo = _regs[3];
            abc_control.algo(algo);
        } else if (_regs[1] == 1) {
            _regs[2] = abc_control.algo();
            _regs[1] = 1;
        }
    } break;
    case 0x08: /* Dither Phases */ {
        if (_regs[1] == 5) {
            int ch = _regs[3];
            int ph = _regs[4];
            int freq = _regs[5];
            int ampl = _regs[6];
            if (ch == 0)
                abc_servo.dither1(ph, freq, ampl);
            else
                abc_servo.dither2(ph, freq, ampl);
            _regs[1] = 0;
        } else if (_regs[1] == 2) {
            int ch = _regs[3];
            if (ch == 0)
                _regs[2] = abc_servo.dither1();
            else
                _regs[2] = abc_servo.dither2();
            _regs[1] = 1;
        }
    } break;
    case 0x09: /* Dither Enable */ {
        if (_regs[1] == 2) {
            int ena = _regs[3];
            abc_servo.enable_dither(ena);
        } else if (_regs[1] == 1) {
            _regs[2] = abc_servo.enable_dither();
            _regs[1] = 1;
        }
    } break;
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
    case 0x0b: /* current demod per phase */ {
        int ph = _regs[3];
        float curr_demod;
        if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
            curr_demod = abc_mzms[ph].curr_demod();
        } else {
            curr_demod = abc_mzms_bf[ph].curr_demod();
        }
        uint16_t b[2];
        memcpy(b, &curr_demod, 4);
        _regs[2] = b[0];
        _regs[3] = b[1];
        _regs[1] = 2;
    } break;
    case 0x0c: /* Method */ {
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int method = _regs[4];
            abc_mzms[ph].method(method);
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].method();
            _regs[1] = 1;
        }
    } break;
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
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int t = _regs[4];
            abc_mzms[ph].theta(t);
        } else if (_regs[1] == 2) {
            int ph = _regs[3];
            _regs[2] = abc_mzms[ph].theta();
            _regs[1] = 1;
        }
    } break;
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
    case 0x10: /* stage */ {
        if (_regs[1] == 3) {
            int ph = _regs[3];
            int t = _regs[4];
            abc_mzms[ph].stage(t);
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
        } else if (_regs[1] == 1) { /* stage_get_all */
            uint16_t sta = 0x0;
            for (int i = 0; i < 6; i++) {
                if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
                    if (abc_mzms[i].stage()) {
                        sta |= 1 << i;
                    }
                } else {
                    sta |= 1 << i; // abc_mzms_bf[i].stage();
                }
            }
            _regs[2] = sta;
            _regs[1] = 1;
        }
    } break;
    };
    return 0;
}
#else
int DDB::abc(uint16_t _9c00) {
    // utils::debug::printf("ABC.\n");
    imc_master.mutex_acquire();
    while (!imc_master.idle())
        ;
    for (int i = 0; i < _regs[1]; i++) {
        imc_master.regw(0x9c02 + i, _regs[2 + i]);
    }
    imc_master.regw(0x9c01, _regs[1]);
    imc_master.regw(0x9c00, _9c00);
    //    utils::rtos::delay(1000);
    while (imc_master.cip())
        ;
    int len = imc_master.regr(0x9c01);
    for (int i = 0; i < len; i++) {
        _regs[2 + i] = imc_master.regr(0x9c02 + i);
        // utils::debug::printf("regs[%04x] = %04x\n", 2 + i, _regs[2 + i]);
    }
    _regs[1] = len;
    imc_master.mutex_release();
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
    case 4: { // ITLA OIF RST
        app::vio::DIO itla_rst_n(app::vio::DIO::ID::ITLA_OIF_RST_N);
        if (1 == _regs[3]) {
            itla_rst_n.state(app::vio::DIO::State::HIGH);
        } else if (0 == _regs[3]) {
            itla_rst_n.state(app::vio::DIO::State::LOW);
        }
        _regs[1] = 0;
    } break;
    case 3: { // ITLA DIS
        app::vio::DIO itla_dis_n(app::vio::DIO::ID::ITLA_DIS);
        if (1 == _regs[3]) {
            itla_dis_n.state(app::vio::DIO::State::HIGH);
            sys_hrc.wait_us(1000 * 500);
            itla.write(0x32, 8); //soft enable
        } else if (0 == _regs[3]) {
            itla_dis_n.state(app::vio::DIO::State::LOW);
        }
        _regs[1] = 0;
    } break;    
    default: {
        _regs[1] = 0;
    } break;
    }
#endif
    return 0;
}
#else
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
    // case 0x01 /* TEC Service */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         _regs[2] = oc_cdm.tec.active();
    //         _regs[1] = 1;
    //     } else if (_regs[1] == 2 /* WRITE */) {
    //         oc_cdm.tec.active((bool)_regs[3]);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x02 /* TEC Target */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         float v = oc_cdm.tec.target();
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
    //         oc_cdm.tec.target(v);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x03 /* TEC PID */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         float p = oc_cdm.tec.gain_P();
    //         uint16_t b[2];
    //         memcpy(b, &p, 4);
    //         _regs[2] = b[0];
    //         _regs[3] = b[1];
    //         float i = oc_cdm.tec.gain_I();
    //         memcpy(b, &i, 4);
    //         _regs[4] = b[0];
    //         _regs[5] = b[1];
    //         float d = oc_cdm.tec.gain_D();
    //         memcpy(b, &d, 4);
    //         _regs[6] = b[0];
    //         _regs[7] = b[1];
    //         float i_min = oc_cdm.tec.integral_MIN();
    //         memcpy(b, &i_min, 4);
    //         _regs[8] = b[0];
    //         _regs[9] = b[1];
    //         float i_max = oc_cdm.tec.integral_MAX();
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
    //         oc_cdm.tec.gain(p, i, d);
    //         oc_cdm.tec.integral_range(i_min, i_max);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x06 /* TEC Period */: {
    //     if (_regs[1] == 1 /* READ */) {
    //         _regs[2] = oc_cdm.tec.period();
    //         _regs[1] = 1;
    //     } else if (_regs[1] == 2 /* WRITE */) {
    //         oc_cdm.tec.period(_regs[3]);
    //         _regs[1] = 0;
    //     }
    // } break;
    // case 0x07 /* TEC current PID outputs */: {
    //     float p = oc_cdm.tec.current_P();
    //     uint16_t b[2];
    //     memcpy(b, &p, 4);
    //     _regs[2] = b[0];
    //     _regs[3] = b[1];
    //     float i = oc_cdm.tec.current_I();
    //     memcpy(b, &i, 4);
    //     _regs[4] = b[0];
    //     _regs[5] = b[1];
    //     float d = oc_cdm.tec.current_D();
    //     memcpy(b, &d, 4);
    //     _regs[6] = b[0];
    //     _regs[7] = b[1];
    //     _regs[1] = 6;
    // } break;
    default: {
        imc_master.mutex_acquire();
        while (!imc_master.idle())
            ;
        for (int i = 0; i < _regs[1]; i++) {
            imc_master.regw(0x9c02 + i, _regs[2 + i]);
        }
        imc_master.regw(0x9c01, _regs[1]);
        imc_master.regw(0x9c00, _9c00);
        while (imc_master.cip())
            ;
        for (int i = 0; i < imc_master.regr(0x9c01); i++) {
            _regs[2 + i] = imc_master.regr(0x9c02 + i);
        }
        _regs[1] = imc_master.regr(0x9c01);
        imc_master.mutex_release();
    } break;
    }
    return 0;
}
#else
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
        }
    } break;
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
    default:
        _regs[1] = 0;
        break;
    }
#endif
    return 0;
}
#else
int DDB::ltc() {
    // utils::debug::printf("Ltc3884.\n");
    _regs[1] = 0;
    return 0;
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
            mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);  // Image Running: Image A
            mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);   // Image Committed: Image A 
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image

        } else if (mcu::flash::FLASH::IMAGE_NO::IMAGE_B == mcu_flash.image_running_at()) {
            mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);  // Image Running: Image B
            mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);   // Image Committed: Image B 
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            mcu_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image
        }
        // mcu_flash.erase_standby();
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
        uint32_t rawCrcVal = *((uint32_t *)(fwDownloadAddr - 4)); //tail in slave_bin
        uint32_t slave_len = fwDownloadAddr - mcu::flash::FLASH::INACTIVE_IMAGE_BASE - mcu::flash::FLASH::FW_BIN_TAIL_LEN;
        // uint16_t blockCount = 256;
        // uint64_t startAddr = mcu::flash::FLASH::INACTIVE_IMAGE_BASE;
        // uint32_t crcAccum = DEFAULT_CRC32_INIT_VALUE;
        // while (startAddr < (fwDownloadAddr - mcu::flash::FLASH::FW_BIN_TAIL_LEN)) {
        //     if (((fwDownloadAddr - mcu::flash::FLASH::FW_BIN_TAIL_LEN) - startAddr) >= blockCount) {
        //         crcAccum = Crc32(crcAccum, (uint8_t *)(startAddr), blockCount);
        //         startAddr += blockCount;
        //     } else {
        //         crcAccum = Crc32(crcAccum, (uint8_t *)(startAddr), (fwDownloadAddr - mcu::flash::FLASH::FW_BIN_TAIL_LEN) - startAddr);
        //         break;
        //     }
        // }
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
        mcu_flash.trial_run_first_flag_set();
        a_cfp2::trial_run_swap_flag = true;
        a_cfp2::trial_run_state_flag = true;
        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: running
        for (int i = 0; i < 10000; i++) {
        }
        NVIC_SystemReset();
    } break;

    case 5: {                   // run image B       
        mcu_flash.trial_run_first_flag_set();
        a_cfp2::trial_run_swap_flag = true;
        a_cfp2::trial_run_state_flag = true;
        mcu_flash.running_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image A: running
        for (int i = 0; i < 10000; i++) {
        }
        NVIC_SystemReset();
    } break;
    case 6: {                    // commit A
        // mcu_flash.k2b0_write(0); //after switch image A trial run, so commit need to set k2b0 to 0
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_A);
        mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);
        _regs[1] = 0;
    } break;
    case 7: {                    // commit B
        // mcu_flash.k2b0_write(0); //after switch image B trial run, so commit need to set k2b0 to 0
        mcu_flash.commit_image(mcu::flash::FLASH::IMAGE_NO::IMAGE_B);
        mcu_flash.commit_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);
        _regs[1] = 0;
    } break;
    case 8: { // current version
        auto ver_active = utils::version::Active_version();
        auto ver_inactive = utils::version::Inactive_version();
        _regs[2] = ver_active & 0xffff;
        _regs[3] = ver_active >> 16;
        _regs[4] = ver_inactive & 0xffff;
        _regs[5] = ver_inactive >> 16;
        _regs[1] = 4;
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
    default:
        break;
    }

    return ret;
}

int DDB::ABC_MCU() {
    switch (_regs[2]) {
    case 1: {
        mcu::gpio::ABC_Process_Lowpwr();
        _regs[1] = 0;
    } break;
    // case 2: {
    //     _regs[1] = 0;
    // } break;
    // case 3: {
    //     if(_regs[3])
    //         pADI_PLA->PLA_DIN0 = 1 << 13; //PlaDin(1 << 13);
    //     else
    //         pADI_PLA->PLA_DIN0 = 0;
    //     _regs[1] = 0;
    // } break;
    case 4: {//IMC_ABC_MCU::ABC_Mode_Switch(mode)
        // abc_tmr.setting(50);
        abc_servo.enable_iir(_regs[3] ? true : false); //mode:1- enable iir, 0-disable iir
        _regs[1] = 0;
    } break;
    default:
        _regs[1] = 0;
        break;
    }
    return 0;
}

#else
int DDB::upgrade() {
    // utils::debug::printf("Upgrade.\n");
    _regs[1] = 0;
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
#if 0    
    case 0x03 /* TEC PID */: {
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
    case 0x06 /* TEC Period */: {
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
    }
    return 0;
}
#else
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
#endif
#endif

/*
#if defined(MCU_MAIN)
int DDB::cfg_x() {
    // // utils::debug::printf("cfg_x.\n");
    // switch (_regs[2]) { // _regs[2]: sub cmd, _regs[1]: payload len
    // // integer
    // case app::debug::idx_rxLosSrc:
    // case app::debug::idx_dsp_use_channel_1:
    // case app::debug::idx_dsp_use_channel_2:
    // case app::debug::idx_dsp_mode:
    //     if (_regs[1] == 1) {
    //         switch (_regs[2]) {
    //         case app::debug::idx_rxLosSrc:
    //             _regs[2] = sys_ddm.rxLosSrc;
    //             break;
    //         case app::debug::idx_dsp_use_channel_1:
    //             _regs[2] = sys_ddm.dsp_use_channel_1;
    //             break;
    //         case app::debug::idx_dsp_use_channel_2:
    //             _regs[2] = sys_ddm.dsp_use_channel_2;
    //             break;
    //         case app::debug::idx_dsp_mode:
    //             _regs[2] = sys_ddm.dsp_mode;
    //             break;
    //         }
    //         _regs[1] = 1;
    //     } else if (_regs[1] == 2) {
    //         switch (_regs[2]) {
    //         case app::debug::idx_rxLosSrc:
    //             sys_ddm.rxLosSrc = _regs[3];
    //             break;
    //         case app::debug::idx_dsp_use_channel_1:
    //             sys_ddm.dsp_use_channel_1 = _regs[3];
    //             break;
    //         case app::debug::idx_dsp_use_channel_2:
    //             sys_ddm.dsp_use_channel_2 = _regs[3];
    //             break;
    //         case app::debug::idx_dsp_mode:
    //             sys_ddm.dsp_mode = _regs[3];
    //             break;
    //         }
    //         _regs[1] = 0;
    //     }
    //     break;

    // // float
    // case app::debug::idx_txK:
    // case app::debug::idx_txB:
    // case app::debug::idx_rxK:
    // case app::debug::idx_rxB:
    // case app::debug::idx_vccK:
    // case app::debug::idx_vccB:
    // case app::debug::idx_x6Param:
    // case app::debug::idx_x5Param:
    // case app::debug::idx_x4Param:
    // case app::debug::idx_x3Param:
    // case app::debug::idx_x2Param:
    // case app::debug::idx_x1Param:
    // case app::debug::idx_x0Param:
    //     if (_regs[1] == 1) {
    //         float v;
    //         switch (_regs[2]) {
    //         case app::debug::idx_txK:
    //             v = sys_ddm.txK;
    //             break;
    //         case app::debug::idx_txB:
    //             v = sys_ddm.txB;
    //             break;
    //         case app::debug::idx_rxK:
    //             v = sys_ddm.rxK;
    //             break;
    //         case app::debug::idx_rxB:
    //             v = sys_ddm.rxB;
    //             break;
    //         case app::debug::idx_vccK:
    //             v = sys_ddm.vccK;
    //             break;
    //         case app::debug::idx_vccB:
    //             v = sys_ddm.vccB;
    //             break;
    //         case app::debug::idx_x6Param:
    //             v = sys_ddm.x6Param;
    //             break;
    //         case app::debug::idx_x5Param:
    //             v = sys_ddm.x5Param;
    //             break;
    //         case app::debug::idx_x4Param:
    //             v = sys_ddm.x4Param;
    //             break;
    //         case app::debug::idx_x3Param:
    //             v = sys_ddm.x3Param;
    //             break;
    //         case app::debug::idx_x2Param:
    //             v = sys_ddm.x2Param;
    //             break;
    //         case app::debug::idx_x1Param:
    //             v = sys_ddm.x1Param;
    //             break;
    //         case app::debug::idx_x0Param:
    //             v = sys_ddm.x0Param;
    //             break;
    //         }
    //         uint16_t b[2];
    //         memcpy(b, &v, 4);
    //         _regs[2] = b[0];
    //         _regs[3] = b[1];
    //         _regs[1] = 2;
    //     } else if (_regs[1] == 3) {
    //         float v;
    //         uint16_t b[2];
    //         b[0] = _regs[3];
    //         b[1] = _regs[4];
    //         memcpy(&v, b, 4);
    //         switch (_regs[2]) {
    //         case app::debug::idx_txK:
    //             sys_ddm.txK = v;
    //             break;
    //         case app::debug::idx_txB:
    //             sys_ddm.txB = v;
    //             break;
    //         case app::debug::idx_rxK:
    //             sys_ddm.rxK = v;
    //             break;
    //         case app::debug::idx_rxB:
    //             sys_ddm.rxB = v;
    //             break;
    //         case app::debug::idx_vccK:
    //             sys_ddm.vccK = v;
    //             break;
    //         case app::debug::idx_vccB:
    //             sys_ddm.vccB = v;
    //             break;
    //         case app::debug::idx_x6Param:
    //             sys_ddm.x6Param = v;
    //             break;
    //         case app::debug::idx_x5Param:
    //             sys_ddm.x5Param = v;
    //             break;
    //         case app::debug::idx_x4Param:
    //             sys_ddm.x4Param = v;
    //             break;
    //         case app::debug::idx_x3Param:
    //             sys_ddm.x3Param = v;
    //             break;
    //         case app::debug::idx_x2Param:
    //             sys_ddm.x2Param = v;
    //             break;
    //         case app::debug::idx_x1Param:
    //             sys_ddm.x1Param = v;
    //             break;
    //         case app::debug::idx_x0Param:
    //             sys_ddm.x0Param = v;
    //             break;
    //         }
    //         _regs[1] = 0;
    //     }
    //     break;

    // default: {
    // } break;
    // }
    return 0;
}
#else
int DDB::cfg_x() {
    // utils::debug::printf("cfg_x.\n");
    return 0;
}
#endif

int DDB::log_x() {
    uint16_t idx, len;
    switch (_regs[2]) { // _regs[2]: sub cmd, _regs[1]: payload len
    case 0x01:
        for (int i = 0; i < logSize; i++) {
            _regs[i + 2] = *(logBuf + i);
        }
        _regs[1] = logSize; // len
        break;
    default:
        break;
    }
    return 0;
}
*/

#if defined MCU_ABC
void DDB::spin() {
    uint64_t epoch = epoch = ::sys_hrc.current();
    uint64_t span;
    uint16_t val;
    while (true) {
        if (global_ddb_put_flag) {
            val = global_ddb_put_val;
            global_ddb_put_flag = false;
            task_ddbg.cmdDecode(val);
        } else {
            utils::rtos::delay(1);
        }
    }
}

void DDB::cmdDecode(uint16_t val) {
    int ret = 0;
    switch ((DDB_CMD_CODE)val) {
    case DDB_CMD_CODE::I2C1:
        ret = i2c1();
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
    // case DDB_CMD_CODE::LOG:
    //     ret = log_x();
    //     break;
    case DDB_CMD_CODE::CDM:
        ret = cdm(val);
        break;
    case DDB_CMD_CODE::LTC:
        ret = ltc();
        break;
    case DDB_CMD_CODE::UPGRADE:
        ret = upgrade();
        break;
    case DDB_CMD_CODE::ABC_MCU:
        ret = ABC_MCU();
        break;
    default:
        ret = -1;
    }
    if (ret > 0) {
        _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) |
                    ((uint8_t)DDB_CF_MESSAGE::CMD_EXEC_ERR);
    } else if (ret < 0) {
        _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) |
                    ((uint8_t)DDB_CF_MESSAGE::UNKNOWN_CMD);
    } else {
        _regs[0] = ((uint8_t)DDB_STATUS::CMD_COMPLETED_SUCCEED << 8) |
                    ((uint8_t)DDB_CCS_MESSAGE::NO_SPECIFIC_MSG);
    }
}

DDB::DDB()
    : utils::ActiveObject{"DDB", osPriorityISR, DDB_STACKSIZE}
    //,_mq{1, 2, nullptr} 
{
    initialize();
}
#else
void DDB::cmdDecode(uint16_t val) {
    if (CRC_EN) {
        uint16_t len = _regs[1] + 2;
        uint32_t crc_accum = DEFAULT_CRC32_INIT_VALUE;
        for (int i = 0; i < len; i++) {
            crc_accum = Crc32_16bit(crc_accum, _regs, len);
        }
        if (((crc_accum & 0xFFFF) == _regs[len - 1]) && ((crc_accum >> 16) == _regs[len - 2])) { // CRC consistence
            crcConsist = true;
        } else {
            crcConsist = false;
        }
    }
    if (crcConsist) {
        _regs[0] = ((uint8_t)DDB_STATUS::CMD_IN_PROGRESS << 8) | ((uint8_t)DDB_CIP_MESSAGE::CMD_EXEC);
        int ret = 0;
        switch ((DDB_CMD_CODE)val) {
        case DDB_CMD_CODE::I2C1:
            ret = i2c1();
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
#if TRACE_TONE_EN
        case DDB_CMD_CODE::TRACE_TONE:
            ret = trace_tone_x();
            break;
#endif
        // case DDB_CMD_CODE::CFG:
        //     ret = cfg_x();
        //     break;
        // case DDB_CMD_CODE::LOG:
        //     ret = log_x();
        //     break;
        case DDB_CMD_CODE::CDM:
            ret = cdm(val);
            break;
        case DDB_CMD_CODE::LTC:
            ret = ltc();
            break;
        default:
            ret = -1;
        }
        if (ret > 0) {
            _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) |
                       ((uint8_t)DDB_CF_MESSAGE::CMD_EXEC_ERR);
        } else if (ret < 0) {
            _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) |
                       ((uint8_t)DDB_CF_MESSAGE::UNKNOWN_CMD);
        } else {
            _regs[0] = ((uint8_t)DDB_STATUS::CMD_COMPLETED_SUCCEED << 8) |
                       ((uint8_t)DDB_CCS_MESSAGE::NO_SPECIFIC_MSG);
        }
    } else {
        _regs[0] = ((uint8_t)DDB_STATUS::CMD_FAILED << 8) | ((uint8_t)DDB_CF_MESSAGE::CRC_ERR);
    }
}

DDB::DDB()
    : utils::ActiveObject{"DDB", osPriorityRealtime, DDB_STACKSIZE}
    //,_mq{1, 2, nullptr} 
{
    initialize();
}

void DDB::spin() {
    uint64_t epoch = epoch = ::sys_hrc.current();
    uint64_t span;
    uint16_t val;
    while (true) {
        if (global_ddb_put_flag) {
            val = global_ddb_put_val;
            global_ddb_put_flag = false;
            sys_ddbg.cmdDecode(val);
        } else {
            utils::rtos::delay(1);
        }
    }
}

#endif
} // namespace debug
} // namespace app
