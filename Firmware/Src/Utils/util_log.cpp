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

#include "util_log.h"
#include "FreeRTOS.h"
#include "bd_s25fl064.h"
#include "task.h"
#include "util_clock.h"
#include "util_debug.h"

namespace utils {
namespace log {

#if HAS_LOGGER && defined(MCU_MAIN)
Recorder::Recorder() : _sem4{1, 1, nullptr} {
    load();
}

bool Recorder::load(void) {
    // find out record_idx
    uint32_t log_index;
    uint32_t entries[2];
    int i = 0;
    for (; i < 1023; i++) {
        s25fl064.hsread(bd::flash::S25FL064::LOG_INDEX_BASE + i * 4, (uint8_t *)entries, 8); // read 2 items each time 
        if (0xffffffff == entries[0]) {
            log_index = 0;
            log_index_addr = 0;
            break;
        } else if (0xffffffff == entries[1]) { // the next entry is 0xffffffff indicate that the previous entry is the last one
            log_index = entries[0];
            log_index_addr = (i + 1) * 4;
            break;
        }
    }
    if (1023 <= i) {
        log_index = entries[1];
        log_index_addr = 0;
    }
    record_idx = log_index;

    s25fl064.read(bd::flash::S25FL064::LOG_BOOT_COUNT, (uint8_t *)&boot_count, 2);
    boot_count++;
    s25fl064.erase_sector(bd::flash::S25FL064::LOG_BOOT_COUNT / bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.program(bd::flash::S25FL064::LOG_BOOT_COUNT, (uint8_t *)&boot_count, 2);

    return true;
}

bool Recorder::log(uint8_t level, uint8_t type, uint8_t type_id, void *info, uint32_t timeout) {
    if (!enabled)
        return false;
    if (level > log_level)
        return false;
    // if (!((1 << type) & log_type_mask))
    //     return false;

    float timestamp = sys_hrc.current() * 1.0 / (5e6); // TICKS_PER_S
    event_log_t log;
    log.header.level = level;
    log.header.type = type;
    log.header.id = type_id;
    log.header.boot_count = boot_count;
    log.header.timestamp = timestamp;
    memcpy(&(log.record), info, sizeof(log.record)); // size = 8 bytes

    if (_sem4.acquire(timeout) != osOK) {
        return false;
    }
    log_save(record_idx, &log);
    record_idx++;    
    if (0 == (record_idx % 256)) {
        log_rotate();
    }
    if (record_idx == 0xffffffff) { // for 0xffffffff is used to find out record_idx
        record_idx = 0;
    }
    log_save_index();
    _sem4.release();

    return true;
}

bool Recorder::log_HTP(uint8_t type_id, uint32_t count, float aval) {
    struct {
        uint32_t count;
        float aval;
    } info;
    info.count = count;
    info.aval = aval;
    log(utils::log::LEVEL_ASSERT, utils::log::TYPE_HTP, type_id, &info, osWaitForever);
}

bool Recorder::log_AIN(uint8_t type_id, uint32_t count, float aval) {
    struct {
        uint32_t count;
        float aval;
    } info;
    info.count = count;
    info.aval = aval;
    log(utils::log::LEVEL_ASSERT, utils::log::TYPE_AIN, type_id, &info, osWaitForever);
}

bool Recorder::log_LTC(uint8_t cmd, uint16_t count, uint16_t dval, uint8_t is_write) {
    union {
        uint64_t room;
        struct {
            uint16_t count;
            uint16_t dval;
            uint8_t is_write;
        } info;
    } data;
    memset(&data, 0, sizeof(data));
    data.info.count = count;
    data.info.dval = dval;
    data.info.is_write = is_write;
    log(utils::log::LEVEL_ASSERT, utils::log::TYPE_LTC, cmd, &data, osWaitForever);
}

// bool Recorder::log_AD5592(uint32_t count, uint16_t cmd, uint8_t is_u59, uint8_t is_write) {
//     struct {
//         uint32_t count;
//         uint16_t cmd;
//         uint8_t is_u59;
//         uint8_t is_write;
//     } info;
//     info.count = count;
//     info.cmd = cmd;
//     info.is_u59 = is_u59;
//     info.is_write = is_write;
//     log(utils::log::LEVEL_ASSERT, utils::log::TYPE_AD5592, cmd, &info, osWaitForever);
// }

// bool Recorder::log_DIO(uint8_t type_id, uint32_t count, uint8_t state, uint8_t is_write) {
//     struct {
//         uint32_t count;
//         uint16_t state;
//         uint8_t is_write;
//     } info;
//     info.count = count;
//     info.state = state;
//     info.is_write = is_write;
//     log(utils::log::LEVEL_ASSERT, utils::log::TYPE_DIO, type_id, &info, osWaitForever);
// }

bool Recorder::log_OTHER(uint8_t type_id, uint16_t count, uint16_t dval) {
    union {
        uint64_t room;
        struct {
            uint16_t count;
            uint16_t dval;
        } info;
    } data;
    memset(&data, 0, sizeof(data));
    data.info.count = count;
    data.info.dval = dval;
    log(utils::log::LEVEL_ASSERT, utils::log::TYPE_OTHER, type_id, &data, osWaitForever);
}

bool Recorder::log_DSP(ArgHeader *argHeader, RspHeader *rspHeader) {
    struct {
        uint16_t arg_length;
        uint16_t arg_command;
        uint16_t rsp_length;
        uint8_t rsp_status;
        uint8_t rsp_info;
    } info;
    info.arg_length = argHeader->Length;
    info.arg_command = argHeader->Command;
    info.rsp_length = rspHeader->Length;
    info.rsp_status = rspHeader->Status;
    info.rsp_info = rspHeader->Info;
    log(utils::log::LEVEL_ASSERT, utils::log::TYPE_DSP, 0, &info, osWaitForever); // first frame

    if (rspHeader->Length == 4) { // for the Set API, log the request parameters
        uint8_t blocks = (argHeader->Length + 7) / 8; // 8 bytes per block
        uint8_t *ptr = (uint8_t *)argHeader;
        for (int i = 0; i < blocks; i++) {
            log(utils::log::LEVEL_ASSERT, utils::log::TYPE_DSP, i + 1, ptr, osWaitForever); // other frames
            ptr += 8;
            if (i > 4) break;
        }
    }
}

bool Recorder::log_save(int, event_log_t *log) {
    return 16 == s25fl064.program(bd::flash::S25FL064::LOG_DATA_BASE + index2sector(record_idx) * 4096 + index2offset_in_sector(record_idx) * 16,
                                  (uint8_t *)log, 16);
}

bool Recorder::log_rotate(void) {
    return s25fl064.erase_sector(bd::flash::S25FL064::LOG_DATA_BASE / 4096 + index2sector(record_idx));
}

bool Recorder::log_save_index(void) {
    if (0 == log_index_addr) {
        s25fl064.erase_sector(bd::flash::S25FL064::LOG_INDEX_BASE / 4096);
    }
    bool ret = (4 == s25fl064.program(bd::flash::S25FL064::LOG_INDEX_BASE + log_index_addr % 4096, (uint8_t *)&record_idx, 4));
    log_index_addr = (log_index_addr + 4) % 4096;
    return ret;
}
#endif

} // namespace log
} // namespace utils
