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
* either expressly, by implication, inducement, edisable_cs()pel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/
#include <cstring>
#include "prj_common.h"
#include "bd_s25fl064.h"
#include "util_crc.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_rtos.h"
#include "mcu_flash.h"

#include "app_msa.h"


namespace bd {
namespace flash {

MODE2CFGADDR mode_cfg_addr[] ={
    {ec::dsp::dsp_mode::CANOPUS_MODE_200G_QPSK, bd::flash::S25FL064::CFG_ADDR_C_200G_QPSK},
    {ec::dsp::dsp_mode::CANOPUS_MODE_200G_16QAM_PS, bd::flash::S25FL064::CFG_ADDR_C_200G_16QAM_PS},
    {ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_SDFEC, bd::flash::S25FL064::CFG_ADDR_C_400G_16QAM_SDFEC},
    {ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_67Gbd, bd::flash::S25FL064::CFG_ADDR_C_400G_16QAMps_67Gbd},
    {ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAMps_69Gbd, bd::flash::S25FL064::CFG_ADDR_C_400G_16QAMps_69Gbd},
    {ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_400GE, bd::flash::S25FL064::CFG_ADDR_C_400G_16QAM_ZR_400GE},
    {ec::dsp::dsp_mode::CANOPUS_MODE_400G_16QAM_ZR_4x100GE, bd::flash::S25FL064::CFG_ADDR_C_400G_16QAM_ZR_4x100GE},
    {ec::dsp::dsp_mode::CANOPUS_MODE_300G_16QAMps, bd::flash::S25FL064::CFG_ADDR_C_300G_16QAMps},

    {ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_ZR, bd::flash::S25FL064::CFG_ADDR_D_400G_16QAM_ZR},
    {ec::dsp::dsp_mode::DENEB_MODE_100G_QPSK_OpenZR_Plus, bd::flash::S25FL064::CFG_ADDR_D_100G_QPSK_OpenZR_Plus},
    {ec::dsp::dsp_mode::DENEB_MODE_200G_QPSK_OpenZR_Plus, bd::flash::S25FL064::CFG_ADDR_D_200G_QPSK_OpenZR_Plus},
    {ec::dsp::dsp_mode::DENEB_MODE_300G_8QAM_OpenZR_Plus, bd::flash::S25FL064::CFG_ADDR_D_300G_8QAM_OpenZR_Plus},
    {ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_OpenZR_Plus, bd::flash::S25FL064::CFG_ADDR_D_400G_16QAM_OpenZR_Plus},
    {ec::dsp::dsp_mode::DENEB_MODE_100G_QPSK_OpenRoadm, bd::flash::S25FL064::CFG_ADDR_D_100G_QPSK_OpenRoadm},
    {ec::dsp::dsp_mode::DENEB_MODE_200G_16QAM_OpenRoadm, bd::flash::S25FL064::CFG_ADDR_D_200G_16QAM_OpenRoadm},
    {ec::dsp::dsp_mode::DENEB_MODE_200G_QPSK_OpenRoadm, bd::flash::S25FL064::CFG_ADDR_D_200G_QPSK_OpenRoadm},
    {ec::dsp::dsp_mode::DENEB_MODE_300G_8QAM_OpenRoadm, bd::flash::S25FL064::CFG_ADDR_D_300G_8QAM_OpenRoadm},
    {ec::dsp::dsp_mode::DENEB_MODE_400G_16QAM_OpenRoadm, bd::flash::S25FL064::CFG_ADDR_D_400G_16QAM_OpenRoadm},
};


S25FL064::S25FL064(mcu::spi::SPI_BasicMaster &spi, utils::rtos::mutex &mutex, mcu::gpio::ID cs_id) : _spi{spi}, _mutex{mutex}, _cs{cs_id}{}

bool S25FL064::erase_sector(U32 index) {
#if !HAS_S25FL064
    return 0;
#endif

    _mutex.acquire(osWaitForever);

    U32 address = index * SECTOR_SIZE;

    bool success = address < SIZE;

    if (success) {
        wait_wip();

        enable_write();

        // Place the address in big-endian byte order. Bits 23-0. Upper byte is
        // not used.
        _preamble.tx.word = __builtin_bswap32(address);

        _preamble.tx.bytes[0] = SECTOR_ERASE;

        // SPI transaction to perform the program.
        _cs.state(mcu::gpio::State::LOW);
        sys_hrc.wait_us(1000); // 1000us
        tx(_preamble.tx.bytes, 4);
        sys_hrc.wait_us(1000); // 1000us
        _cs.state(mcu::gpio::State::HIGH);


        wait_wip();
    }


    _mutex.release();

    return success;
}

U32 S25FL064::program(U32 address, const U8 *data, U32 count) {
#if !HAS_S25FL064
    return 0;
#endif
    _mutex.acquire(osWaitForever);

    _faults = 0;

    U32 total = 0;

    if (address + count >= SIZE) {

        _mutex.release();
       
        return -1;
    }

    while (count && !_faults) {
        U32 subcount = program_page(address, data, count);

        total += subcount;
        count -= subcount;
        data += subcount;
        address += subcount;
    }
    _mutex.release();
    return total;
}

U32 S25FL064::read(U32 address, U8 *data, U32 count) {
#if !HAS_S25FL064
    return 0;
#endif
    _mutex.acquire(osWaitForever);

    // Place the address in big-endian byte order. Bits 23-0. Upper byte is not
    // used.
    _preamble.tx.word = __builtin_bswap32(address); //high-24bits:addr in big-order
    _preamble.tx.bytes[0] = READ_DATA;              //low-8bits: func-code

    // SPI transaction to perform the program.
    _cs.state(mcu::gpio::State::LOW);
    //sys_hrc.wait_us(100);
    tx(_preamble.tx.bytes, 4);
    //sys_hrc.wait_us(100);
    rx(data, count);
    //sys_hrc.wait_us(100);
    _cs.state(mcu::gpio::State::HIGH);


    _mutex.release();

    return count;
}
//high-speed read
U32 S25FL064::hsread(U32 address, U8 *data, U32 count) { 
#if !HAS_S25FL064
    return 0;
#endif
    _mutex.acquire(osWaitForever);

    // Place the address in big-endian byte order. Bits 23-0. Upper byte is not
    // used.
    _preamble.tx.word = __builtin_bswap32(address); //high-24bits:addr in big-order
    _preamble.tx.bytes[0] = READ_DATA_FAST;         //low-8bits: func-code
    U8 dummy[5] = {0};                              
    memcpy(dummy, _preamble.tx.bytes, 4);           //39-16bits=addr,15-8=func,7:0=0

    // SPI transaction to perform the program.
    _cs.state(mcu::gpio::State::LOW);
    tx(dummy, 5);
    rx(data, count);
    _cs.state(mcu::gpio::State::HIGH);
    _mutex.release();

    return count;
}

void S25FL064::wait_wip(){ //TODO: Timeout
#if !HAS_S25FL064
    return;
#endif
    while(wip()){       
        sys_hrc.wait_us(1000); // 1ms, 1000us
    }
}

bool S25FL064::wip(void) {
    _preamble.tx.bytes[0] = READ_STATUS;
    _cs.state(mcu::gpio::State::LOW);
    tx(_preamble.tx.bytes, 2);
    rx(_preamble.rx.bytes, 2);
    _cs.state(mcu::gpio::State::HIGH);
    return _preamble.rx.bytes[1] & STATUS_WRITE_IN_PROGRESS;
}

U8 S25FL064::status(void) {
    _preamble.tx.bytes[0] = READ_STATUS;
    trx(_preamble.tx.bytes, 2, _preamble.rx.bytes, 2);
    return _preamble.rx.bytes[1];
}

U8 S25FL064::configuration(void) {
    _preamble.tx.bytes[0] = READ_CONFIGURATION;
    _cs.state(mcu::gpio::State::LOW);
    tx(_preamble.tx.bytes, 2);
    rx(_preamble.rx.bytes, 2);
    _cs.state(mcu::gpio::State::HIGH);
    return _preamble.rx.bytes[1];
}

void S25FL064::configuration(U8 config) {
    U8 sta = status();

    enable_write();

    _preamble.tx.bytes[0] = WRITE_STATUS;
    _preamble.tx.bytes[1] = sta;
    _preamble.tx.bytes[2] = config;
    _cs.state(mcu::gpio::State::LOW);
    tx(_preamble.tx.bytes, 3);
    _cs.state(mcu::gpio::State::HIGH);
}

void S25FL064::enable_write(void) {
    _preamble.tx.bytes[0] = WRITE_ENABLE;
    _cs.state(mcu::gpio::State::LOW);
    tx(_preamble.tx.bytes, 1);
    _cs.state(mcu::gpio::State::HIGH);
    while (!(status() & STATUS_WRITE_ENABLED)) 
        ;
}

void S25FL064::id(U8 *id) {
    _preamble.tx.bytes[0] = READ_IDENTIFICATION;
//    _cs.state(mcu::gpio::State::LOW);
    trx(_preamble.tx.bytes, 1, id, 4);
//    _cs.state(mcu::gpio::State::HIGH);
}

U32 S25FL064::program_page(U32 address, const U8 *data, U32 count) {
#if !HAS_S25FL064
    return 0;
#endif
    // Number of bytes from the current address to the end of the page. This the
    // maximum number of bytes that can be written in a single program command.
    U32 subcount = PAGE_SIZE - (address & PAGE_MASK);

    // Do not write too much data. The number remaining may not extend to the
    // end of the page.
    if (subcount > count) {
        subcount = count;
    }
    wait_wip();
    enable_write();

    // Place the address in big-endian byte order. Bits 23-0. Upper byte is not
    // used.
    _preamble.tx.word = __builtin_bswap32(address);
    _preamble.tx.bytes[0] = PAGE_PROGRAM;

    // SPI transaction to perform the program.
    _cs.state(mcu::gpio::State::LOW);
    //sys_hrc.wait_us(1000); // 100us
    tx(_preamble.tx.bytes, 4);
    //sys_hrc.wait_us(1000); // 100us
    tx(data, subcount);
    //sys_hrc.wait_us(1000); // 100us
    _cs.state(mcu::gpio::State::HIGH);

    static const U32 DELAY = 1;
    U32 elapsed = 0;

    while (!_faults) {
        //        utils::rtos::delay(DELAY);
        elapsed += DELAY;

        if (wip() == false) {
            break;
        }

        if (elapsed > MAXIMUM_PAGE_PROGRAM_PERIOD) {
            //            mark(Fault::WIP_TIMEOUT);

            break;
        }
    }

    if (_faults) {
        subcount = 0;
    }

    return subcount;
}

int S25FL064::tx(const uint8_t *data, size_t len) {
#if !HAS_S25FL064
    return -1;
#endif
    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | 
                    BITM_SPI_CTL_TIM | BITM_SPI_CTL_SPIEN); //CPOL=0,CPHA=0
    _spi.tx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
    return 0;
}

int S25FL064::rx(uint8_t *data, size_t len) {
#if !HAS_S25FL064
    return -1;
#endif
    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | 
                BITM_SPI_CTL_TIM | BITM_SPI_CTL_SPIEN); //CPOL=0,CPHA=0
    _spi.rx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
    return 0;
}

int S25FL064::trx(const uint8_t *tx_data, size_t tx_len, uint8_t *rx_data, size_t rx_len) {
#if !HAS_S25FL064
    return -1;
#endif    
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | 
                BITM_SPI_CTL_TIM | BITM_SPI_CTL_SPIEN); //CPOL=0,CPHA=0
    _cs.state(mcu::gpio::State::LOW);
    if (tx_data && 0 != tx_len)
        _spi.tx(tx_data, tx_len);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | 
                    BITM_SPI_CTL_TIM | BITM_SPI_CTL_SPIEN); //CPOL=0,CPHA=0
    if (rx_data && 0 != rx_len)
        _spi.rx(rx_data, rx_len);
    _cs.state(mcu::gpio::State::HIGH);
    return 0;
}
//for dsp fw load
uint32_t S25FL064::get_fw_start_address() {
#if !HAS_S25FL064
    return 0;
#endif

    if (DSP_IMAGE_ID_A == sys_msa.CURRENT_DSP_IMAGE_ID()) {
        return DSP_FW_START_ADDR;
    } else {
        return DSP_FW_START_ADDR_2ND;
    }
}
//for dsp oha fw load
uint32_t S25FL064::get_oha_fw_start_address(uint16_t *img_id) {
#if !HAS_S25FL064
    return 0;
#endif
    uint32_t active_dsp_fw_id = 0;
    uint32_t inactive_dsp_fw_id = 0;
    uint32_t active_dsp_fw_addr, inactive_dsp_fw_addr;
    if(get_fw_start_address() == DSP_FW_START_ADDR) {
        active_dsp_fw_id = DSP_IMAGE_ID_A;
        inactive_dsp_fw_id = DSP_IMAGE_ID_B;
        active_dsp_fw_addr = DSP_FW_START_ADDR;
        inactive_dsp_fw_addr = DSP_FW_START_ADDR_2ND;
    } else {
        active_dsp_fw_id = DSP_IMAGE_ID_B;
        inactive_dsp_fw_id = DSP_IMAGE_ID_A;
        active_dsp_fw_addr = DSP_FW_START_ADDR_2ND;
        inactive_dsp_fw_addr = DSP_FW_START_ADDR;
    }

    uint32_t active_dsp_fw_length = get_dsp_fw_image_length(active_dsp_fw_id);
    uint32_t inactive_dsp_fw_length = get_dsp_fw_image_length(inactive_dsp_fw_id);

    if(active_dsp_fw_length > DSP_OHA_OFFSET && active_dsp_fw_length != 0xffffffff) {
        *img_id = active_dsp_fw_id;
        return active_dsp_fw_addr + DSP_OHA_OFFSET + DSP_HEADER_LEN;
    } else if (inactive_dsp_fw_length > DSP_OHA_OFFSET && inactive_dsp_fw_length != 0xffffffff) {
        *img_id = inactive_dsp_fw_id;
        return inactive_dsp_fw_addr + DSP_OHA_OFFSET + DSP_HEADER_LEN;
    }
    *img_id = 2;
    return 0xffffffff; // no oha image
}
// to store new dsp fw
uint32_t S25FL064::get_fw_stored_address() {
#if !HAS_S25FL064
    return 0;
#endif
    #if 0
    if(0xffffffff == get_dsp_fw_image_ver(sys_msa.CURRENT_DSP_IMAGE_ID())) { //current id has no available image
        return DSP_IMAGE_ID_A == sys_msa.CURRENT_DSP_IMAGE_ID()? DSP_FW_START_ADDR: DSP_FW_START_ADDR_2ND; // stored in current id
    } else {
        return DSP_IMAGE_ID_A == sys_msa.CURRENT_DSP_IMAGE_ID()? DSP_FW_START_ADDR_2ND: DSP_FW_START_ADDR;  // stored in inactive id
    }
    #endif
    
    return mcu::flash::FLASH::IMAGE_NO::IMAGE_A == mcu_flash.image_running_at() ? DSP_FW_START_ADDR_2ND: DSP_FW_START_ADDR; //stored in inactive image

}
//Image id 0: A, 1:B
uint32_t S25FL064::get_dsp_fw_image_ver(uint16_t id) { 
    uint32_t ver;
    if(DSP_IMAGE_ID_A == id) {
        hsread(DSP_FW_START_ADDR + 8, (uint8_t *)&ver, 4);
    } else {
        hsread(DSP_FW_START_ADDR_2ND + 8, (uint8_t *)&ver, 4);
    }
    return ver;
}
//Image id 0: A, 1:B
uint32_t S25FL064::get_dsp_fw_image_length(uint16_t id) { 
    uint32_t len;
    if(DSP_IMAGE_ID_A == id) {
        hsread(DSP_FW_START_ADDR, (uint8_t *)&len, 4);
    } else {
        hsread(DSP_FW_START_ADDR_2ND, (uint8_t *)&len, 4);
    }
    return len;
}

//Image id 0: A, 1:B
uint32_t S25FL064::get_dsp_fw_encrypt_type(uint16_t id) { 
    uint32_t encrypt_type;
    if(DSP_IMAGE_ID_A == id) {
        hsread(DSP_FW_START_ADDR + 12, (uint8_t *)&encrypt_type, 4);
    } else {
        hsread(DSP_FW_START_ADDR_2ND + 12, (uint8_t *)&encrypt_type, 4);
    }
    return encrypt_type;
}

bool S25FL064::dsp_fw_is_encrypt(uint16_t id) {
    return DSP_ENCRYPT_FLAG_VAL == get_dsp_fw_encrypt_type(id);
}
bool S25FL064::dsp_AB_encrypt_type_is_diff() {
    bool imgA_is_encrypt = s25fl064.dsp_fw_is_encrypt(bd::flash::S25FL064::DSP_IMAGE_ID_A);
    bool imgB_is_encrypt = s25fl064.dsp_fw_is_encrypt(bd::flash::S25FL064::DSP_IMAGE_ID_B);
    return imgA_is_encrypt != imgB_is_encrypt;
}
bool S25FL064::dsp_fw_is_valid(uint16_t id) {
    if(0xffffffff == get_dsp_fw_image_ver(id)) {
        return false;
    }
    #if HAS_DSP_FW_TYPE_CHECK
    // uint8_t dsp_fw_type = dsp_fw_is_encrypt(id)? 1: 0;
    // if (mcu_flash.dsp_encryption_type() != dsp_fw_type) {
    if (0 == mcu_flash.dsp_encryption_type()  && dsp_fw_is_encrypt(id)) { //non-encrypt dsp is not allowed to load encryption dsp fw 
        return false;
    }
    #endif
    return true;
}
// erase to store new dsp fw
bool S25FL064::erase_stored_fw_image(uint32_t siz) {
#if !HAS_S25FL064
    return 0;
#endif
    uint32_t start_addr = get_fw_stored_address();
    // uint32_t start_addr = (get_fw_start_address() == DSP_FW_START_ADDR) ? DSP_FW_START_ADDR_2ND : DSP_FW_START_ADDR;
    int start_sector = start_addr / SECTOR_SIZE;
    int siz_sectors = (siz + SECTOR_SIZE - 1) / SECTOR_SIZE;
    for (int i = 0; i < siz_sectors; i++) {
        erase_sector(start_sector + i);
    }
    return true;
}

uint32_t S25FL064::get_mode_cfg_address(ec::dsp::dsp_mode mode) {
#if !HAS_S25FL064
    return 0;
#endif
    if (mode < ec::dsp::dsp_mode::MODE_MAX) {
        for (int i = 0; i < (sizeof(mode_cfg_addr) / sizeof(MODE2CFGADDR)); i++) {
            if (mode == mode_cfg_addr[i].mode) {
                return mode_cfg_addr[i].cfg_addr;
            }
        }
    }
    return mode_cfg_addr[0].cfg_addr;   //default mode
}


bool S25FL064::check_nvr_crc() {
    uint32_t crcAccum = DEFAULT_CRC32_INIT_VALUE;
    uint32_t crcRes;
    uint8_t buf[64];
    for (int i = 0; i < 8; i++) {
        read(bd::flash::S25FL064::NVR_DATA_ADDR + i * 64, buf, 64);
        crcAccum = Crc32(crcAccum, buf, 64);
    }
    // read(bd::flash::S25FL064::NVR_DATA_CRC, (uint8_t *)&crcRes, 4);
    read(NVR_FLAGS_ADDR + NVR_DATA_CRC, (uint8_t *)&crcRes, 4);
    return crcRes == crcAccum;
}

bool S25FL064::check_usernvr_crc(uint16_t data_len) {
    if (data_len >256) return false;
    uint16_t crcAccum = DEFAULT_CRC16_INIT_VALUE;
    uint16_t crcRes;
    uint8_t buf[64];
    for (int i = 0; i < 4; i++) {
        if(data_len > 64) {
            read(bd::flash::S25FL064::USER_NVR_ADDR + i * 64, buf, 64);
            crcAccum = Crc16(crcAccum, buf, 64, false);
        } else {
            read(bd::flash::S25FL064::USER_NVR_ADDR + i * 64, buf, data_len);
            crcAccum = Crc16(crcAccum, buf, data_len, true);
            break;
        }
        data_len -=64;
    }
    // read(bd::flash::S25FL064::NVR_DATA_CRC, (uint8_t *)&crcRes, 4);
    read(NVR_FLAGS_ADDR + USERNVR_DATA_CRC, (uint8_t *)&crcRes, 2);
#ifdef DEBUG    
    utils::debug::printf("crcRes: 0x%x, crcAccum: 0x%x\n",crcRes,crcAccum);
#endif
    return crcRes == crcAccum;
}


uint32_t S25FL064::crc32(uint32_t start_addr, size_t len) {
    uint32_t crcAccum = DEFAULT_CRC32_INIT_VALUE;
    uint8_t buf[256];
    size_t i = 0;

    while (i < len) {
        if (len - i >= 256) {
            hsread(start_addr + i, buf, 256);
            crcAccum = Crc32(crcAccum, buf, 256);
            i += 256;
        } else if (len - i) {
            hsread(start_addr + i, buf, len - i);
            crcAccum = Crc32(crcAccum, buf, len - i);
            break;
        }
    }
    return crcAccum;
}
//status:1:Done, 0:none
void S25FL064::record_vga_calib_log(uint8_t status, uint8_t vga_type, uint16_t dsp_mode) {
    // typedef struct {
    //     uint16_t status : 2; // 0b11:none, 0b00: success, 0b01:lock_fail, 0b10:check_fail
    //     uint16_t demodfactor_update_flag : 1;
    //     uint16_t phase : 1;  //0:child, 1:parent
    //     uint16_t reserved : 4;
    //     uint16_t dspmode : 8;    
    // } CALIB_VGA_LOG;
    // CALIB_VGA_LOG vga_log;
    // memset(&vga_log, 0, sizeof(vga_log));
    // vga_log.status = status;
    // vga_log.demodfactor_update_flag = demodfactor_update_flag;
    // vga_log.phase = vga_type;
    // vga_log.dspmode = sys_ddm.ddm_common_inram.dsp_mode;
    // uint16_t log_offset = sys_ddm.ddm_common_inram.dsp_mode * 4 + vga_type*2 + bd::flash::S25FL064::VGA_CALIB_C_200G_QPSK_CHILD;
    // s25fl064.sector_flags_write(log_offset, 
    //                             (uint8_t*)&vga_log, 
    //                             sizeof(vga_log),  
    //                             bd::flash::S25FL064::VGA_CALIB_STATUS_BASEADDR,
    //                             bd::flash::S25FL064::VGA_CALIB_STAT_BUF_NUM);
    
    uint16_t status_sum_offset = 0 ==vga_type? bd::flash::S25FL064::VGA_CALIB_STATUS_CHILD_SUM: bd::flash::S25FL064::VGA_CALIB_STATUS_PARENT_SUM;
    uint16_t old_status;
    read(bd::flash::S25FL064::VGA_CALIB_STATUS_BASEADDR + status_sum_offset, (uint8_t *)&old_status, sizeof(old_status));
    if(0xffff == old_status) {
        old_status = 0;
    }
    bool cali_flag = 1 ==status;
    uint16_t new_status = (old_status & ~(1<<dsp_mode)) | (cali_flag<< dsp_mode);

    sector_flags_write(status_sum_offset, 
                            (uint8_t*)&new_status, 
                            sizeof(new_status),  
                            bd::flash::S25FL064::VGA_CALIB_STATUS_BASEADDR,
                            bd::flash::S25FL064::VGA_CALIB_STAT_BUF_NUM);
    refresh_vga_calib_flag();
}

void S25FL064::refresh_vga_calib_flag() {
    uint16_t status_child;
    read(VGA_CALIB_STATUS_BASEADDR + VGA_CALIB_STATUS_CHILD_SUM, (uint8_t *)&status_child, sizeof(status_child));
    if(0xffff == status_child) {
        status_child = 0;
    }
    uint16_t status_parent;
    read(VGA_CALIB_STATUS_BASEADDR + VGA_CALIB_STATUS_PARENT_SUM, (uint8_t *)&status_parent, sizeof(status_parent));
    if(0xffff == status_parent) {
        status_parent = 0;
    }
    sys_msa.internal_write(0x90ef, (status_child & status_parent) & 0xff);
}

void S25FL064::msa_upgrade_flags_write(uint8_t val) {
#if !HAS_S25FL064
    return;
#endif
    // uint8_t buf[MSA_UPGRADE_FLAGS_NUM];
    // read(MSA_UPGRADE_FLAGS_ADDR, buf, MSA_UPGRADE_FLAGS_NUM);
    // buf[flag_index] = val;
    // erase_sector(bd::flash::S25FL064::MSA_UPGRADE_FLAGS_ADDR /
    //                       bd::flash::S25FL064::SECTOR_SIZE);
    // program(bd::flash::S25FL064::MSA_UPGRADE_FLAGS_ADDR, buf,
    //                  bd::flash::S25FL064::MSA_UPGRADE_FLAGS_NUM);
    sector_flags_write( MSA_UPGRADE_FLAG_IMAGE_STATE,
                        &val,
                        1,
                        MSA_UPGRADE_FLAGS_ADDR,
                        MSA_UPGRADE_FLAGS_NUM);
}

void S25FL064::sector_flags_write(U32 flag_offset, U8 *val, U32 count, U32 sector_start_addr, U32 max_num) {
// #if !HAS_S25FL064
//     return;
// #endif
    if((flag_offset + count) > max_num){
        return;
    }
    uint8_t buf[MAX_SECTOR_BUF_NUM];  //stack need 1*MAX_SECTOR_BUF_NUM
    if (max_num > MAX_SECTOR_BUF_NUM) {
        return;
    }
    // uint8_t *buf = (uint8_t *)malloc(max_num * sizeof(uint8_t));

    read(sector_start_addr, buf, max_num);
    memcpy((buf + flag_offset), val, count);
    erase_sector(sector_start_addr / SECTOR_SIZE);
    program(sector_start_addr, buf, max_num );
    // free(buf);
}


} // namespace flash
} // namespace bd

