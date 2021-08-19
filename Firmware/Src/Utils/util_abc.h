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
#include "app_msa.h"

namespace utils {
namespace abc {

constexpr int MAXLENGTH = 70;   //prevalue 256
constexpr int IIRMAXLENGTH = 70;

class Timer {
  public:
    Timer();

    void isr(void);
    void setting(int iTLd);
};

enum PHASE { XP, XI, XQ, YP, YI, YQ };

class Servo {
  public:
    Servo();
    ~Servo() = default;
    static constexpr uint16_t DITHER_BASE = 2048;
    void setting(int, int, int, int);
    void setting(int *f, int *a, int *t, int *i) { *f = _freq_idx, *a = _amplitude, *t = _theta, *i = _demod_iter; }
    bool enable_dither(void) { return _dither_enable; }
    void enable_dither(bool ena);
    bool enable_iir(void) { return _iir_enable; }
    void enable_iir(bool ena);
    void iir_setting(int *L, int *F, int *E) { *L = IIRLENGTH, *F = IIRLENGTH_First, *E = IIRLENGTH_End; }
    void iir_setting(int, int, int);
    void dither1(int i, int freq, int amp);
    void dither1(int i);
    void dither2(int i, int freq, int amp);
    void dither2(int i);
    int dither1(void) { return _d1_phase; }
    int dither2(void) { return _d2_phase; }

    void demod_state(int i) { _demod_state = i; } //, _demod_idx = 0;
    int demod_state() { return _demod_state; }
    void demod_calc(int, F32 &, F32 &);
    void demod_calc_iir(int, F32 &, F32 &);
    void demod_now(int, F32 &, F32 &);
    float *demod_table(int, int &);
    void change_theta(int);
    void change_theta(int,int);

    void mod(void);
    void demod(void);
    void demod_iir(void);
    void iir_coeff_setting(int, F32, F32, F32,uint16_t);
    float iir_coeff_amp(int);
    float iir_coeff_gain_P(int);
    float iir_coeff_den0_P(int);
    float iir_coeff_den1_P(int);
    
    void AbcType(uint8_t ucType);
    uint8_t AbcType(void);

  private:
    uint16_t _dithers[2][MAXLENGTH];
    int _d1_phase, _d1_idx, _d1_freq;
    int _d2_phase, _d2_idx, _d2_freq;
    bool _dither_enable,_iir_enable;
    float _demod_sine[MAXLENGTH];
    float _demod_cosine[MAXLENGTH];
    float _demods[MAXLENGTH];
    float _iir_raw[IIRMAXLENGTH];
    float Output_iir[IIRMAXLENGTH];
    uint16_t iir_num = 0;
    bool iir_enable,iir_raw_done;
    float iir_coeff_gain_p,iir_coeff_gain_c,iir_coeff_Den0_p,iir_coeff_Den0_c,iir_coeff_Den1_p,iir_coeff_Den1_c;
//    float fbuf[48];
//    float results_iir[48];
    // float _demods_shadow[MAXLENGTH];
    int _demod_idx;
    int _demod_iter;
    int _demod_state;
    uint8_t _freq_idx;
    int _theta;
    uint16_t _amplitude;
    uint16_t IIRLENGTH,IIRLENGTH_First,IIRLENGTH_End,IIRLENGTH_DELAY;
    uint16_t usChildAmp;
    uint16_t usParentAmp;
    uint8_t dither_en_now = 0;
    uint8_t ucAbcFunctionType = 0;
};

static constexpr int PH2DCCH_5668[6] = {2, 0, 1, 5, 3, 4};
static constexpr int BLACKOUT_TIME_IN_MS = 10;

class MZ_Controller_PID : public utils::PID {
  public:
    MZ_Controller_PID(int ph) : _ph{ph}, _polarity{1}, _out_min{0.0f}, _out_max{4.0f}, _method{0} {
        _ch = PH2DCCH_5668[_ph];
        _stage = COARSE_STAGE;
        _stage_cnt = 0;
    }
    ~MZ_Controller_PID() = default;

    int polarity() { return _polarity; }
    void polarity(int p) { _polarity = p; }

    int theta() { return _theta; }
    void theta(int t) { _theta = t; }

    void range(float min, float max) { _out_min = min, _out_max = max; }
    void range(float *min, float *max) { *min = _out_min, *max = _out_max; }

    int method(void) { return _method; }
    void method(int m) { _method = m; }

    float curr_demod(void) { return _curr_demod; }

    virtual F32 x(void) override;
    virtual F32 y(void) override;
    virtual void y(F32) override;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };

    int stage() { return _stage; }
    void stage(int s) { _stage = s; }

    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    int get_ph() { return _ph; }
  private:
    int _ph;
    int _ch;
    int _method; /* method 0-beating, 1-fundamental 1st, 2-fundamental 2nd */
    int _polarity;
    int _theta;
    float _out_min, _out_max;
    float _curr_demod;
    int _stage;
    int _stage_cnt;
};

// class MZ_Controller_ButterFly {
//   public:
//     MZ_Controller_ButterFly(int ph) : _ph{ph}, _active{false}, _curr_step{1.0f}, _out_min{0.0f}, _out_max{4.0f} {
//         _ch = PH2DCCH_5668[_ph];
//     }
//     ~MZ_Controller_ButterFly() = default;

//     static constexpr float MINIMUM_STEP = 5.0f / 65535;

//     bool active(void) { return _active; }
//     void active(bool act) { _active = act; };

//     float step(void) { return _curr_step; }
//     void step(float _step) { _curr_step = _step; }

//     void range(float min, float max) { _out_min = min, _out_max = max; }
//     void range(float *min, float *max) { *min = _out_min, *max = _out_max; }

//     float curr_demod(void) { return _curr_demod; }

//     void service(void);
    
//     int get_ph() { return _ph; }
//   private:
//     int _ph;
//     int _ch;
//     bool _active;
//     float _curr_step;
//     float _out_min, _out_max;
//     float _curr_demod;

//     void output(float);
// };

class ABC_Controller : public utils::ActiveObject {
  public:
    // enum { PID, BUTTERFLY };
    ABC_Controller();
    ~ABC_Controller() = default;

    // int algo(void) { return _algo; }
    // void algo(int a) { _algo = a; }

    #ifdef DEBUG
    uint64_t _start_ticks;
    // bool isSteady();
    #endif
    
  private:
    static constexpr int ABC_CTRL_STACKSIZE = 4 * 256;
    virtual void spin(void);
    // int _algo;
    // void check_imc(void);
};

class ABC_polling : public utils::ActiveObject {
  public:
    static const uint8_t BIG_ENDIAN = 1;
    static const uint8_t LITTLE_ENDIAN = 0;
    ABC_polling();
    ~ABC_polling() = default;
    
    app::msa::MSA::REG_TYPE abc_within(uint16_t addr);
    uint16_t read_msa(uint16_t addr);
    void write_msa(uint16_t addr, uint16_t val);
    void write_msa_float(uint16_t start_addr, float data, uint8_t endian);

  private:
    virtual void spin(void);
    void abc_collect_modulator_bias();
    void abc_collect_cdm_gain_peak();
    uint16_t abc_stage_get_all();
    void abc_demod_get_all();

    uint16_t _module_vr1[app::msa::MSA::MODULE_VR1_SIZE];
    uint16_t _network_vr1[app::msa::MSA::NETWORK_VR1_SIZE];
    uint16_t _network_vr2[app::msa::MSA::NETWORK_VR2_SIZE];
    // uint16_t _host_vr1[app::msa::MSA::HOST_VR1_SIZE];
    // uint16_t _network_pm_vr2[app::msa::MSA::NETWORK_PM_VR2_SIZE];
    uint16_t _vendor_private[app::msa::MSA::VENDOR_PRIVATE_SIZE];
    uint16_t _ext_vendor_private[app::msa::MSA::EXT_VENDOR_PRIVATE_SIZE];
    static constexpr int ABC_POLL_STACKSIZE = 4 * 256;
};

} // namespace abc
} // namespace utils

extern utils::abc::Timer abc_tmr;
extern utils::abc::Servo abc_servo;
extern utils::abc::MZ_Controller_PID abc_mzms[];
// extern utils::abc::MZ_Controller_ButterFly abc_mzms_bf[];
extern utils::abc::ABC_Controller abc_control;
extern utils::abc::ABC_polling abc_polling;