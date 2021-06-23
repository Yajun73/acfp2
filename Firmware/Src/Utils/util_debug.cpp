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

#include "util_debug.h"
#include "app_debug.h"
#include <stdio.h>

namespace utils {
namespace debug {

void write_log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    if (logSize < MAX_LOG_SIZE && !logStop) {
        int len = vsprintf(logPtr, format, args);
        logPtr += len;
        logSize += len;
    }
    va_end(args);
}

Profiling::Profiling() {
    reset();
}

void Profiling::reset() {
    count = 0;
    sum_ticks = 0;
}

void Profiling::start() {
    last_tick = sys_hrc.current();
}

/**
 * utils::debug::Profiling p;
 * p.start();
 * delay_busy(1000000);
 * ...
 * p.end(1, 0x9ce0, 0x9ce1);
 * 
 * consumed time(us):
 * b.mdio_read(0x9ce0) << 16 | b.mdio_read(0x9ce1)
 * b.mdio_read_uint32(0x9ce0, 1)
 * imc.regr(0x9ce0) << 16 | imc.regr(0x9ce1)
 */
void Profiling::end(uint16_t loop_count, uint16_t output_addr_hi, uint16_t output_addr_lo) {
    count++;
    sum_ticks += sys_hrc.current() - last_tick;
    if (count >= loop_count) {
        uint32_t us = (uint32_t)(sum_ticks / (utils::clock::hrc::US_IN_TICKS * count));
        app::debug::DDB::write(output_addr_hi, us >> 16 & 0xffff); 
        app::debug::DDB::write(output_addr_lo, us & 0xffff); 
        last_tick = sys_hrc.current();
        count = 0;
        sum_ticks = 0;
    }
}

}  // namespace debug
}  // namespace utils

int logSize = 0;
bool logStop = false;
const char *logBuf = (const char*)&(app::debug::DDB::_regs[app::debug::DDB::DDB_SIZE - MAX_LOG_SIZE]); //0x200-0x180= 0x80: 0x9c80
char *logPtr = (char*)logBuf;