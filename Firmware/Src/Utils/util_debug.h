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