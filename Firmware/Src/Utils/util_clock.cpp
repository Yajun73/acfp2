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

#include "util_clock.h"
#include "util_debug.h"

namespace utils {
namespace clock {
#if 0
void rtc::gettime(rtc::datetime *rtc) {
  uint32_t utc, n, i, d;

  if (!rtc)
    return;

  utc = getutc();

  utc += (int32_t)(tz_ * 3600);

  rtc->sec = (uint8_t)(utc % 60);
  utc /= 60;
  rtc->min = (uint8_t)(utc % 60);
  utc /= 60;
  rtc->hour = (uint8_t)(utc % 24);
  utc /= 24;
  rtc->wday = (uint8_t)((utc + 4) % 7);
  rtc->year = (uint16_t)(1970 + utc / 1461 * 4);
  utc %= 1461;
  n = ((utc >= 1096) ? utc - 1 : utc) / 365;
  rtc->year += n;
  utc -= n * 365 + (n > 2 ? 1 : 0);
  for (i = 0; i < 12; i++) {
    d = samurai[i];
    if (i == 1 && n == 2)
      d++;
    if (utc < d)
      break;
    utc -= d;
  }
  rtc->month = (uint8_t)(1 + i);
  rtc->mday = (uint8_t)(1 + utc);
}

bool rtc::settime(const rtc::datetime *rtc) {
  uint32_t utc, i, y;

  y = rtc->year - 1970;
  if (y > 2106 || !rtc->month || !rtc->mday)
    return false;

  utc = y / 4 * 1461;
  y %= 4;
  utc += y * 365 + (y > 2 ? 1 : 0);
  for (i = 0; i < 12 && i + 1 < rtc->month; i++) {
    utc += samurai[i];
    if (i == 1 && y == 2)
      utc++;
  }
  utc += rtc->mday - 1;
  utc *= 86400;
  utc += rtc->hour * 3600 + rtc->min * 60 + rtc->sec;

  utc -= (int32_t)(tz_ * 3600);

  return setutc(utc);
}

void utc_callback(void *) {
  sys_rtc.incutc();
}

#endif

void hrc_callback(void *) {
  sys_hrc.sync();
}

void hrc::sync() {
  if (count_bottom_top_ == 0xFFFF) {
    count_bottom_top_ = 0;
    count_top_++;
  } else {
    count_bottom_top_++;
  }
}

uint64_t hrc::current() { //200ns
  uint64_t res = 0;
  res = ((uint64_t)count_top_ << 32) + ((uint64_t)count_bottom_top_ << 16) + (uint64_t)GptVal(tim_);
  return res;
}

void hrc::wait_us(int us, uint64_t start_ticks) {
  int ticks = us * US_IN_TICKS;
  // uint64_t ep1 = current();
  uint64_t ep1, ep2;
  ep1 = 0==start_ticks? current(): start_ticks;
  while (true) {
    ep2 = current();
    if (ep2 > ep1 && (ep2 - ep1) > ticks){
      break;
    }
  }
}

uint64_t hrc::gettime_diff(uint64_t start) {
    uint64_t now = current();
    // while(now < start){
    //     now = current();
    // }
    uint64_t diff = llabs(now - start);
    return diff;
}

void hrc::delay(uint32_t ms) {
    if (ms != 0) {
        if (utils::rtos::kernel::state() == osKernelRunning) {
            utils::rtos::delay(ms);
        } else {
            wait_us(ms * 1000);
        }
    }
}

//hrc sys_hrc(pADI_TMR2);

} // namespace clock
} // namespace utils

extern "C" {
void GP_Tmr2_Int_Handler() {
  int sta = GptSta(pADI_GPT2);  //Timeout Event Occurred
  if ((1 << 0) & sta) {
//    utils::debug::printf("TMR2 interrupt: 0x%08x.\n", sta);
    GptClrInt(pADI_GPT2, BITM_TMR_CLRI_TMOUT);
    utils::clock::hrc_callback(nullptr);
  }
}
}
