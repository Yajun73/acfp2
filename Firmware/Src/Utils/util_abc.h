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


#define ADC_TABLE ABC_DEBUG

#if   ABC_GPT
constexpr int MAXLENGTH = 256;
constexpr int IIRMAXLENGTH = 600;
#endif

class Timer {
  public:
    Timer();
    #if   ABC_GPT
    void isr(void);
    void setting(int iTLd);
    #else
    void isr0(void);
    void isr1(void);
    #endif
};

enum PHASE { XP, XI, XQ, YP, YI, YQ };

class Servo {
  public:
    Servo();
    ~Servo() = default;
    
    #if   ABC_GPT
    /*Method_GPT IIR*/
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

    void demod_state(int i) { _demod_state = i; };
    int demod_state() { return _demod_state; }
    void demod_calc(int, int , F32 &, F32 &);
    void demod_now(int, F32 &, F32 &);
    float *demod_table(int, int &);
    void change_theta(int);
    void change_theta(int t, int ph, bool iir_en);

    void mod(void);
    void demod(void);
    uint16_t mpd_ac_cur = 0;

    uint16_t mpd_ac_adc_get(void);
    uint16_t amp[6];

    float demod_sine() { return _sine;}
    float demod_cosine() { return _cosine;}

    constexpr static int IIR_TAPS = 3;
    bool iir_enable(void) { return _iir_enabled; }
    void iir_enable(bool sta);
    bool iir_numerators(float *, float *, float *);
    void iir_numerators(float, float, float);
    bool iir_denominators(float *, float *, float *);
    void iir_denominators(float, float, float);

    bool enDacSet(){return _en_dac_set;}
    void enDacSet(bool ena){_en_dac_set = ena; }
    uint8_t ServoMethod(){return _servo_method;}
    void ServoMethod(uint8_t method){_servo_method = method;}
    #else
    enum {METHOD_DMA, METHOD_GPT};
    uint8_t ServoMethod(){return _servo_method;}
    void ServoMethod(uint8_t method){_servo_method = method;}
    bool enDacSet(){return _en_dac_set;}
    void enDacSet(bool ena){_en_dac_set = ena; }
    bool enable_dither(void) { return _dither_enable; }
    void enable_dither(bool ena);
    /*Method_DMA*/
    void DmaStart(void);
    void change_DitherAmp_aval(uint8_t ucChan, uint16_t Amp_aval) {AbcDma_DitherAmpSet(ucChan,Amp_aval);}
    void dmadone(bool done){dma_done = done;}
    bool dmadone(){return dma_done;}
    void dmaInProcess(bool flag){dma_inprocess = flag;}
    bool dmaInProcess(){return dma_inprocess;}
    void dmaPhase(uint8_t ph) {_dma_phase = ph;}
    uint8_t dmaPhase() {return _dma_phase;}
    float *Dma_Demod_Table(uint16_t &Length);
    #endif

  private:

    #if   ABC_GPT
    uint16_t _dithers[2][MAXLENGTH];
    int _d1_phase, _d1_idx, _d1_freq;
    int _d2_phase, _d2_idx, _d2_freq;
    bool _dither_enable;
    float _demod_sine[MAXLENGTH];
    float _demod_cosine[MAXLENGTH];
    float _demods[MAXLENGTH];
    uint16_t iir_demods_adc[IIRMAXLENGTH];
    float filtered_demod_adc[IIRMAXLENGTH];
    float _sine;
    float _cosine;

    int _demod_idx;
    int _demod_iter;
    int _demod_state;
    uint8_t _freq_idx;
    int _theta;
    uint16_t _amplitude;
    uint16_t IIRLENGTH,IIRLENGTH_First,IIRLENGTH_End;
    static constexpr uint16_t DITHER_BASE = 2048;
    static constexpr uint16_t AMP_MAX = 2047; //650
    uint8_t dither_en_now = 0;
    uint64_t tick_step[10];
    // uint8_t i = 0;

    bool _iir_enabled;
    float _iir_numerators[IIR_TAPS];
    float _iir_denominators[IIR_TAPS];

    bool _en_dac_set;
    uint8_t _servo_method;
    #else
    uint8_t _servo_method;
    bool _dither_enable;
    int _theta;
    uint8_t dither_en_now = 0;
    /*Method_DMA*/
    bool _en_dac_set;
    bool dma_done;
    uint8_t _dma_phase;
    bool dma_inprocess =false;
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
        #if   ABC_GPT
        _ph = ph;
        _ch = PH2DCCH_5668[_ph];
        if (a_cfp2::hitless_flag) return;
        _polarity = 1;
        _out_min = 0.3f;
        _out_max = 2.7f;
        _method = 0;
        // _vgar = 10;
        _fine = false;
        _fine_cnt = 0;
        _reset = false;
        _bias_update = true;
        _iir_enabled = false;

        _stage = COARSE_STAGE;
        _stage_cnt = 0;
        last_hrc_tick = 0;
        ucTestPh = 6;

        if (0 == _ph || 3 == _ph) {
            _iter = 3;  //FREQ_IIR_SAMP_CYCLE[1]
            fFineStageThresh = 200.0;   //50.0
            fFineStepThreshold = 0.001;
            fCoarStepThreshold = 0.0015;
        } else {
            _iter = 1;  //FREQ_IIR_SAMP_CYCLE[0]
            fFineStageThresh = 500.0;
            fFineStepThreshold = 0.001;
            fCoarStepThreshold = 0.0018;
        }
        
        #else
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

        // if (0 == _ph || 3 == _ph) {
        //     fFineStageThresh = 80.0;   //50.0
        //     fFineStepThreshold = 0.0008;
        //     fCoarStepThreshold = 0.0015;
        // } else {
        //     fFineStageThresh = 500.0;
        //     fFineStepThreshold = 0.001;
        //     fCoarStepThreshold = 0.002;
        // }
        #endif

    }
    ~MZ_Controller_PID() = default;

    #if   ABC_GPT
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

    uint8_t vgar() { return ucVgaSet; }
    void vgar(uint8_t v) { ucVgaSet = v; }

    virtual F32 x(void) override;
    virtual F32 y(void) override;
    virtual void y(F32) override;

    void reset(bool r) { _reset = r;}
    bool reset() { return _reset;}

    int iter() { return _iter; }
    void iter(int t) { _iter = t; }

    bool iir_enable() { return _iir_enabled; }
    void iir_enable(bool s) { _iir_enabled = s; }

    void dither_factor(float factor) { _dither_factor = factor; }
    float dither_factor() { return _dither_factor; }
    
    void demod_now(float &i,float &q) {i = fDemod[0]; q = fDemod[1];}
    enum { COARSE_STAGE = 0, FINE_STAGE = 1 };

    
    int DitherAmp() { return _amp;}
    void DitherAmp(uint16_t usDitherAmp_aval) {_amp= usDitherAmp_aval; _dval_amp = ABC_DITHER_AMP_TO_CODE(_amp);}

    uint16_t fineThresh(void) { return fFineStageThresh; }
    void fineThresh(uint16_t t) { fFineStageThresh = t; }

    int stage() { return _stage; }
    void stage(int s) { _stage = s; }

    virtual void active(bool state) override;
    virtual bool active(void) { return utils::PID::active(); }

    float last_y(void) { return last_out; }
    void last_y(float out) { last_out = out; }

    float fFineStepThreshold;
    float fCoarStepThreshold;
    float fFineTuneStep;

    float last_out;
    float prev_out;
    #else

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
    uint16_t vgar() {return ucVgaSet; }
    float fFineStepThreshold;
    float fCoarStepThreshold;
    float fFineTuneStep;

    float last_out;
    float prev_out;
    #endif
    
  private:
    #if   ABC_GPT
    int _ph;
    int _ch;
    int _method; /* method 0-beating, 1-fundamental 1st, 2-fundamental 2nd */
    int _polarity;
    int _theta;
    float _out_min, _out_max;
    float _curr_demod;
    // uint8_t _vgar;
    uint16_t ucVgaSet;
    bool _fine;
    int _fine_cnt;
    int _freq_idx;
    bool _reset;
    bool _bias_update;
    bool _iir_enabled;
    int _iter;
    float _sin[3];
    uint8_t _sin_index;
    int _sin_polarity;
    float _dither_factor;

    float fDemod[2];             //demod_sine, demod_cosine
    uint8_t ucTestPh;
    int _stage;
    int _stage_cnt;

    uint16_t fFineStageThresh;
    uint64_t last_hrc_tick;
    uint16_t _amp;
    uint16_t _dval_amp;
    #else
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
    #endif
};

class ABC_Controller : public utils::ActiveObject {
  public:
    // enum { PID, BUTTERFLY };
    ABC_Controller();
    ~ABC_Controller() = default;
    
    void initialize_default();
    uint16_t breath_ticks(void) { return _breath_ticks; }
    #ifdef DEBUG
    uint64_t _start_ticks;
    #endif
    uint16_t vga_base;
    uint16_t vga_gain_base;       //for child, based on VGA_DEBUG_GAIN_OLDVAL
    uint8_t vga_gain_base_parent; //for parent, TODO: better change to uint16_t in next hitless version, based on VGA_DEBUG_GAIN_OLDVAL
    
  private:
    static constexpr int ABC_CTRL_STACKSIZE = 4 * 256;
    virtual void spin(void);
    uint16_t _breath_ticks = 0;
};

#if ABC_DEBUG

typedef struct __attribute__((__packed__)){
    float time_tick;
    float phase_bias;
    float sine_demod;
    float cosine_demod;
    float curr_demod;
    uint16_t loop_id;
    uint8_t phase_id;
    uint8_t converged;
    uint16_t vgar;
    uint16_t reserved0;
    uint32_t reserved1;
} log_struct;
#if   ABC_GPT
constexpr int DEMOD_LENGTH = IIRMAXLENGTH;  //ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1])*ABC_LCM_LEN
#else
constexpr int DEMOD_LENGTH = ABC_DATA_LEN;
#endif
constexpr int LOG_MAXLENGTH = (4*1024)/sizeof(log_struct);  //8*1024/32=256, 4*1024/32=128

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

    uint16_t log_length() { return _log_id; }

    void demod_tab_clear(void);

    uint16_t export_abc_log(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_log_count, uint16_t *remain_count); 
    uint16_t export_abc_tab(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_data_count, uint16_t *remain_count, uint8_t data_type); 
    
    void demod_tab_ph(uint16_t ph) { _demod_tab_ph = ph; }
    uint16_t demod_tab_ph() { return _demod_tab_ph; }

    uint16_t demods_adc[DEMOD_LENGTH];       //ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1])*ABC_LCM_LEN
    float filtered_demod_adc[DEMOD_LENGTH];  //ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1])*ABC_LCM_LEN

    volatile bool en_demod_copy = false;

  private:
    bool _log_enabled = false;
    uint16_t _demod_tab_ph = 0;
    log_struct _log_buf[LOG_MAXLENGTH];
    uint16_t _log_id = 0;
    uint16_t _loop_id = 0;
    bool _log_clear = true;
    bool _logging = false;
      
};

// extern ABC_Debug abc_debug;
#endif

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
    uint16_t gain[4]; //reserved point
    //below is new added params
    float demodCalcFactor_child;
    float demodCalcFactor_parent;
    uint16_t vga_gain_base_new;
    uint16_t vga_gain_base_parent_new;    
    //reserved for new hitless params
    uint8_t reserved[4*0x400 - 4 - 4 - 2 - 2]; // consider addr alignment(4byte)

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


#if ABC_DEBUG
extern utils::abc::ABC_Debug abc_debug;
#endif