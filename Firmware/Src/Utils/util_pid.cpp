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
