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

#include "util_pid.h"
// #include "app_vio.h"
#include "prj_common.h"

namespace utils {
void PID::active(bool state) {
    if (state == true) {
        _derivative = 0.0f;
        _integral = 0.0f;
    }
    _active = state;
    _prev_err = 0; //Clear error buf
    _last_err = 0;
    // error_initialize();
}

void PID::service(void) {
    if (_active) {
        auto input = x();
        auto output = update(_target - input, input);
        y(output);
    }
}
void PID::service_incremental(void) {
    if (_active) {
        _curr_x = x();
        _curr_deta_y = update_incremental(_target - _curr_x);
        y(_curr_deta_y);
    }
}
F32 PID::update(F32 error, F32 x) {
    F32 p;
    F32 i;
    F32 d;

    p = _gain[P] * error;
    _integral += error;
    if (_integral > _maximum_integral) {
        _integral = _maximum_integral;
    } else if (_integral < _minimum_integral) {
        _integral = _minimum_integral;
    }
    i = _gain[I] * _integral;
    d = _gain[D] * (_derivative - x);
    _derivative = x;

    _current_pids[P] = p;
    _current_pids[I] = i;
    _current_pids[D] = d;
    return p + i + d;
}

F32 PID::update_incremental(F32 error) {
    F32 p;
    F32 i;
    F32 d;

    if (error > _maximum_integral) {
        error = _maximum_integral;
    } else if (error < _minimum_integral) {
        error = _minimum_integral;
    }
    p = _gain[P] *(error - _last_err);
    i = _gain[I] * error;
    d = _gain[D] *(error - 2* _last_err + _prev_err);
    _prev_err = _last_err;
    _last_err = error;
    _current_pids[P] = p;
    _current_pids[I] = i;
    _current_pids[D] = d;
    return p + i + d;
}

PID::PID() {
#if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag)  return;
#endif
    _active = false;
    _gain[P] = 0.0f;
    _gain[I] = 0.0f;
    _gain[D] = 0.0f;
    _minimum_integral = 0.0f;
    _maximum_integral = 0.0f;
}

}
