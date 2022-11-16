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

#include <stdint.h>
#include "GptLib.h"
#include "ADuCM410_addr_rdef.h"
#include "util_rtos.h"

namespace utils {
namespace clock {

void utc_callback(void *);

class rtc {
  public:
    const uint8_t samurai[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    struct datetime {
        uint16_t year; /* 1970..2106 */
        uint8_t month; /* 1..12 */
        uint8_t mday;  /* 1..31 */
        uint8_t hour;  /* 0..23 */
        uint8_t min;   /* 0..59 */
        uint8_t sec;   /* 0..59 */
        uint8_t wday;  /* 0..6 (Sun..Sat) */
    };

    inline __attribute__((always_inline))
    rtc() : tmr_(utc_callback, osTimerPeriodic, nullptr, nullptr), tz_{8}, utc_{0} {
        tmr_.start(1000);
    }

    rtc(const rtc &) = delete;
    rtc(rtc &&) = delete;
    rtc &operator=(const rtc &) = delete;
    rtc &operator=(rtc &&) = delete;

    ~rtc() = default;

    inline __attribute__((always_inline))
    uint32_t
    getutc(void) {
        return utc_;
    }

    inline __attribute__((always_inline)) bool setutc(uint32_t utc) {
        utc_ = utc;
        return true;
    }

    inline __attribute__((always_inline)) void incutc(void) {
        utc_++;
    }

    void gettime(datetime *);
    bool settime(const datetime *);

    inline __attribute__((always_inline)) void settz(int8_t tz) {
        tz_ = tz;
    }

    inline __attribute__((always_inline))
    int8_t
    gettz(void) {
        return tz_;
    }

  private:
    rtos::timer tmr_;
    int8_t tz_;
    uint32_t utc_;
};

void hrc_callback(void *);
/* High Resolution Clock, in units of 200 nanoseconds(80MHz/16), 16 bits unsigned word
 * 65536 / 5,000,000 = 13.1072 milliseconds, so we decide to start a timer
 * every 10 milliseconds.
 * 
 * free running mode
 * frequency: 80MHz/16 = 5MHz
 * full-scale:65536
 * time-out interrupt: 65536/5MHz = 13.1ms = (1<<16) * 200ns, count_bottom_top_ ++
 */
class hrc {
  public:
    inline __attribute__((always_inline))
    hrc(ADI_TMR_TypeDef *tim) : tim_{tim}, count_top_{0}, count_bottom_top_{0}, count_bottom_instant_{0} {
        GptCfg(tim_,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_UP|BITM_TMR_CON_ENABLE);
        NVIC_EnableIRQ(GPT2_IRQn);
        NVIC_SetPriority(GPT2_IRQn,1);//init 1 before kernel start
    }

    uint64_t current(void);
    void wait_us(int, uint64_t start_ticks=0);
    void sync(void);
    uint64_t gettime_diff(uint64_t start);
    void delay(uint32_t ms);
    static constexpr int US_IN_TICKS = 5;
    static constexpr int MS_TICKS =  5000;
    static constexpr int SEC_TICKS =  5000000;
    static constexpr int TICKS_PER_S =  5000000;

  private:
    ADI_TMR_TypeDef *tim_;
    volatile uint32_t count_top_;
    volatile uint16_t count_bottom_top_;
    volatile uint16_t count_bottom_instant_;
};

} // namespace clock
} // namespace utils

// extern utils::clock::rtc sys_rtc;
extern utils::clock::hrc sys_hrc;
