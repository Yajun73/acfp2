#pragma once

#include <stdint.h>

namespace utils {

using F32 = float;
using U32 = uint32_t;

class PID {
  public:
    virtual void active(bool state);
    virtual bool active(void) { return _active; }

    void service(void);
    void service_incremental(void);

    void target(F32 value) { _target = value; }
    F32 target(void) { return _target; }

    void gain(F32 p, F32 i, F32 d) {
        _gain[P] = p;
        _gain[I] = i;
        _gain[D] = d;
    }
    void integral_range(F32 minimum, F32 maximum) {
        _minimum_integral = minimum;
        _maximum_integral = maximum;
    }
    F32 gain_P() { return _gain[P]; }
    F32 gain_I() { return _gain[I]; }
    F32 gain_D() { return _gain[D]; }
    F32 current_P() { return _current_pids[P]; }
    F32 current_I() { return _current_pids[I]; }
    F32 current_D() { return _current_pids[D]; }
    F32 integral_MIN() { return _minimum_integral; }
    F32 integral_MAX() { return _maximum_integral; }
    // void error_initialize(){_prev_err=0;_last_err=0;}

    // F32 integral() { return _integral; }
    // F32 derivative() { return _derivative; }

    PID();
    ~PID() = default;

  protected:
    static constexpr U32 GAIN_COUNT = 3;

    enum { P, I, D };

    virtual F32 x(void) = 0;
    virtual void y(F32) = 0;
    virtual F32 y(void) = 0;

    F32 update(F32 error, F32 x);
    F32 update_incremental(F32 error);

    bool _active;
    F32 _target;
    F32 _derivative;
    F32 _integral;
    F32 _maximum_integral;
    F32 _minimum_integral;
    F32 _gain[GAIN_COUNT];
    F32 _current_pids[GAIN_COUNT];
    F32 _prev_err; //err(k-2)
    F32 _last_err; //err(k-1)
    F32 _curr_x;
    F32 _curr_y;
    F32 _curr_deta_y;
};
}
