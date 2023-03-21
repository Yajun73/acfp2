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
const osMutexAttr_t LOGGER_MUTEX_ATTR = {
    "Logger",                             // human readable mutex name
    osMutexRecursive | osMutexPrioInherit, // attr_bits
    NULL,                                  // memory for control block
    0U                                     // size for control block
};

bool Recorder::enabled __attribute__((section(".state_hitless")));
uint8_t Recorder::log_level __attribute__((section(".state_hitless")));

Recorder::Recorder() : mutex_ {&LOGGER_MUTEX_ATTR} {
    load();
    #if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
    #endif
    log_type_mask = 0x3ff;
    enabled = true;
    log_level = LEVEL_WARNING;    
}

bool Recorder::res_acquire(uint32_t timeout_ms) {
    osStatus_t mutexStatus;
    mutexStatus = mutex_.acquire(timeout_ms);
    return mutexStatus == osOK;
}

void Recorder::res_release() {
    mutex_.release();
}

bool Recorder::load(void) {
    // get _log_index and _log_index next save addr
    uint32_t entries[2];
    int i = 0;
    for (; i < (INDEX_NUM_1SECTOR-1); i++) {
        s25fl064.hsread(bd::flash::S25FL064::LOG_INDEX_BASE + i * INDEX_SIZE, (uint8_t *)entries, INDEX_SIZE*2); // read 2 items each time 
        if (0xffffffff == entries[0]) {
            _log_index = 0;
            _log_index_addr = 0;
            break;
        } else if (0xffffffff == entries[1]) { // the next entry is 0xffffffff indicate that the previous entry is the last one
            _log_index = entries[0] + 1;
            _log_index_addr = (i + 1) * INDEX_SIZE;
            break;
        }
    }
    if ((INDEX_NUM_1SECTOR-1) <= i) {  //all index in sector is valid
        _log_index = entries[1] + 1;
        _log_index_addr = 0;
    }
    //add _boot_count
    s25fl064.read(bd::flash::S25FL064::LOG_STATUS_BASEADDR + bd::flash::S25FL064::LOG_BOOT_COUNT, (uint8_t *)&_boot_count, sizeof(_boot_count));
    _boot_count++;
    s25fl064.sector_flags_write(bd::flash::S25FL064::LOG_BOOT_COUNT,
                                (uint8_t *)&_boot_count,
                                sizeof(_boot_count),
                                bd::flash::S25FL064::LOG_STATUS_BASEADDR,
                                bd::flash::S25FL064::LOG_STA_BUF_NUM);
    refresh_log_index_start();
    return true;
}
void Recorder::refresh_log_index_start() {
    s25fl064.read(bd::flash::S25FL064::LOG_STATUS_BASEADDR + bd::flash::S25FL064::LOG_IDX_START, (uint8_t *)&_log_index_start, sizeof(_log_index_start));
    uint32_t index_start =  _log_index>=2048? (_log_index-_log_index%256-256*7): 0; 
    if(index_start !=_log_index_start) {
        _log_index_start = index_start;
        s25fl064.sector_flags_write(bd::flash::S25FL064::LOG_IDX_START,
                            (uint8_t *)&_log_index_start,
                            sizeof(_log_index_start),
                            bd::flash::S25FL064::LOG_STATUS_BASEADDR,
                            bd::flash::S25FL064::LOG_STA_BUF_NUM);
    } 
}

bool Recorder::log_save(int log_index, event_log_t *log) {
    return LOG_SIZE == s25fl064.program(    log_addr_by_index(log_index),
                                            (uint8_t *)log, 
                                            LOG_SIZE);    //sizeof(event_log_t) = 16
}

bool Recorder::log_rotate(void) {
    return s25fl064.erase_sector(   bd::flash::S25FL064::LOG_DATA_BASE / bd::flash::S25FL064::SECTOR_SIZE  
                                    + index2sector(_log_index));
}

bool Recorder::log_save_index(void) {
    if (0 == _log_index_addr) {
        s25fl064.erase_sector(bd::flash::S25FL064::LOG_INDEX_BASE / bd::flash::S25FL064::SECTOR_SIZE);
    }
    bool ret = (INDEX_SIZE == s25fl064.program( bd::flash::S25FL064::LOG_INDEX_BASE 
                                                + _log_index_addr % bd::flash::S25FL064::SECTOR_SIZE, 
                                                (uint8_t *)&_log_index, 
                                                INDEX_SIZE));
    _log_index_addr = (_log_index_addr + INDEX_SIZE) % bd::flash::S25FL064::SECTOR_SIZE;
    return ret;
}

bool Recorder::log(uint8_t level, uint8_t type, uint8_t type_id, void *info, uint32_t timeout) {
    if (!enabled)
        return false;
    if (level > log_level)
        return false;
    // if (!((1 << type) & log_type_mask))
    //     return false;

    float timestamp = sys_hrc.current() * 1.0 / (sys_hrc.SEC_TICKS); // TICKS_PER_S
    event_log_t log;
    log.header.level = level;
    log.header.type = type;
    log.header.id = type_id;
    log.header.boot_count = _boot_count;
    log.header.timestamp = timestamp;
    memcpy(&(log.record), info, sizeof(log.record)); // size = 8 bytes

    if (!res_acquire(timeout)) {
        return NULL;
    }
    log_save(_log_index, &log);
    log_save_index(); 
    _log_index++;    
    if (0 == (_log_index % LOG_NUM_1SECTOR)) {
        log_rotate(); // new log sector
        refresh_log_index_start();
    }
    if (_log_index == 0xffffffff) { // for 0xffffffff is used to find out _log_index
        _log_index = 0;
    }
    res_release();

    return true;
}

bool Recorder::clear_all_log() {
    s25fl064.erase_sector(bd::flash::S25FL064::LOG_INDEX_BASE / bd::flash::S25FL064::SECTOR_SIZE);
    s25fl064.erase_sector(bd::flash::S25FL064::LOG_STATUS_BASEADDR / bd::flash::S25FL064::SECTOR_SIZE);
    uint16_t data_sector_cnt = bd::flash::S25FL064::LOG_DATA_SIZE / bd::flash::S25FL064::SECTOR_SIZE;
    for(uint8_t idx=0; idx < data_sector_cnt; idx++) {
        s25fl064.erase_sector(bd::flash::S25FL064::LOG_DATA_BASE / bd::flash::S25FL064::SECTOR_SIZE + idx);
    }
    bool ret = load();
    return ret;
}
//buf size should >= (LOG_SIZE+4)*export_log_count, if using 0x9c00, max_export_log_count = 50 
//index_offset: offset from latest (_log_index -1)
//return: exported log count actually
uint16_t Recorder::export_log(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_log_count, uint16_t *remain_count) {

    if((20*export_log_count)>buf_size) {
        return 0;
    }
    uint16_t count = 0;
    uint16_t total_log_count = _log_index - _log_index_start; //total log count from latest_log_index
    if(index_offset >= total_log_count) {
        *remain_count = 0;
        count = 0;
        return count;
    }
    uint32_t log_index_end = _log_index - 1 - index_offset;
    uint16_t left_count = log_index_end - _log_index_start + 1;
    count = export_log_count>left_count? left_count: export_log_count;
    memset(buf, 0, buf_size);
    for(uint32_t i=0; i< count; i++) {
        uint32_t log_index = log_index_end-i;
        memcpy((uint8_t *)(buf +i*(LOG_SIZE+sizeof(log_index))),(uint8_t *)&log_index, sizeof(log_index));
        s25fl064.hsread(log_addr_by_index(log_index), //from latest to previous
                        buf +sizeof(log_index)+ i*(LOG_SIZE+sizeof(log_index)),
                        LOG_SIZE);
    }
    *remain_count = left_count - count;
    return count;
}

bool Recorder::log_FAULT(uint8_t type_id, uint16_t detail) {
    struct {
        uint16_t detail;
        uint16_t rsvd1;
        uint16_t rsvd2;
        uint8_t rsvd3;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.detail = detail;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_ASSERT, utils::log::TYPE_FAULT, type_id, &info, osWaitForever); 
}

bool Recorder::log_FSM(uint8_t type_id, uint16_t action) {
    struct {
        uint16_t action;
        uint16_t rsvd1;
        uint16_t rsvd2;
        uint8_t rsvd3;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.action = action;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_DEBUG, utils::log::TYPE_FSM, type_id, &info, osWaitForever);  
}

bool Recorder::log_MSA(uint16_t addr, uint16_t val, uint16_t oldVal) {
    struct {
        uint16_t addr;
        uint16_t val;
        uint16_t oldVal;
        uint8_t rsvd1;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.addr = addr;
    info.val = val;
    info.oldVal = oldVal;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_INFO, utils::log::TYPE_MSA, 0, &info, osWaitForever);
}

bool Recorder::log_HTP(uint8_t type_id, float aval) {
    struct {
        float aval;
        uint16_t rsvd1;
        uint8_t rsvd2;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.aval = aval;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_ERROR, utils::log::TYPE_HTP, type_id, &info, osWaitForever);
}
bool Recorder::log_HTP(uint8_t type_id, float aval, uint16_t count) {
    struct {
        float aval;
        uint16_t count;
        uint8_t rsvd2;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.aval = aval;
    info.count = count;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_ERROR, utils::log::TYPE_HTP, type_id, &info, osWaitForever);
}

bool Recorder::log_CTRL(uint8_t type_id, uint16_t action_type, uint16_t action_val) {
    struct {
        uint16_t action_type;
        uint16_t action_val;
        uint16_t rsvd1;
        uint8_t rsvd2;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.action_type = action_type;
    info.action_val = action_val;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_DEBUG, utils::log::TYPE_CTRL, type_id, &info, osWaitForever);
}

bool Recorder::log_AIN(uint8_t id, float aval) {
    struct {
        float aval;
        uint16_t rsvd1;
        uint8_t rsvd2;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.aval = aval;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_WARNING, utils::log::TYPE_AIN, id, &info, osWaitForever); 
}

bool Recorder::log_AOUT(uint8_t id, float aval) {
    struct {
        float aval;
        uint16_t rsvd1;
        uint8_t rsvd2;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.aval = aval;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_WARNING, utils::log::TYPE_AOUT, id, &info, osWaitForever);
}

bool Recorder::log_DIO(uint8_t id, uint16_t val) {
    struct {
        uint16_t val;
        uint16_t rsvd1;
        uint16_t rsvd2;
        uint8_t rsvd3;
        uint8_t fsm_state;
    } info;
    memset(&info, 0, sizeof(info));
    info.val = val;
    info.fsm_state = sys_msa.msm_cur_state;
    return log(utils::log::LEVEL_WARNING, utils::log::TYPE_DIO, id, &info, osWaitForever);
}

bool Recorder::log_Canopus_DSP(ec::dsp::canopus::ArgHeader *argHeader, ec::dsp::canopus::RspHeader *rspHeader) {
    struct {
        uint16_t arg_length;
        uint16_t arg_command;
        uint16_t rsp_length;
        uint8_t rsp_status;
        uint8_t rsp_info;
    } info;
    memset(&info, 0, sizeof(info));
    info.arg_length = argHeader->Length;
    info.arg_command = argHeader->Command;
    info.rsp_length = rspHeader->Length;
    info.rsp_status = rspHeader->Status;
    info.rsp_info = rspHeader->Info;
    return log(utils::log::LEVEL_DEBUG, utils::log::TYPE_DSP, 0, &info, osWaitForever); // first frame

    // if (rspHeader->Length == 4) { // for the Set API, log the request parameters
    //     uint8_t blocks = (argHeader->Length + 7) / 8; // 8 bytes per block
    //     uint8_t *ptr = (uint8_t *)argHeader;
    //     for (int i = 0; i < blocks; i++) {
    //         log(utils::log::LEVEL_DEBUG, utils::log::TYPE_DSP, i + 1, ptr, osWaitForever); // other frames
    //         ptr += 8;
    //         if (i > 4) break;
    //     }
    // }    
}
bool Recorder::log_Deneb_DSP(ec::dsp::deneb::ArgHeader *argHeader, ec::dsp::deneb::RspHeader *rspHeader) {
    struct {
        uint16_t arg_length;
        uint16_t arg_command;
        uint16_t rsp_length;
        uint8_t rsp_status;
        uint8_t rsp_info;
    } info;
    memset(&info, 0, sizeof(info));
    info.arg_length = argHeader->Length;
    info.arg_command = argHeader->Command;
    info.rsp_length = rspHeader->Length;
    info.rsp_status = rspHeader->Status;
    info.rsp_info = rspHeader->Info;
    return log(utils::log::LEVEL_DEBUG, utils::log::TYPE_DSP, 0, &info, osWaitForever); // first frame

    // if (rspHeader->Length == 4) { // for the Set API, log the request parameters
    //     uint8_t blocks = (argHeader->Length + 7) / 8; // 8 bytes per block
    //     uint8_t *ptr = (uint8_t *)argHeader;
    //     for (int i = 0; i < blocks; i++) {
    //         log(utils::log::LEVEL_DEBUG, utils::log::TYPE_DSP, i + 1, ptr, osWaitForever); // other frames
    //         ptr += 8;
    //         if (i > 4) break;
    //     }
    // }    
}

bool Recorder::log_ITLA(uint8_t* command, uint8_t* response) {
    struct {
        uint8_t command[4];
        uint8_t response[4];
    } info;
    memset(&info, 0, sizeof(info));
    memcpy(&info.command, command, 4);
    memcpy(&info.response, response, 4);
    return log(utils::log::LEVEL_WARNING, utils::log::TYPE_ITLA, 0, &info, osWaitForever);
}

// bool Recorder::logInfoPrintf(const char* format, ...) {
//     char info[8]={0};
//     va_list args;
//     va_start(args, format);
//     int len = vsprintf(info, format, args);
//     va_end(args);    
//     return log(utils::log::LEVEL_ASSERT, utils::log::TYPE_INFO, 0, info, osWaitForever); // first frame
// }

#endif

} // namespace log
} // namespace utils
