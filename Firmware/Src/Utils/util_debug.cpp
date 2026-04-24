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