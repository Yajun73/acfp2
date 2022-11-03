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

#pragma once

#include <cstdarg>
#include <cstddef>
#include <stdlib.h>
#include "util_clock.h"

#ifdef DEBUG
#include <debugio.h>
#endif

namespace utils {
namespace debug {

void write_log( const char * format, ...);

#ifdef DEBUG
constexpr auto printf = debug_printf;
constexpr auto vprintf = debug_vprintf;
constexpr auto puts = debug_puts;
constexpr auto putc = debug_putchar;
#else
inline int __attribute__((always_inline)) printf(const char *format, ...) { return 0; }
inline int __attribute__((always_inline)) vprintf(const char *format, std::va_list args) { return 0; }
inline int __attribute__((always_inline)) puts(const char *s) { return 0; }
inline int __attribute__((always_inline)) putc(int c) { return 0; }
#endif

class Profiling {
  public:
    Profiling();
    void reset();
    void start();
    void end(uint16_t loop_count, uint16_t output_addr_hi, uint16_t output_addr_lo);

  private:
    uint64_t last_tick;
    uint64_t sum_ticks;   
    uint32_t count;   
    uint16_t addr;
};

} /* namespace debug */
} /* namespace utils */

static constexpr int MAX_LOG_SIZE = 0x180; 

extern int logSize;
extern bool logStop;
extern const char *logBuf;
extern char *logPtr;
// extern utils::debug::Profiling p_debug;