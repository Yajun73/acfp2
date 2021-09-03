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

/**
 * @brief S25FL064, the external FLASH.
 *
 * MCU-MAIN SPI0, 64M bits(8M bytes).
 *
 */
#pragma once
#include <stdint.h>
#include "prj_common.h"
#include "mcu_gpio.h"
#include "mcu_spi.h"
#include "util_rtos.h"
#include "app_vio.h"
#include "ec_dsp.h"

namespace bd {
namespace flash {

using U32 = uint32_t;
using U8 = uint8_t;

class S25FL064 {
  public:

    static constexpr U32 MAXIMUM_SECTOR_ERASE_PERIOD = 3000;

    /**
     * @brief Sizes are in bytes.
     * 8M in total, from 0x0 to 0x800000
     */
    static constexpr U32 PAGE_SIZE = 256;
    static constexpr U32 PAGE_COUNT = 4 * 4 * 2 * 1024;
    static constexpr U32 SECTOR_SIZE = 4 * 1024;    //0x1000
    static constexpr U32 SECTOR_COUNT = 2 * 1024;
    static constexpr U32 SIZE = SECTOR_SIZE * SECTOR_COUNT;
    //DSP FW AREA:  0x0  ~ 0x43ffff, 2M+2M+256k bytes
    static constexpr U32 DSP_FW_START_ADDR = 0x0;           //  image A of DSP FW, 2M, 256*2 setcotrs,from 0x0 ~ 0x1fffff
    static constexpr U32 DSP_FW_START_ADDR_2ND = 0x200000;  //  image B of DSP FW, 2M, 256*2 setcotrs, from 0x200000 ~ 0x3fffff
    static constexpr U32 DSP_OHA_FW_START_ADDR = 0x400000;  // DSP OHA FW, 256k bytes , 64 setcotrs,from 0x400000 ~ 0x43ffff
    static constexpr U32 DSP_HEADER_LEN = 0x100;  // little-endian, dsp_len: 4  bytes, dsp_crc32:4 bytes, dsp_revision:4 bytes
    //MSA Upgrade flags,  4k bytes 0x440000 - 0x440fff
    static constexpr U32 MSA_UPGRADE_FLAGS_ADDR = 0x440000;     // 1 sector reserved    0x440000 - 0x440fff
    static constexpr U32 MSA_UPGRADE_FLAGS_NUM = 2;             // MSA_UPGRADE_FLAGS len: 64 bytes
    static constexpr U32 MSA_UPGRADE_FLAG_IMAGE_STATE = 0;      // image_state, addr_offset = 0, len =1
    // cfg-flag
    static constexpr U32 CFG_FLAGS_ADDR = 0x441000;     // cfg flags. 1 sector reserved, 0x441000 - 0x441fff
    static constexpr U32 CFG_FLAG_NUM = 2;              // cfg flag total lens, bytes
    static constexpr U8  CFG_DLD_FLAG_VAL = 0x5a;
    static constexpr U32 CFG_DLD_FLAG = 0;              // cfg downloaded flag offset = 0, len = 1
    static constexpr U32 CFG_NEW_DLD_FLAG = 1;              // cfg downloaded flag offset = 0, len = 1
    // NVR
    static constexpr U32 NVR_DATA_ADDR = 0x442000;          // reserve 1 sector, from 0x442000, 4*128(0x200) nvr data
    // NVR-flag
    static constexpr U32 NVR_FLAGS_ADDR = 0x443000;        // NVR_DATA flags. 1 sector reserved, 0x443000 - 0x443fff
    static constexpr U32 NVR_FLAG_NUM = 5;                 // NVR_DATA flags lens, bytes
    static constexpr U8  NVR_DLD_FLAG_VAL = 0x5a;
    static constexpr U32 NVR_DATA_CRC = 0;                      // NVR_DATA_CRC,    0x443000, offset = 0 len = 4 
    static constexpr U32 NVR_DLD_FLAG = NVR_DATA_CRC + 4;       // NVR_DATA_downloaded FLAG offset,  0x443004, offset = 4 len =1
    // VENDOR NVR
    static constexpr U32 VENDOR_NVR_ADDR = 0x444000;        // reserve 1 sector, from 0x444000, len = 2*128(0x100)
    // USER NVR
    static constexpr U32 USER_NVR_ADDR = 0x445000;          // reserve 1 sector, from 0x445000, len = 2*128(0x100)
    // PASSWORD
    static constexpr U32 USER_NVR_PASSWORD_ADDR = 0x446000;      // reserve 1 sector, 4 bytes
    static constexpr U32 USER_NVR_PASSWORD_DEFAULT_VALUE = 0x01011100;
    static constexpr U32 VENDOR_NVR_PASSWORD_VALUE = 0x87654321;
   // cfg params
    // static constexpr U32 CFG_START_ADDR_COMMON = 0x500000;  // common parameters, 16k bytes, 1 sectors, from 0x400000 ~ 0x404000  
    // static constexpr U32 CFG_START_ADDR_200G_QPSK = 0x501000; // 200G_QPSK, 16k bytes, 1 sectors, from 0x404000 ~ 0x408000
    // static constexpr U32 CFG_START_ADDR_16QAM_PS = 0x502000;  // 16QAM-PS, 16k bytes, 1 sectors, from 0x408000 ~ 0x40c000
    // // static constexpr U32 CFG_START_ADDR_100G_QPSK = 0x503000;
    // // static constexpr U32 CFG_START_ADDR_400G_16QAM = 0x504000;
    // // static constexpr U32 CFG_START_ADDR_400ZR = 0x505000;
    // // static constexpr U32 CFG_START_ADDR_200G_16QAM = 0x506000;
    // // static constexpr U32 CFG_START_ADDR_400G_16QAM_PS = 0x507000;
    // new cfg-common
    static constexpr U32 CFG_ADDR_COMMON = 0x500000;      // common parameters, 1 sectors, from 0x500000 ~ 0x501000  
    // new cfg-canopus
    static constexpr U32 CFG_ADDR_C_200G_QPSK = 0x501000;   // Canopus_200G_QPSK, 1 sectors, from 0x501000 ~ 0x502000
    static constexpr U32 CFG_ADDR_C_200G_16QAM_PS = 0x502000;    // Canopus_16QAM_PS, 1 sectors, from 0x502000 ~ 0x503000
    static constexpr U32 CFG_ADDR_C_400G_16QAM_SDFEC = 0x503000;
    static constexpr U32 CFG_ADDR_C_400G_16QAMps_67Gbd = 0x504000;
    static constexpr U32 CFG_ADDR_C_400G_16QAMps_69Gbd = 0x505000;
    static constexpr U32 CFG_ADDR_C_400G_16QAM_ZR_400GE = 0x506000;
    static constexpr U32 CFG_ADDR_C_400G_16QAM_ZR_4x100GE = 0x507000;
    // new cfg-deneb
    static constexpr U32 CFG_ADDR_D_400G_16QAM_ZR = 0x508000;           // Deneb_400G_16QAM_ZR, 1 sectors, from 0x508000 ~ 0x509000
    static constexpr U32 CFG_ADDR_D_100G_QPSK_OpenZR_Plus = 0x509000;    // Deneb_100G_QPSK_OpenZR+, 1 sectors, from 0x509000 ~ 0x50A000
    static constexpr U32 CFG_ADDR_D_200G_QPSK_OpenZR_Plus = 0x50A000;
    static constexpr U32 CFG_ADDR_D_300G_8QAM_OpenZR_Plus = 0x50B000;
    static constexpr U32 CFG_ADDR_D_400G_16QAM_OpenZR_Plus = 0x50C000;
    static constexpr U32 CFG_ADDR_D_100G_QPSK_OpenRoadm = 0x50D000;
    static constexpr U32 CFG_ADDR_D_200G_16QAM_OpenRoadm = 0x50E000;
    static constexpr U32 CFG_ADDR_D_200G_QPSK_OpenRoadm = 0x50F000; 
    static constexpr U32 CFG_ADDR_D_300G_8QAM_OpenRoadm = 0x510000; 
    static constexpr U32 CFG_ADDR_D_400G_16QAM_OpenRoadm = 0x511000;

    static constexpr U32 mode2addr[ec::dsp::dsp_mode::MODE_MAX] = {
        CFG_ADDR_C_200G_QPSK,                   // CANOPUS_MODE_200G_QPSK = 0,
        CFG_ADDR_C_200G_16QAM_PS,               // CANOPUS_MODE_200G_16QAM_PS,
        CFG_ADDR_C_400G_16QAM_SDFEC,            // CANOPUS_MODE_400G_16QAM_SDFEC,
        CFG_ADDR_C_400G_16QAMps_67Gbd,          // CANOPUS_MODE_400G_16QAMps_67Gbd,
        CFG_ADDR_C_400G_16QAMps_69Gbd,          // CANOPUS_MODE_400G_16QAMps_69Gbd,
        CFG_ADDR_C_400G_16QAM_ZR_400GE,         // CANOPUS_CFG_ADDR_C_400G_16QAM_ZR_400GE, 
        CFG_ADDR_C_400G_16QAM_ZR_4x100GE,       // CANOPUS_CFG_ADDR_C_400G_16QAM_ZR_4x100GE, = 6
        0xffff,                                 //Reserved  7
        0xffff,                                 //Reserved  8
        0xffff,                                 //Reserved  9
        0xffff,                                 //Reserved  10
        0xffff,                                 //Reserved  11
        0xffff,                                 //Reserved  12
        0xffff,                                 //Reserved  13
        0xffff,                                 //Reserved  14
        0xffff,                                 //Reserved  15
        CFG_ADDR_D_400G_16QAM_ZR,               // DENEB_MODE_400G_16QAM_ZR = 16,
        CFG_ADDR_D_100G_QPSK_OpenZR_Plus,       // DENEB_MODE_100G_QPSK_OpenZR_Plus,
        CFG_ADDR_D_200G_QPSK_OpenZR_Plus,       // DENEB_MODE_200G_QPSK_OpenZR_Plus,
        CFG_ADDR_D_300G_8QAM_OpenZR_Plus,       // DENEB_MODE_300G_8QAM_OpenZR_Plus,
        CFG_ADDR_D_400G_16QAM_OpenZR_Plus,      // DENEB_MODE_400G_16QAM_OpenZR_Plus,
        CFG_ADDR_D_100G_QPSK_OpenRoadm,         // DENEB_MODE_100G_QPSK_OpenRoadm,
        CFG_ADDR_D_200G_16QAM_OpenRoadm,        // DENEB_MODE_200G_16QAM_OpenRoadm,
        CFG_ADDR_D_200G_QPSK_OpenRoadm,         // DENEB_MODE_200G_QPSK_OpenRoadm,
        CFG_ADDR_D_300G_8QAM_OpenRoadm,         // DENEB_MODE_300G_8QAM_OpenRoadm,
        CFG_ADDR_D_400G_16QAM_OpenRoadm,        // DENEB_MODE_400G_16QAM_OpenRoadm,  25
    };

// enum dsp_mode { CANOPUS_MODE_200G_QPSK = 0,
//                 CANOPUS_MODE_200G_16QAM_PS,
//                 CANOPUS_MODE_400G_16QAM_SDFEC,
//                 CANOPUS_MODE_400G_16QAMps_67Gbd,
//                 CANOPUS_MODE_400G_16QAMps_69Gbd,
//                 CANOPUS_MODE_400G_16QAM_ZR, 
//                 CANOPUS_MODE_400G_16QAM_ZR_Plus,
//                 DENEB_MODE_400G_16QAM_ZR = 16,
//                 DENEB_MODE_100G_QPSK_OpenZR_Plus,
//                 DENEB_MODE_200G_QPSK_OpenZR_Plus,
//                 DENEB_MODE_300G_8QAM_OpenZR_Plus,
//                 DENEB_MODE_400G_16QAM_OpenZR_Plus,
//                 DENEB_MODE_100G_QPSK_OpenRoadm,
//                 DENEB_MODE_200G_16QAM_OpenRoadm,
//                 DENEB_MODE_200G_QPSK_OpenRoadm,
//                 DENEB_MODE_300G_8QAM_OpenRoadm,
//                 DENEB_MODE_400G_16QAM_OpenRoadm,
//                 };

    // log 
#if HAS_LOGGER
    static constexpr U32 LOG_DATA_BASE = 0x00780000;
    static constexpr U32 LOG_DATA_SIZE = 0x8000; // 32k log data in total
    static constexpr U32 LOG_INDEX_BASE = 0x00788000; // save record_idx
    static constexpr U32 LOG_BOOT_COUNT = 0x00789000; // save boot count
#endif

    // new Common parameters
    static constexpr uint16_t crc32_common = 0;                 // 4bytes
    static constexpr uint16_t cfg_version = crc32_common + 4;   // 4bytes
    static constexpr uint16_t dsp_mode = cfg_version + 4;       // 2bytes
    static constexpr uint16_t dsp_type = dsp_mode + 2;          // 2bytes
    /**
     * @brief erase given sector.
     *
     * After calling this command the client must call wip() until it returns false.
     *
     * @param index, sector index, 0 based.
     * @return true, erase successfully.
     * @return false, failed.
     */
    bool erase_sector(U32 index);

    /**
     * @brief program data into FLASH.
     *
     * the target FLASH space(block/sector/page) should have been erased before programmed.
     *
     * @param address, given address of FLASH;
     * @param data, given data;
     * @param count, given data length, in bytes.
     * @return U32, the byte number which had been successfully programmed.
     */
    U32 program(U32 address, const U8 *data, U32 count);

    /**
     * @brief read data from FLASH.
     *
     * @param address, given address of FLASH;
     * @param data, pointer to the read data buffer;
     * @param count, how many bytes to read;
     * @return U32, how many bytes read.
     */
    U32 read(U32 address, U8 *data, U32 count);
    U32 hsread(U32 address, U8 *data, U32 count);

    U32 cfg_table_read(U32 address, U8 *data, U32 count) {
        return read(address, data, count);
    }

    bool wip(void); //WIP(write in progress)
    void wait_wip(); //wait until wip()==false

    void id(U8 *);
    U8 status(void);
    U8 configuration(void);
    void configuration(U8);

    int tx(const uint8_t *, size_t);
    int rx(uint8_t *, size_t);
    int trx(const uint8_t *, size_t, uint8_t *, size_t);

    uint32_t get_fw_start_address();
    uint32_t get_fw_stored_address();
    bool erase_stored_fw_image(uint32_t siz);
    bool check_nvr_crc();
    void msa_upgrade_flags_write(uint8_t val);
    void sector_flags_write(U32 flag_offset, U8 *val, U32 count, U32 sector_start_addr, U32 max_num);

    uint32_t crc32(uint32_t start_addr, size_t len);

    S25FL064(mcu::spi::SPI_BasicMaster &, utils::rtos::mutex &, mcu::gpio::ID );
    ~S25FL064() = default;

    

  protected:
    enum class Fault {
        BAD_ADDRESS,
        WRITE_FAILED,
        WIP_TIMEOUT,
    };

    static constexpr U32 PAGE_MASK = 0xFF;
    static constexpr U32 MAXIMUM_PAGE_PROGRAM_PERIOD = 5;
    static constexpr U8 WRITE_ENABLE = 0x06;
    static constexpr U8 WRITE_DISABLE = 0x04;
    static constexpr U8 READ_IDENTIFICATION = 0x9F;
    static constexpr U8 READ_STATUS = 0x05;
    static constexpr U8 READ_CONFIGURATION = 0x05;
    static constexpr U8 WRITE_STATUS = 0x01;
    static constexpr U8 READ_DATA = 0x03;
    static constexpr U8 READ_DATA_FAST = 0x0B;
    static constexpr U8 PAGE_PROGRAM = 0x02;
    static constexpr U8 SECTOR_ERASE = 0x20;
    static constexpr U8 STATUS_WRITE_IN_PROGRESS = 1 << 0;
    static constexpr U8 STATUS_WRITE_ENABLED = 1 << 1;
    ///< enable write of FLASH
    void enable_write(void);

    void mark(Fault);

    ///< Only write the amount of data that will fit on the page contained by the
    ///< given address. Return the number bytes actually programmed.
    U32 program_page(U32 address, const U8 *data, U32 count);

    U32 _faults;

    ///< All commands begin with a token. Some require a big endian 24-bit
    ///< address.
    struct Preamble {
        union {
            U8 bytes[sizeof(U32)];
            U32 word;
        } tx, rx;
    } _preamble;

  private:
    mcu::spi::SPI_BasicMaster &_spi;
    utils::rtos::mutex &_mutex;
    mcu::gpio::Pin _cs;

};


} // namespace flash
} // namespace bd

extern bd::flash::S25FL064 s25fl064;
