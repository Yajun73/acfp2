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

/**
 * @file util_abc.h
 * @author Yajun Hu (yajun.hu@neophotonics.com)
 * @brief Auto Bias Control
 * @version 0.1
 * @date 2018-12-20
 *
 * @copyright Copyright (c) 2018
 *
 */

#pragma once

#include <GptLib.h>
#include <stdint.h>

#include "util_ao.h"
#include "util_pid.h"

namespace utils {
namespace abc {

#define ABC_DEBUG  1
#define ADC_TABLE ABC_DEBUG



constexpr int MAXLENGTH = 256;

class Timer {
  public:
    Timer();

    void isr(void);
};

enum PHASE { XP, XI, XQ, YP, YI, YQ };

class Servo {
  public:
    Servo();
    ~Servo() = default;

    void setting(int, int, int, int);
    void setting(int *f, int *a, int *t, int *i) { *f = _freq_idx, *a = _amplitude, *t = _theta, *i = _demod_iter; };
    bool enable_dither(void) { return _dither_enable; }
    void enable_dither(bool ena);

    void dither1(int i, int freq, int amp);
    void dither1(int i);
    void dither2(int i, int freq, int amp);
    void dither2(int i);
    int dither1(void) { return _d1_phase; }
    int dither2(void) { return _d2_phase; }

    void demod_state(int i) { _demod_state = i, _demod_idx = 0; };
    int demod_state() { return _demod_state; }
    void demod_calc(int, F32 &, F32 &);
    void demod_now(int, F32 &, F32 &);
    float *demod_table(int, int &);
  #if ABC_DEBUG
    uint16_t *adc_table(int, int &);
    F32 *adc_iirtable(int, int &);
  #endif
    void change_theta(int);

    void mod(void);
    void demod(void);
    uint16_t mpd_ac_cur = 0;

    uint16_t mpd_ac_adc_get(void);
    uint16_t amp[6];

    float demod_sine() { return _sine;}
    float demod_cosine() { return _cosine;}

    constexpr static int IIR_TAPS = 3;
    bool iir_enable(void) { return _iir_enabled; }
    void iir_enable(bool sta) { _iir_enabled = sta; }
    bool iir_numerators(float *, float *, float *);
    void iir_numerators(float, float, float);
    bool iir_denominators(float *, float *, float *);
    void iir_denominators(float, float, float);

  private:
    uint16_t _dithers[2][MAXLENGTH];
    int _d1_phase, _d1_idx, _d1_freq;
    int _d2_phase, _d2_idx, _d2_freq;
    bool _dither_enable;
    float _demod_sine[MAXLENGTH];
    float _demod_cosine[MAXLENGTH];
    float _demods[MAXLENGTH];

    float _sine;
    float _cosine;
// #if ADC_TABLE
//    uint16_t _demods_adc[ADC_MAXLENGTH];
// #endif
    // float _demods_shadow[MAXLENGTH];
    int _demod_idx;
    int _demod_iter;
    int _demod_state;
    uint8_t _freq_idx;
    int _theta;
    uint16_t _amplitude;
    static constexpr uint16_t DITHER_BASE = 2048;
    static constexpr uint16_t AMP_MAX = 650;
    uint8_t dither_en_now = 0;
    uint64_t tick_step[10];
    uint8_t i = 0;

    bool _iir_enabled;
    float _iir_numerators[IIR_TAPS];
    float _iir_denominators[IIR_TAPS];
};

static constexpr int PH2DCCH_5668[6] = {2, 0, 1, 5, 3, 4};
static constexpr int BLACKOUT_TIME_IN_MS = 10;
#define DC_BIAS_RECORD  1
#if DC_BIAS_RECORD
  constexpr int RECORD_MAXLENGTH = 64;
#endif
class MZ_Controller_PID : public utils::PID {
  public:
    MZ_Controller_PID(int ph);
    ~MZ_Controller_PID() = default;

    int polarity() { return _polarity; }
    void polarity(int p) { _polarity = p; }

    int theta() { return _theta; }
    void theta(int t) { _theta = t; }

    int freq() { return _freq_idx; }
    void freq(int t) { _freq_idx = t; }

    void range(float min, float max) { _out_min = min, _out_max = max; }
    void range(float *min, float *max) { *min = _out_min, *max = _out_max; }

    int method(void) { return _method; }
    void method(int m) { _method = m; }

    float curr_demod(void) { return _curr_demod; }

    void fine(bool sta) { _fine = sta; }
    bool fine(void) { return _fine; }

    uint8_t vgar() { return _vgar; }
    void vgar(uint8_t v) { _vgar = v; }

    virtual F32 x(void) override;
    virtual F32 y(void) override;
    virtual void y(F32) override;

    void reset(bool r) { _reset = r;}
    bool reset() { return _reset;}

    int iter() { return _iter; }
    void iter(int t) { _iter = t; }

    bool iir_enable() { return _iir_enabled; }
    void iir_enable(bool s) { _iir_enabled = s; }

  private:
    int _ph;
    int _method; /* method 0-beating, 1-fundamental 1st, 2-fundamental 2nd */
    int _polarity;
    int _theta;
    float _out_min, _out_max;
    float _curr_demod;
    uint8_t _vgar;
    bool _fine;
    int _fine_cnt;
    int _freq_idx;
    bool _reset;
    bool _bias_update;
    bool _iir_enabled;
    int _iter;
};

class MZ_Controller_ButterFly {
  public:
    MZ_Controller_ButterFly(int ph) : _ph{ph}, _active{false}, _curr_step{1.0f}, _out_min{0.0f}, _out_max{4.0f} {
        _ch = PH2DCCH_5668[_ph];
    }
    ~MZ_Controller_ButterFly() = default;

    static constexpr float MINIMUM_STEP = 5.0f / 65535;

    bool active(void) { return _active; }
    void active(bool act) { _active = act; };

    float step(void) { return _curr_step; }
    void step(float _step) { _curr_step = _step; }

    void range(float min, float max) { _out_min = min, _out_max = max; }
    void range(float *min, float *max) { *min = _out_min, *max = _out_max; }

    float curr_demod(void) { return _curr_demod; }

    void service(void);

  private:
    int _ph;
    int _ch;
    bool _active;
    float _curr_step;
    float _out_min, _out_max;
    float _curr_demod;

    void output(float);
};


class ABC_Controller : public utils::ActiveObject {
  public:
    enum {PID, BUTTERFLY};
    ABC_Controller();
    ~ABC_Controller() = default;

    int algo(void) { return _algo; }
    void algo(int a) { _algo = a; }

    uint16_t loop_interval(void) { return _loop_interval; }
    void loop_interval(uint16_t t) { _loop_interval = t; }

    bool cip(void) { return _cip;};

  private:
    virtual void spin(void);
    int _algo;
    static constexpr int ABC_STACKSIZE = 32 * 256;//8192;
    uint16_t _loop_interval;

    bool _cip;
};

#if ABC_DEBUG

typedef struct{
    float time_tick;
    uint16_t loop_id;
    uint8_t phase_id;
    uint8_t reserved0;
    uint16_t phase_bias[6];
    uint8_t vgar;
    uint8_t converged;
    uint16_t reserved1;
    float sine_demod;
    float cosine_demod;
} log_struct;

constexpr int ADC_MAXLENGTH = 2048;
constexpr int LOG_MAXLENGTH = (8*1024)/sizeof(log_struct);

class ABC_Debug {
  public:
    enum {FREEZE, FREEZED, RECOVER};
    ABC_Debug();
    ~ABC_Debug();

    void logging(uint8_t ph);
    void log_clear(void);
    void log_en(bool en) { _log_enabled = en; }
    bool log_en() { return _log_enabled; }

    bool logging(void) { return _logging; }

    uint8_t * log_data() { return ((uint8_t *)_log_buf);}

    uint16_t log_length() { return (_log_id*sizeof(log_struct)); }

    uint16_t demods_adc[ADC_MAXLENGTH]; 
    F32 filtered_adc[ADC_MAXLENGTH];

  private:
    bool _log_enabled = false;

    log_struct _log_buf[LOG_MAXLENGTH];
    uint16_t _log_id = 0;
    uint16_t _loop_id = 0;
    bool _log_clear = true;
    bool _logging = false;
      
};

// extern ABC_Debug abc_debug;
#endif

} // namespace abc
} // namespace utils

extern utils::abc::Timer abc_tmr;
extern utils::abc::Servo abc_servo;
extern utils::abc::MZ_Controller_PID abc_mzms[];
extern utils::abc::MZ_Controller_ButterFly abc_mzms_bf[];
extern utils::abc::ABC_Controller abc_control;
extern utils::abc::ABC_Debug abc_debug;

