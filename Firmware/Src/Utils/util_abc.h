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
#include "util_abc_dma.h"
namespace utils {
namespace abc {

#define ABC_DEBUG  1
#define ADC_TABLE ABC_DEBUG


constexpr int MAXLENGTH = 70;   //prevalue 256
constexpr int IIRMAXLENGTH = 700;

class Timer {
  public:
    Timer();

    void isr0(void);
    void isr1(void);
    void setting(int iTLd);
};

enum PHASE { XP, XI, XQ, YP, YI, YQ };

class Servo {
  public:
    enum {METHOD_DMA, METHOD_GPT};
    Servo();
    ~Servo() = default;
    
    uint8_t ServoMethod(){return _servo_method;}
    void ServoMethod(uint8_t method){_servo_method = method;}
    bool enDacSet(){return _en_dac_set;}
    void enDacSet(bool ena){_en_dac_set = ena; }
    bool enable_dither(void) { return _dither_enable; }
    void enable_dither(bool ena);
    #if 0
    /*Method_GPT IIR*/
    static constexpr uint16_t DITHER_BASE = 2048;
    void setting(int, int, int, int);
    void setting(int *f, int *a, int *t, int *i) { *f = _freq_idx, *a = _amplitude, *t = _theta, *i = _demod_iter; }

    void iir_setting(int *L, int *F, int *E) { *L = IIRLENGTH, *F = IIRLENGTH_First, *E = IIRLENGTH_End; }
    void iir_setting(int, int, int);
    void iir_coeff_setting(int, F32, F32, F32,uint16_t);
    float iir_coeff_amp(int);
    float iir_coeff_gain_P(int);
    float iir_coeff_den0_P(int);
    float iir_coeff_den1_P(int);

    void dither1(int i, int freq, int amp);
    void dither1(int i);
    void dither2(int i, int freq, int amp);
    void dither2(int i);
    int dither1(void) { return _d1_phase; }
    int dither2(void) { return _d2_phase; }

    void demod_state(int i) { _demod_state = i; } //, _demod_idx = 0;
    int demod_state() { return _demod_state; }

    void demod_calc_iir(int, F32 &, F32 &);
    void demod_now(int, F32 &, F32 &);
    float *demod_table(int, int &);

    void change_theta_iir(int,int);

    void mod(void);
    void demod_iir(void);
    #endif
    /*Method_DMA*/
    void DmaStart(void);
    void change_DitherAmp_aval(uint8_t ucChan, uint16_t Amp_aval) {AbcDma_DitherAmpSet(ucChan,Amp_aval);}
    void dmadone(bool done){dma_done = done;}
    bool dmadone(){return dma_done;}
    void dmaInProcess(bool flag){dma_inprocess = flag;}
    bool dmaInProcess(){return dma_inprocess;}
    void dmaPhase(uint8_t ph) {_dma_phase = ph;}
    uint8_t dmaPhase() {return _dma_phase;}

  private:
    uint8_t _servo_method;
    bool _dither_enable;
    int _theta;
    uint8_t dither_en_now = 0;
    /*Method_DMA*/
    bool _en_dac_set;
    bool dma_done;
    uint8_t _dma_phase;
    bool dma_inprocess =false;
    #if 1
     /*Method_GPT IIR*/
    uint16_t _dithers[2][MAXLENGTH];
    int _d1_phase, _d1_idx, _d1_freq;
    int _d2_phase, _d2_idx, _d2_freq;
    float _demod_sine[MAXLENGTH];
    float _demod_cosine[MAXLENGTH];
    float _demods[MAXLENGTH];
    float _iir_raw[IIRMAXLENGTH];
    float Output_iir[IIRMAXLENGTH];
    uint16_t iir_num = 0;
    bool iir_enable,iir_raw_done;
    float iir_coeff_gain_p,iir_coeff_gain_c,iir_coeff_Den0_p,iir_coeff_Den0_c,iir_coeff_Den1_p,iir_coeff_Den1_c;
    int _demod_idx;
    int _demod_iter;
    int _demod_state;
    uint8_t _freq_idx;
    uint16_t _amplitude;
    uint16_t IIRLENGTH,IIRLENGTH_First,IIRLENGTH_End,IIRLENGTH_DELAY;
    uint16_t usChildAmp;
    uint16_t usParentAmp;
    #endif

};
//_ph: XP(0),XI(1), XQ(2), YP(3),YI(4), YQ(5)
//_ch: XI(0),XQ(1), XP(2), YI(3),YQ(4), YP(5)
static constexpr int DCCH2PH_5668[6] = {1, 2, 0, 4, 5, 3};
static constexpr int PH2DCCH_5668[6] = {2, 0, 1, 5, 3, 4}; 
static constexpr int BLACKOUT_TIME_IN_MS = 10;

class MZ_Controller_PID : public utils::PID {
  public:
    MZ_Controller_PID(int ph) {
        _ph = ph;
        
        _ch = PH2DCCH_5668[_ph];
        #if HAS_MODULE_HITLESS
        if (a_cfp2::hitless_flag) return;
        #endif
        _polarity = 1;
        _target = 0;
        _out_min = 0.5f;
        _out_max = 4.0f;
        _method = 0;
        
        _stage = COARSE_STAGE;
        _stage_cnt = 0;
        last_hrc_tick = 0;
        ucTestPh = 6;
        if (0 == _ph || 3 == _ph) {
            fFineStageThresh = 100.0;   //50.0
            fFineStepThreshold = 0.001;
            fCoarStepThreshold = 0.0015;
        } else {
            fFineStageThresh = 1000.0;
            fFineStepThreshold = 0.001;
            fCoarStepThreshold = 0.0018;
        }
        // fFineStepThreshold = 0.0;
        // fCoarStepThreshold = 0.0;
        // fFineTuneStep = 0.0;
        // fFineStageThresh = 0;
    }
    ~MZ_Controller_PID() = default;

    int polarity() { return _polarity; }
    void polarity(int p) { _polarity = p; }

    int theta() { return gAbcCtrlPara.usDemodTheta[_ph]; }
    void theta(int t) { _theta = t; gAbcCtrlPara.usDemodTheta[_ph] = _theta; }

    int DitherAmp() { return gAbcCtrlPara.usDitherAmp_aval[_ph];}
    void DitherAmp(uint16_t usDitherAmp_aval) {AbcDma_DitherAmpSet(_ph,usDitherAmp_aval);}

    void range(float min, float max) { _out_min = min, _out_max = max; }
    void range(float *min, float *max) { *min = _out_min, *max = _out_max; }

    int method(void) { return _method; }
    void method(int m) { _method = m; }

    uint16_t fineThresh(void) { return fFineStageThresh; }
    void fineThresh(uint16_t t) { fFineStageThresh = t; }

    void demod_now(float &i,float &q) {i = fDemod[0]; q = fDemod[1];}
    float curr_demod(void) { return _curr_demod; }
    uint16_t *Dma_Demod_Table(uint16_t &Length);


    float last_y(void) { return last_out; }
    void last_y(float out) { last_out = out; }

    virtual F32 x(void) override;
    virtual F32 y(void) override;
    virtual void y(F32) override;

    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };

    int stage() { return _stage; }
    void stage(int s) { _stage = s; }

    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }
    int get_ph() { return _ph; }

    float fFineStepThreshold;
    float fCoarStepThreshold;
    float fFineTuneStep;

    float last_out;
    float prev_out;
    
  private:
    int _ph;
    int _ch;
    int _method; /* method 0-beating, 1-fundamental 1st, 2-fundamental 2nd */
    int _polarity;
    int _theta;
    float _out_min, _out_max;
    float fDemod[2];             //demod_sine, demod_cosine
    float _curr_demod;            //demod_root
    uint8_t ucTestPh;
    int _stage;
    int _stage_cnt;
    uint16_t ucVgaSet;
    uint16_t fFineStageThresh;
    uint64_t last_hrc_tick;
};

class ABC_Controller : public utils::ActiveObject {
  public:
    enum { PID, BUTTERFLY };
    ABC_Controller();
    ~ABC_Controller() = default;
    
    void initialize_default();
    uint16_t breath_ticks(void) { return _breath_ticks; }
    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    uint16_t vga_base;
    
  private:
    static constexpr int ABC_CTRL_STACKSIZE = 4 * 256;
    virtual void spin(void);
    uint16_t _breath_ticks = 0;
};

class ABC_polling : public utils::ActiveObject {
  public:
    static const uint8_t BIG_ENDIAN = 1;
    static const uint8_t LITTLE_ENDIAN = 0;
    bool dis_polling;

    ABC_polling();
    ~ABC_polling() = default;
    
    app::msa::MSA::REG_TYPE abc_within(uint16_t addr);
    uint16_t read_msa(uint16_t addr);
    void write_msa(uint16_t addr, uint16_t val);
    void write_msa_float(uint16_t start_addr, float data, uint8_t endian);
    float read_msa_float(uint16_t addr, uint8_t endian);
    void write_bits_msa(uint16_t addr, uint16_t bits, uint16_t val);  // bits 1 for write
    void write_bit_msa(uint16_t addr, uint8_t idx, uint8_t val);// idx: 0-15, val:0-1

    static void abc_collect_modulator_bias();
    static void abc_collect_cdm_gain_peak();
    uint16_t stage_get_all();
    static void abc_ctrl_status_refresh();
    static void adjust_cdm_drv_gain();

    static constexpr int PD_AVERAGE_COUNT = 5;
    uint16_t peak_dector[4][PD_AVERAGE_COUNT];
    float peak_dector_average[4];
    uint16_t gain[4];
    float get_average_peak(uint16_t ch);

    bool ENABLE_ABC_POLLING() { 
        return read_msa(0x9302) & (1 << app::msa::Bit_9302_EnABCPoll); 
    }
    void ENABLE_ABC_POLLING(bool en) {
        write_bit_msa(0x9302, app::msa::Bit_9302_EnABCPoll, en);
    } 
    bool ENABLE_CDM_GAIN_ADJ() { 
        return read_msa(0x9302) & (1 << app::msa::Bit_9302_EnCdmGainAdjust); 
    }
    void ENABLE_CDM_GAIN_ADJ(bool en) {
        write_bit_msa(0x9302, app::msa::Bit_9302_EnCdmGainAdjust, en);
    }
    uint16_t breath_ticks(void) { return _breath_ticks; }

  private:
    virtual void spin(void);


    uint16_t _module_vr1[app::msa::MSA::MODULE_VR1_SIZE];
    uint16_t _network_vr1[app::msa::MSA::NETWORK_VR1_SIZE];
    uint16_t _network_vr2[app::msa::MSA::NETWORK_VR2_SIZE];
    // uint16_t _host_vr1[app::msa::MSA::HOST_VR1_SIZE];
    // uint16_t _network_pm_vr2[app::msa::MSA::NETWORK_PM_VR2_SIZE];
    uint16_t _vendor_private[app::msa::MSA::VENDOR_PRIVATE_SIZE];
    uint16_t _ext_vendor_private[app::msa::MSA::EXT_VENDOR_PRIVATE_SIZE];
    // uint16_t _vendor_0xD800[app::msa::MSA::VENDOR_0xD800_SIZE];
    
    static constexpr int ABC_POLL_STACKSIZE = 8 * 256;
    uint16_t _breath_ticks = 0;
};

void call_every(uint64_t *last_time, float interval_seconds, void (*func)());

} // namespace abc
} // namespace utils

extern utils::abc::Timer abc_tmr;
extern utils::abc::Servo abc_servo;
extern utils::abc::MZ_Controller_PID abc_mzms[];

extern utils::abc::ABC_Controller abc_control;
extern utils::abc::ABC_polling abc_polling;
