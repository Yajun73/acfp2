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
// #include <cmath>
#include "ADuCM410.h"
#include <arm_math.h>
#include <cassert>
#include <debugio.h>

#include <DacLib.h>

#include "prj_common.h"

#include "mcu_adc.h"
#include "mcu_dac.h"
#include "util_abc.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_rtos.h"

#include "bd_ad5592.h"

// extern "C" {
// float arm_sin_f32(float);
// float arm_cos_f32(float);
// void arm_mult_f32(const float*, const float*, float*, uint32_t);
// void arm_mean_f32(const float*, uint32_t, float*);
// #define PI (3.1415926f)
// }

namespace utils {
namespace abc {


Timer::Timer() {
    GptLd(pADI_GPT1, 50);//80M/4/200, 100kHZ
    #ifdef ADUCM410_S1_SW_PK
      GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);
    #else
      GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);
    #endif
    NVIC_SetPriority(GPT1_IRQn, 2);
    NVIC_EnableIRQ(GPT1_IRQn);
}

void Timer::isr(void) {
    // utils::debug::printf("abc ticking %lld.\n", sys_hrc.current());
    abc_servo.mod();
    abc_servo.demod();
    // abc_servo.mod();
}

static constexpr int FREQ_DIVISORS[][4] = {{28, 21, 12, 84},
                                           {35, 14, 10, 70},
                                           {40, 24, 15, 120},
                                           {45, 30, 18, 90},
                                           {45, 36, 20, 180},
                                           {56, 42, 24, 168},
                                           {63, 18, 14, 126},
                                           // {66, 55, 30, 330},
                                           {70, 28, 20, 140},
                                           {70, 30, 21, 210},
                                           {75, 50, 30, 150},
                                           // {77, 44, 28, 308},
                                           {80, 48, 30, 240},
                                           // {84, 60, 35, 420},
                                           {84, 63, 36, 252},
                                           {90, 60, 36, 180},
                                           // {90, 72, 40, 360},
                                           {99, 22, 18, 198},
                                           {42, 56, 168, 168}};
static constexpr int FREQ_DIVISORS_LEN =
    sizeof(FREQ_DIVISORS) / (sizeof(int) * 4);

Servo::Servo() {
    _dither_enable = false;
    if (a_cfp2::hitless_flag) return;
    _freq_idx = 0;
    _demod_iter = 1;
    _d1_phase = -1;
    _d2_phase = -1;
    _iir_enabled = false;
    _iir_numerators[0] = 1.4845E-2f;
    _iir_numerators[1] = 0.f;
    _iir_numerators[2] = -1.4845E-2f;
    _iir_denominators[0] = 1.0f;
    _iir_denominators[1] = -1.79998E0f;
    _iir_denominators[2] = 9.70311E-1f;
    memset(tick_step, 0, sizeof(uint64_t)*10);
}

bool Servo::iir_numerators(float *n0, float *n1, float *n2) {
    *n0 = _iir_numerators[0];
    *n1 = _iir_numerators[1];
    *n2 = _iir_numerators[2];
    return true;
}

void Servo::iir_numerators(float n0, float n1, float n2) {
    _iir_numerators[0] = n0;
    _iir_numerators[1] = n1;
    _iir_numerators[2] = n2;
}

bool Servo::iir_denominators(float *d0, float *d1, float *d2) {
    *d0 = _iir_denominators[0];
    *d1 = _iir_denominators[1];
    *d2 = _iir_denominators[2];
    return true;
}

void Servo::iir_denominators(float d0, float d1, float d2) {
    _iir_denominators[0] = d0;
    _iir_denominators[1] = d1;
    _iir_denominators[2] = d2;
}

void Servo::dither1(int ph, int freq, int amp) {
    _d1_phase = ph, _d1_idx = 0, _d1_freq = freq;
    auto phase_off = (0 == ph || 3 == ph) ? 0 : 0;
    
    if( (0 == ph) || (3 == ph) ){
        float temp = (float)amp * 0.43f/0.55f;
        amp = (int)temp;
    }
    for (int i = 0; i < freq; i++) {
        _dithers[0][i] = (uint16_t)(DITHER_BASE + arm_sin_f32(2 * PI * i / freq + phase_off*PI) * amp);
        // _dithers[0][i] = sqrt(((2.5/3)*(2.5/3) - 0.49)*amp/656*arm_sin_f32(2 * PI * i / freq + PI) + 0.49) *3/2.5*4095;
    }
}
void Servo::dither1(int ph) {
    dither1(ph, FREQ_DIVISORS[_freq_idx][0], _amplitude);
}
void Servo::dither2(int ph, int freq, int amp) {
    _d2_phase = ph, _d2_idx = 0, _d2_freq = freq;
    auto phase_off = (0 == ph || 3 == ph) ? 0 : 0;
    if( (0 == ph) || (3 == ph) ){
        float temp = (float)amp * 0.43f/0.55f;
        amp = (int)temp;
    }
    for (int i = 0; i < freq; i++) {
        _dithers[1][i] = (uint16_t)(DITHER_BASE + arm_sin_f32(2 * PI * i / freq + phase_off*PI) * amp);
        // _dithers[1][i] = sqrt(((2.5/3)*(2.5/3) - 0.49)*amp/656*arm_sin_f32(2 * PI * i / freq + PI) + 0.49) *3/2.5*4095;
    }
}
void Servo::dither2(int ph) {
    dither2(ph, FREQ_DIVISORS[_freq_idx][1], _amplitude);
}

void Servo::setting(int freq_idx, int amplitude, int theta, int iter) {
    assert(freq_idx < FREQ_DIVISORS_LEN);
    assert(amplitude <= AMP_MAX && amplitude >= 0);
    assert(theta >= -360 && theta <= 360);
    _freq_idx = freq_idx;
    _amplitude = amplitude;
    _theta = theta;
    _demod_iter = iter;
    // int d1_freq = FREQ_DIVISORS[_freq_idx][0];
    // int d2_freq = FREQ_DIVISORS[_freq_idx][1];
    // int demod_freq = FREQ_DIVISORS[_freq_idx][2];
    // int demod_iter = FREQ_DIVISORS[_freq_idx][3];
    // for (int i = 0; i < d1_freq; i++) {
    //     _dithers[0][i] = PHN_BASE + arm_sin_f32(2 * PI * i / d1_freq) *
    //     _amplitude;
    // }
    // for (int i = 0; i < d2_freq; i++) {
    //     _dithers[1][i] = PHN_BASE + arm_sin_f32(2 * PI * i / d2_freq) *
    //     _amplitude;
    // }
    // for (int i = 0; i < demod_iter; i++) {
    //     _demod_sine[i] =
    //         arm_sin_f32(2 * PI * i / demod_freq + theta / 360 * 2 * PI);
    //     _demod_cosine[i] =
    //         arm_cos_f32(2 * PI * i / demod_freq + theta / 360 * 2 * PI);
    // }
    // change_theta(theta);
}

void Servo::change_theta(int t) {
    _theta = t;
    int demod_freq = FREQ_DIVISORS[_freq_idx][2];
    int demod_iter = FREQ_DIVISORS[_freq_idx][3];
    for (int i = 0; i < demod_iter; i++) {
        float angel = 2 * PI * i / demod_freq + 1.0f * t / 360 * 2 * PI;
        _demod_sine[i] = arm_sin_f32(angel);
        _demod_cosine[i] = arm_cos_f32(angel);
    }
}

void Servo::enable_dither(bool ena) {   
    // _dither_enable = ena;
    if (!ena) { // disable
        _d1_phase = -1;
        _d2_phase = -1;
        // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);
        // pADI_ADC->ADCSEQ |= 1;//en sequencer

        // dither_en_now = 0;
    }else if( (!_dither_enable) && (ena) ){ // from disable to enable
        mcu_adc.ADC_sequence = false;
        while(!mcu_adc.ADC_single);
        // wait ADC handling finished in sequence ISR

    }

    _dither_enable = ena;
}


static ADI_DACx_TypeDef *PHASE_VDACs[6] = {//DITHER
    pADI_DAC10,  // XPN
    pADI_DAC0,  // XIN
    pADI_DAC5,  // XQN
    pADI_DAC11,  // YPN
    pADI_DAC6,  // YIN
    pADI_DAC7   // YQN
};

#define abc_adc_method 1//0 for single sample, 1 for sequence ain2ain3
void Servo::mod(void) {
    if (_dither_enable) {
        if(0 == dither_en_now){
            // disable ADC sequence sample
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
            NVIC_DisableIRQ(SEQ_IRQn);//disable sequence interrupt
            pADI_ADC->ADCSEQ &= ~(((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN))); 

            // enable signal channel sample
            AdcPinSingleExt(SING_END_CHAN_REFN_AIN2);
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
            dither_en_now = 1;
        }

        for (int i = 0; i < 6; i++) {
            if (i != _d1_phase && i != _d2_phase)
                PHASE_VDACs[i]->DACDAT = DITHER_BASE << 16;
            else if (i == _d1_phase)
                PHASE_VDACs[i]->DACDAT =
                    _dithers[0][_d1_idx++ % _d1_freq] << 16;
            else if (i == _d2_phase)
                PHASE_VDACs[i]->DACDAT =
                    _dithers[1][_d2_idx++ % _d2_freq] << 16;
        }

    } else {
        if(1 == dither_en_now){
            for (int i = 0; i < 6; i++){
                PHASE_VDACs[i]->DACDAT = DITHER_BASE << 16;
            }

            // enable ADC sequence sample
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
            mcu_adc.ADC_sequence = true; 

            pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));             
            NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion



            dither_en_now = 0;
        }
        // static int tmp = 0;
        // // if (++tmp % 20 == 0) {
        //     if(!(pADI_ADC->ADCSEQS & (1 << 2))){
        //         AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);
        //         pADI_ADC->ADCSEQ |= 1;//en sequencer
        //         dither_en_now = 0;
        //     }
        // // }
    }
}

void Servo::demod(void) {
    if(0 == dither_en_now){
        return;
    }
    switch (_demod_state) {
        case 1 /* beating synchronization */:
        case 2 /* beating demodulation */: {
            if (1 == _demod_state) {
                if ((_d1_idx % FREQ_DIVISORS[_freq_idx][3] == 0) &&
                    (_d2_idx % FREQ_DIVISORS[_freq_idx][3] == 0)) {
                    _demod_state = 2;
                    memset(_demods, 0, MAXLENGTH * sizeof(float));
                    _demod_idx = 0;
                }
            }
            if (2 == _demod_state) {
                mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::POST_MPDXY_AC_MCU2ADC, true);
                #if ADC_TABLE
                    if (_demod_idx < ADC_MAXLENGTH){
                        abc_debug.demods_adc[_demod_idx] = mpd_ac_cur;
                    }
                #endif
                _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][3]] += mpd_ac_cur;               
                if (_demod_idx == FREQ_DIVISORS[_freq_idx][3] * _demod_iter)
                    _demod_state = 0;
            }
        } break;

        case 3 /* fundamental 1st order synchronization */:
        case 4 /* fundamental 1st order demodulation */: {
            if (3 == _demod_state) {
                if (_d1_idx % FREQ_DIVISORS[_freq_idx][2] == 0) {
                    _demod_state = 4;
                    memset(_demods, 0, MAXLENGTH * sizeof(float));
                    _demod_idx = 0;
                }
            }
            if (4 == _demod_state) {
                mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::POST_MPDXY_AC_MCU2ADC, true); 
                #if ADC_TABLE
                    if (_demod_idx < ADC_MAXLENGTH){
                        abc_debug.demods_adc[_demod_idx] = mpd_ac_cur;
                    }
                #endif             
                _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][2]] += mpd_ac_cur;
                if (_demod_idx == FREQ_DIVISORS[_freq_idx][2] * _demod_iter)
                    _demod_state = 0;
            }
        } break;

        case 5 /* fundamental 2nd order synchronization */:
        case 6 /* fundamental 2nd order demodulation */: {
            if (5 == _demod_state) {
                if (_d1_idx % (FREQ_DIVISORS[_freq_idx][2] * 2) == 0) {
                    _demod_state = 6;
                    memset(_demods, 0, MAXLENGTH * sizeof(float));
                    _demod_idx = 0;
                }
            }
            if (6 == _demod_state) {
                mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::POST_MPDXY_AC_MCU2ADC, true); 
                #if ADC_TABLE
                    if (_demod_idx < ADC_MAXLENGTH){
                        abc_debug.demods_adc[_demod_idx] = mpd_ac_cur;
                    }
                #endif 
                _demods[_demod_idx++ % (FREQ_DIVISORS[_freq_idx][2] * 2)] += mpd_ac_cur;
                if (_demod_idx == FREQ_DIVISORS[_freq_idx][2] * _demod_iter * 2)
                    _demod_state = 0;
            }
        } break;
    }
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);
}

void Servo::demod_calc(int method, F32 &real, F32 &img) {
    F32 sine_component = 0.0f, cosine_component = 0.0f;
    int length;
    static F32 results[MAXLENGTH];
    static F32 fbuf[MAXLENGTH];

    if (_iir_enabled) {
        length = FREQ_DIVISORS[_freq_idx][2] * 96;
        assert(length < ADC_MAXLENGTH);
        abc_debug.filtered_adc[0] = 0;
        abc_debug.filtered_adc[1] = 0;
        for (int i = 2; i < length; i++) {
            abc_debug.filtered_adc[i] = (F32)((_iir_numerators[2] * abc_debug.demods_adc[i-2] + 
                _iir_numerators[1] * abc_debug.demods_adc[i-1] + 
                _iir_numerators[0] * abc_debug.demods_adc[i]) -
                ( _iir_denominators[2] * abc_debug.filtered_adc[i-2] + 
                _iir_denominators[1] * abc_debug.filtered_adc[i-1]));
        }

        int start_pos = FREQ_DIVISORS[_freq_idx][2] * 64;
        int block_siz = FREQ_DIVISORS[_freq_idx][2];
        for (int block = 0; block < 32; block++) {
            for (int i = 0; i < block_siz; i++) fbuf[i] = (float)abc_debug.filtered_adc[start_pos + block*block_siz + i];
            arm_mult_f32(fbuf, _demod_sine, results, block_siz);
            for (int i = 0; i < block_siz; i++) sine_component += results[i];
            arm_mult_f32(fbuf, _demod_cosine, results, block_siz);
            for (int i = 0; i < block_siz; i++) cosine_component += results[i];
        }
        real = _sine = sine_component / 32.f;
        img = _cosine = cosine_component / 32.f;
    } else {
        switch (method) {
            case 0:
                length = FREQ_DIVISORS[_freq_idx][3];
                break;
            case 1:
                length = FREQ_DIVISORS[_freq_idx][2];
                break;
            case 2:
                length = FREQ_DIVISORS[_freq_idx][2] * 2;
                break;
        }

        F32 adc_mean, adc_min, adc_max;
        U32 adc_min_idx, adc_max_idx;
        arm_mean_f32(_demods, length, &adc_mean);
        // arm_min_f32(_demods, length, &adc_min, &adc_min_idx);
        // arm_max_f32(_demods, length, &adc_max, &adc_max_idx);
        // debug_printf("demods (min. mean max.) = (%f, %f, %f).\n", adc_min, adc_mean, adc_max);

        // F32 adc_mean;
        // F32 adc_min;
        // U32 adc_min_idx;
        // arm_min_f32(_demods, length, &adc_min, &adc_min_idx);
        // arm_mean_f32(_demods, length, &adc_mean);
        for (int i = 0; i < length; i++) {
            // _demods[i] -= adc_min;
            _demods[i] -= adc_mean;
    //        _demods[i] /= _vgar;
            _demods[i] /= _demod_iter;
        }

        arm_mult_f32(_demods, _demod_sine, results, length);
        for (int i = 0; i < length; i++) {
            sine_component += results[i];
        }
        arm_mult_f32(_demods, _demod_cosine, results, length);
        for (int i = 0; i < length; i++) {
            cosine_component += results[i];
        }
        real = _sine = sine_component;
        img = _cosine = cosine_component;
    }
}

void Servo::demod_now(int method, F32 &i, F32 &q) {
    // debug_printf("demod now.\n");
    switch (method) {
    case 0:
        demod_state(1); break;
    case 1:
        demod_state(3); break;
    case 2:
        demod_state(5); break;
    }
    while (demod_state())
        ;
    change_theta(_theta);
    demod_calc(method, i, q);
    // debug_printf("demod value %f, %f.\n", i, q);
}

float* Servo::demod_table(int method, int &length) {
    // debug_printf("demod table.\n");
    switch (method) {
    case 0:
        demod_state(1); break;
    case 1:
        demod_state(3); break;
    case 2:
        demod_state(5); break;
    }
    while (demod_state())
        ;

    switch (method) {
        case 0:
            length = FREQ_DIVISORS[_freq_idx][3];
            break;
        case 1:
            length = FREQ_DIVISORS[_freq_idx][2];
            break;
        case 2:
            length = FREQ_DIVISORS[_freq_idx][2] * 2;
            break;
    }

    // for (int i = 0; i < length; i++) {
    //     debug_printf("[%03d]: %f.\n", i, *(_demods + i));
    // }
    return _demods;
}
#if ADC_TABLE

uint16_t* Servo::adc_table(int method, int &length) {
    // debug_printf("demod table.\n");
    // switch (method) {
    //     case 0:
    //         demod_state(1); break;
    //     case 1:
    //         demod_state(3); break;
    //     case 2:
    //         demod_state(5); break;
    // }
    // while (demod_state())
    //     ;
    length = _demod_idx;
    if (length > ADC_MAXLENGTH){
        length = ADC_MAXLENGTH;
    }

    // for (int i = 0; i < length; i++) {
    //     debug_printf("[%03d]: %f.\n", i, *(_demods + i));
    // }
    return abc_debug.demods_adc;
}

F32* Servo::adc_iirtable(int method, int &length) {
    // debug_printf("demod table.\n");
    // switch (method) {
    //     case 0:
    //         demod_state(1); break;
    //     case 1:
    //         demod_state(3); break;
    //     case 2:
    //         demod_state(5); break;
    // }
    // while (demod_state())
    //     ;
    length = FREQ_DIVISORS[_freq_idx][2] * 96;
    if (length > ADC_MAXLENGTH){
        length = ADC_MAXLENGTH;
    }

    // for (int i = 0; i < length; i++) {
    //     debug_printf("[%03d]: %f.\n", i, *(_demods + i));
    // }
    return abc_debug.filtered_adc;
}
#endif
F32 MZ_Controller_PID::x(void) {
    int fidx, amp, theta, iter;
    abc_servo.setting(&fidx, &amp, &theta, &iter);
    abc_servo.setting(_freq_idx, amp, _theta, _iter);

    ad5246.dval(_vgar);
    switch (_method) {
        case 0 /* beating */: {
            int d1, d2;
            switch (_ph) {
                case 0:
                    d1 = 1, d2 = 2;
                    break;
                case 1:
                    d1 = 0, d2 = 2;
                    break;
                case 2:
                    d1 = 0, d2 = 1;
                    break;
                case 3:
                    d1 = 4, d2 = 5;
                    break;
                case 4:
                    d1 = 3, d2 = 5;
                    break;
                case 5:
                    d1 = 3, d2 = 4;
                    break;
            }
            abc_servo.dither1(d1, FREQ_DIVISORS[_freq_idx][0], abc_servo.amp[d1]);
            abc_servo.dither2(d2, FREQ_DIVISORS[_freq_idx][1], abc_servo.amp[d2]);
            abc_servo.enable_dither(true);

            utils::rtos::delay(BLACKOUT_TIME_IN_MS);

            abc_servo.demod_state(1);
        #if 0
            while (abc_servo.demod_state())
                ;
        #else
            _bias_update = true;
            uint64_t startTime = sys_hrc.current();    
            while (abc_servo.demod_state()){
                if( sys_hrc.gettime_diff(startTime) > (sys_hrc.SEC_TICKS*2)){
                    _bias_update = false;
                    break;
                }
            }
        #endif

            abc_servo.enable_dither(false);
        } break;

        case 1 /* fundamental 1st */: {
            abc_servo.dither1(_ph, FREQ_DIVISORS[_freq_idx][2], abc_servo.amp[_ph]);
            abc_servo.enable_dither(true);

            utils::rtos::delay(BLACKOUT_TIME_IN_MS);

            abc_servo.demod_state(3);
            while (abc_servo.demod_state())
                ;

            abc_servo.enable_dither(false);
        } break;

        case 2 /* fundamental 2nd */: {
            abc_servo.dither1(_ph, FREQ_DIVISORS[_freq_idx][2] * 2, abc_servo.amp[_ph]);
            abc_servo.enable_dither(true);

            utils::rtos::delay(BLACKOUT_TIME_IN_MS);

            abc_servo.demod_state(5);
            while (abc_servo.demod_state())
                ;

            abc_servo.enable_dither(false);
        } break;
    }

    F32 i, q;
    abc_servo.iir_enable(_iir_enabled);
    abc_servo.change_theta(_theta);
    abc_servo.demod_calc(_method, i, q);
    // auto ret_amp = sqrt(i * i + q * q);
    // if (ret_amp > 2.0f) {
    // _curr_demod = ret_amp * _polarity * (i > 0 ? 1 : -1);
    // } else {
    //     _curr_demod = 0.0f;
    // }
    i = i * _polarity;
    _curr_demod = i/_vgar;
    return _curr_demod;
}

mcu::dac::ID PHASE_P_CH[6] = {//DC BIAS
    mcu::dac::ID::MCU2_TXPH1_DC,  // XPP
    mcu::dac::ID::MCU2_TXIH1_DC,  // XIP
    mcu::dac::ID::MCU2_TXQH1_DC,  // XQP
    mcu::dac::ID::MCU2_TYPH1_DC,  // YPP
    mcu::dac::ID::MCU2_TYIH1_DC,  // YIP
    mcu::dac::ID::MCU2_TYQH1_DC   // YQP
};

void MZ_Controller_PID::y(F32 out) {
    if(_bias_update == false)  {
        return;
    }
    auto pre_out = 219.1f/220.1f * 1.1f * mcu_vdac.aval(int(PHASE_P_CH[_ph]));
    auto vpi = 0.55f;
    if (0 == _ph || 3 == _ph){
        vpi = 0.43f;
        out -= int(out/50)*50;
    } else{
        out -= int(out/100)*100;
    }
    

    // auto pre_power = pre_out*pre_out/ohm;
    // auto cur_power = pre_power + out/100.0f * 0.021;
    // if (cur_power < 0.0f) return;
    // auto cur_out = sqrt(cur_power * ohm);   
    
    constexpr int FINE_COUNT = 3;
    if (fabs(out) < 1.0f) {
        if (++_fine_cnt > FINE_COUNT) {
            _fine = true;
            _fine_cnt = 0;
            if (10 >= _vgar) 
                _vgar *= 2;          
        }
    } else {
        _fine_cnt = 0;
        // _fine = false;
    }
    if(_fine){
        // if (out > 0.5f){ // 0.5% Vpi = 2~3mV = 0.9degree
        //     out = 0.5f;           
        // }
        // else if (out < -0.5f){ // 0.5% Vpi = 2~3mV = 0.9degree
        //     out = -0.5f;           
        // }
    }
    else{
        
    }
    auto cur_out = pre_out + out*vpi/100.0f; 
    if (cur_out > _out_max || cur_out < _out_min) {
        cur_out = (_out_min + _out_max)/2;
    }

    mcu_vdac.aval(int(PHASE_P_CH[_ph]), cur_out / 1.1f * 220.1f / 219.1f);
       
}

F32 MZ_Controller_PID::y(void) { 
    return mcu_vdac.aval(int(PHASE_P_CH[_ph])) * 2.0f; 
}

MZ_Controller_PID::MZ_Controller_PID(int ph) { 
    if (a_cfp2::hitless_flag) return;
    _ph = ph;
    _polarity = 1;
    _out_min = 0.3f;
    _out_max = 2.7f;
    _method = 0;
    _vgar = 10;
    _fine = false;
    _fine_cnt = 0;
    _reset = false;
    _bias_update = true;
    _iir_enabled = false;
}


void MZ_Controller_ButterFly::output(float v) {
    if (v > _out_max) {
        v = _out_min + (v - _out_max);
    } else if (v < _out_min) {
        v = _out_max - (_out_min - v);
    }
    mcu_vdac.aval(int(PHASE_P_CH[_ch]), v / 2.0f);
    utils::debug::printf("PH #%d => demod %f, output %f v., step = %f.\n", _ph,
                         _curr_demod, v, _curr_step);
}

void MZ_Controller_ButterFly::service(void) {
    if (_active) {
        int d1, d2;
        switch (_ph) {
            case 0:
                d1 = 1, d2 = 2;
                break;
            case 1:
                d1 = 0, d2 = 2;
                break;
            case 2:
                d1 = 0, d2 = 1;
                break;
            case 3:
                d1 = 4, d2 = 5;
                break;
            case 4:
                d1 = 3, d2 = 5;
                break;
            case 5:
                d1 = 3, d2 = 4;
                break;
        }

        float amps[3];
        auto pre_out = 2.0f * mcu_vdac.aval(int(PHASE_P_CH[_ch]));

        for (int i = 0; i < 3; i++) {
            if (i == 1)
                output(pre_out + _curr_step);
            else if (i == 2)
                output(pre_out - _curr_step);

            abc_servo.dither1(d1);
            abc_servo.dither2(d2);
            abc_servo.enable_dither(true);

            utils::rtos::delay(BLACKOUT_TIME_IN_MS);

            abc_servo.demod_state(1);
            while (abc_servo.demod_state())
                ;

            abc_servo.enable_dither(false);

            F32 sin, cos;
            abc_servo.demod_calc(0, sin, cos);
            auto amp = sqrt(sin * sin + cos * cos);
            // utils::debug::printf("amp = %f, sin = %f, cos = %f\n", amp, sin,
            //                      cos);
            amps[i] = amp;
        }

        if (amps[1] < amps[0] && amps[1] < amps[2]) {
            output(pre_out + _curr_step);
            _curr_demod = amps[1];
        } else if (amps[2] < amps[0] && amps[2] < amps[1]) {
            output(pre_out - _curr_step);
            _curr_demod = amps[2];
        } else {
            output(pre_out);
            _curr_demod = amps[0];
            _curr_step /= 2.0f;
            if (_curr_step < MINIMUM_STEP) _curr_step = MINIMUM_STEP;
        }
    }
}
#if ABC_DEBUG

// ABC_Debug abc_debug __attribute__((section(".buffer")));

ABC_Debug::ABC_Debug() {}
ABC_Debug::~ABC_Debug() {}
void ABC_Debug::log_clear(void) {
    _log_id = 0;
    memset(_log_buf,0,sizeof(_log_buf));

    _loop_id = 0;
}
void ABC_Debug::logging(uint8_t ph) {
    uint8_t fine = 0;
    
   
    _logging = true; // log starting

    if ( (_log_enabled) && (LOG_MAXLENGTH > _log_id)) {
        log_struct * buf = &_log_buf[_log_id++];

        buf->loop_id = _loop_id;
        buf->time_tick = (float)sys_hrc.current()/sys_hrc.SEC_TICKS;
        buf->phase_id = ph;

        for (uint8_t i = 0; i < 6; i++) {
            buf->phase_bias[i] = mcu_vdac.dval(int(PHASE_P_CH[i]));
            if(abc_mzms[i].fine()) {
                fine |= (1 << i);
            } 
     
        }
        buf->vgar = abc_mzms[ph].vgar();
        buf->converged = fine;
        buf->sine_demod = abc_servo.demod_sine();
        buf->cosine_demod = abc_servo.demod_cosine();
       
    }
    _loop_id++;
    _logging = false; // log ending
}
#endif
ABC_Controller::ABC_Controller()
    : utils::ActiveObject{"ABC_control", osPriorityNormal, ABC_STACKSIZE},
      _algo{ABC_Controller::PID} {
    if (a_cfp2::hitless_flag) return;
    _loop_interval = 15; //60 // 5; // 5ms
    _cip = false;
}
float ctrl_interval[20];
uint8_t ctrl_index = 0;
float ex_interval[20];
void ABC_Controller::spin(void) {
    if (!a_cfp2::hitless_flag) {
        abc_servo.setting(2,500,230,256);
        for (int i = 0; i < 6; i++) {
            abc_servo.amp[i] = 500;
        }

        for (int i = 0; i < 6; i++) {
            abc_mzms[i].freq(2);
            abc_mzms[i].theta(230);
            abc_mzms[i].iter(256);
            abc_mzms[i].iir_enable(false);
            if (0 == i || 3 == i) {
                abc_mzms[i].method(0);
                abc_mzms[i].polarity(1);
                abc_mzms[i].gain(3e-2, 0.0f, 0.0f);
                abc_mzms[i].integral_range(0.0f, 0.0f);
            } else {
                abc_mzms[i].method(0);
                abc_mzms[i].polarity(1);
                abc_mzms[i].gain(2e-2, 0.0f, 0.0f);
                abc_mzms[i].integral_range(0.0f, 0.0f);
            }
        }
    }
    while (true) {
        // bool total_fine = true;
        for (int i = 0; i < 6; i++) {
            static uint64_t lastCtrlTime_;
            // ctrl_interval[ctrl_index%20] = (float)sys_hrc.gettime_diff(lastCtrlTime_)/sys_hrc.MS_TICKS;
            // lastCtrlTime_ = sys_hrc.current(); 

            utils::rtos::delay(_loop_interval);
            

            #if TX_POWER_ADC_FIRFILTER
                mcu_adc.txmpdADCFirFilterCal();
            #endif

            ctrl_interval[ctrl_index%20] = (float)sys_hrc.gettime_diff(lastCtrlTime_)/sys_hrc.MS_TICKS;
            lastCtrlTime_ = sys_hrc.current(); 

//             if(abc_mzms[i].reset()){ // reset ABC               
//                 abc_mzms[i].active(false);
//                 abc_mzms[i].vgar(10);
// //                    mcu_vdac.aval(int(PHASE_P_CH[i]), 1.5f / 1.1f * 220.1f / 219.1f);
//                 abc_mzms[i].fine(0); 
//                 abc_mzms[i].reset(false);                
//             }
            _cip = true;
            if (_algo == PID){
                abc_mzms[i].service();
            #if ABC_DEBUG
                if (abc_mzms[i].active()){ // log
                    abc_debug.logging(i);
                }
            #endif
                
            }
            else if (_algo == BUTTERFLY)
                abc_mzms_bf[i].service();
            
            _cip = false;

            ex_interval[ctrl_index%20] = (float)sys_hrc.gettime_diff(lastCtrlTime_)/sys_hrc.MS_TICKS;
            ctrl_index++;

           
            // if (!abc_mzms[i].fine())
            //     total_fine = false;
        }
        // if (total_fine && 0 == abc_mzms[1].method()) {
        //     abc_mzms[1].freq(1);
        //     abc_mzms[1].theta(270);
        //     abc_mzms[1].method(1);
        //     // abc_mzms[1].gain(abc_mzms[1].gain_P()/40.0f, abc_mzms[1].gain_I()/40.0f, abc_mzms[1].gain_D()/40.0f);
        //     abc_mzms[2].freq(1);
        //     abc_mzms[2].theta(270);
        //     abc_mzms[2].method(1);
        //     // abc_mzms[2].gain(abc_mzms[2].gain_P()/40.0f, abc_mzms[2].gain_I()/40.0f, abc_mzms[2].gain_D()/40.0f);
        //     abc_mzms[4].freq(1);
        //     abc_mzms[4].theta(270);
        //     abc_mzms[4].method(1);
        //     // abc_mzms[4].gain(abc_mzms[4].gain_P()/40.0f, abc_mzms[4].gain_I()/40.0f, abc_mzms[4].gain_D()/40.0f);
        //     abc_mzms[5].freq(1);
        //     abc_mzms[5].theta(270);
        //     abc_mzms[5].method(1);
        //     // abc_mzms[5].gain(abc_mzms[5].gain_P()/40.0f, abc_mzms[5].gain_I()/40.0f, abc_mzms[5].gain_D()/40.0f);
        // }

    }
}

}  // namespace abc
}  // namespace utils

extern "C" {
void GP_Tmr1_Int_Handler(void) { abc_tmr.isr(); }
}
#if ABC_DEBUG
utils::abc::ABC_Debug abc_debug __attribute__((section(".buffer")));
#endif