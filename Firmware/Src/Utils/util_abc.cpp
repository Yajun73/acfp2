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

#include "prj_common.h"
#include <cassert>
#include <cmath>
#include <cstring>
#include <arm_math.h>
#include <debugio.h>
#include "ADuCM410.h"
#include "FreeRTOS.h"
#include "DioLib.h"
#include "FeeLib.h"
#include "IntLib.h"
#include "task.h"
#include "GptLib.h"
#include <DacLib.h>

#include "app_vio.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_flash.h"
#include "mcu_i2c.h"
#include "bd_ad527x.h"
#include "util_crc.h"
#include "util_version.h"
#include "util_clock.h"
#include "util_debug.h"
#include "util_fsm.h"
#include "util_imc.h"
#include "util_rtos.h"

#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
#include "util_abc.h"


namespace utils {
namespace abc {

Timer::Timer() {
    GptLd(pADI_GPT1, 50);//80M/4/200, 100kHZ
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);

    // NVIC_SetPriority(GPT1_IRQn, 2);  //move to main()
    // NVIC_EnableIRQ(GPT1_IRQn);       //move to main()
}

void Timer::isr(void) {
    // // utils::debug::printf("time isr ticking %lld.\n", sys_hrc.current());
    abc_servo.mod();
    if (abc_servo.enable_iir()) {
        abc_servo.demod_iir();
    } else {
        abc_servo.demod();
    }
}

void Timer::setting(int iTLd) {
    GptLd(pADI_GPT1, iTLd);
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);

}

static constexpr float FREQ_IIR_INDEX[2] = {1.0, 40.0};
static constexpr int FREQ_IIR_SAMP_CYCLE[2] = {1, 3};
static constexpr int FREQ_IIR_DIVISORS[4] = {14, 35, 10, 70}; //dither1_freq, dither2_freq, demod_freq, demod_iter, freq actually period

static constexpr int FREQ_DIVISORS[][4] = {{28, 21, 12, 84},
                                           {35, 14, 10, 70},
                                           {40, 24, 15, 120},
                                           {45, 30, 18, 90},
                                           {45, 36, 20, 180},
                                           {56, 42, 24, 168},
                                           {63, 18, 14, 212},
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
static constexpr int FREQ_DIVISORS_LEN = sizeof(FREQ_DIVISORS) / (sizeof(int) * 4);

Servo::Servo() {
    _freq_idx = 0;
    _demod_iter =1;
    _d1_phase = -1;
    _d2_phase = -1;
    _iir_enable = false; 
    IIRLENGTH = IIRMAXLENGTH;
    IIRLENGTH_First = 3 * FREQ_IIR_DIVISORS[3];
    IIRLENGTH_End = FREQ_IIR_DIVISORS[3];
    IIRLENGTH_DELAY = 1;
    iir_coeff_gain_p = 0.009337f;
    iir_coeff_Den0_p = -1.88444f;
    iir_coeff_Den1_p = 0.98133f;
    iir_coeff_gain_c = 0.018503f;
    iir_coeff_Den0_c = -1.76891f;
    iir_coeff_Den1_c = 0.96299f;
    usChildAmp = 250;
    usParentAmp = 400;
}
void Servo::dither1(int i, int freq, int amp) {
    _d1_phase = i, _d1_idx = 0, _d1_freq = freq;
    // if (0 == i || 3 == i) {
    //     amp = amp*380/660;
    // }
    for (int i = 0; i < freq; i++) {
        _dithers[0][i] = DITHER_BASE + arm_sin_f32(2 * PI * i / freq) * amp;
    }
}
void Servo::dither1(int i) {
    if (_iir_enable)
        dither1(i, FREQ_IIR_DIVISORS[0], _amplitude);
    else
        dither1(i, FREQ_DIVISORS[_freq_idx][0], _amplitude);
}
void Servo::dither2(int i, int freq, int amp) {
    _d2_phase = i, _d2_idx = 0, _d2_freq = freq;
    for (int i = 0; i < freq; i++) {
        _dithers[1][i] = DITHER_BASE + arm_sin_f32(2 * PI * i / freq) * amp;
    }
}
void Servo::dither2(int i) {
    if (_iir_enable)
        dither2(i, FREQ_IIR_DIVISORS[1], _amplitude);
    else
        dither2(i, FREQ_DIVISORS[_freq_idx][1], _amplitude);
}

void Servo::setting(int freq_idx, int amplitude, int theta, int iter) {
    assert(freq_idx < FREQ_DIVISORS_LEN);
    assert(amplitude < DITHER_BASE && amplitude >= 0);
    assert(theta >= -360 && theta <= 360);
    _freq_idx = freq_idx;
    _amplitude = amplitude;
    _theta = theta;
    _demod_iter = iter;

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

void Servo::change_theta(int t, int _ph) {
    _theta = t;
    float demod_freq;
    if (_iir_enable) {

        if (_ph == 0 || _ph == 3) {
            demod_freq = FREQ_IIR_DIVISORS[2];
        } else
            demod_freq = FREQ_IIR_DIVISORS[0];
        for (int i = 0; i < FREQ_IIR_DIVISORS[3]; i++) {
            float angel = 2 * PI * i / demod_freq + 1.0f * t / 360 * 2 * PI;
            _demod_sine[i] = arm_sin_f32(angel);
            _demod_cosine[i] = arm_cos_f32(angel);
        }
    } else {
        int demod_freq = FREQ_DIVISORS[_freq_idx][2];
        int demod_iter = FREQ_DIVISORS[_freq_idx][3];
        for (int i = 0; i < demod_iter; i++) {
            float angel = 2 * PI * i / demod_freq + 1.0f * t / 360 * 2 * PI;
            _demod_sine[i] = arm_sin_f32(angel);
            _demod_cosine[i] = arm_cos_f32(angel);
        }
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

void Servo::iir_setting(int len, int first, int end) {
    //assert(len <= IIRMAXLENGTH);
    //assert(len > first + end);
    IIRLENGTH = len;
    IIRLENGTH_First = first;
    IIRLENGTH_End = end;
}

void Servo::enable_iir(bool ena) {
    _iir_enable = ena;
}

void Servo::iir_coeff_setting(int ph, F32 Gain, F32 Den0, F32 Den1, uint16_t usAmp) {
    switch (ph) {
    case 0: {
        iir_coeff_gain_p = Gain;
        iir_coeff_Den0_p = Den0;
        iir_coeff_Den1_p = Den1;
        usParentAmp = usAmp;
    } break;
    case 1: {
        iir_coeff_gain_c = Gain;
        iir_coeff_Den0_c = Den0;
        iir_coeff_Den1_c = Den1;
        usChildAmp = usAmp;
    } break;
    }
}

float Servo::iir_coeff_amp(int ph) {
    switch (ph) {
    case 0: {
        return usParentAmp;
    } break;
    case 1: {
        return usChildAmp;
    } break;
    default:
        return 0;
    }
}

float Servo::iir_coeff_gain_P(int ph) {
    switch (ph) {
    case 0: {
        return iir_coeff_gain_p;
    } break;
    case 1: {
        return iir_coeff_gain_c;
    } break;
    default:
        return 0;
    }
}

float Servo::iir_coeff_den0_P(int ph) {
    switch (ph) {
    case 0: {
        return iir_coeff_Den0_p;
    } break;
    case 1: {
        return iir_coeff_Den0_c;
    } break;
    default:
        return 0;
    }
}

float Servo::iir_coeff_den1_P(int ph) {
    switch (ph) {
    case 0: {
        return iir_coeff_Den1_p;
    } break;
    case 1: {
        return iir_coeff_Den1_c;
    } break;
    default:
        return 0;
    }
}

static ADI_DACx_TypeDef *PHASE_VDACs[6] = { //dither
    pADI_DAC9,  // PH_XP_AC_DAC,   //DAC9/P5.1
    pADI_DAC5,  // PH_XI_AC_DAC,   //DAC5/P4.4
    pADI_DAC6,  // PH_XQ_AC_DAC,   //DAC6/P4.1
    pADI_DAC10, // PH_YP_AC_DAC,   //DAC10/P5.2
    pADI_DAC7,  // PH_YI_AC_DAC,   //DAC7/P4.2
    pADI_DAC8   // PH_YQ_AC_DAC,   //DAC8/P5.0
};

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
        // AdcPin(VREFN_NADC, AIN13);
        // AdcGo(ADCCON_C_TYPE_SINGLE);
    } else {
        if(1 == dither_en_now){
            for (int i = 0; i < 6; i++)
                PHASE_VDACs[i]->DACDAT = DITHER_BASE << 16;
            // static int tmp = 0;
            // if (++tmp % 20 == 0) {
                // AdcGo(ADCCON_C_TYPE_CONT);
                // pADI_ADC->ADCSEQ |= 0xC0000000;

            // enable ADC sequence sample
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
            mcu_adc.ADC_sequence = true; 

            pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));             
            NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
            AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
            dither_en_now = 0;
            // }
        }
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
                (_d2_idx % FREQ_DIVISORS[_freq_idx][3] == 0)) { //2 dither syschronized 
                _demod_state = 2;
                memset(_demods, 0, MAXLENGTH * sizeof(float));
                _demod_idx = 0;
            }
        }
        if (2 == _demod_state) {
            _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][3]] +=
                mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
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
            _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][2]] +=
                mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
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
            _demods[_demod_idx++ % (FREQ_DIVISORS[_freq_idx][2] * 2)] +=
                mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
            if (_demod_idx == FREQ_DIVISORS[_freq_idx][2] * _demod_iter * 2)
                _demod_state = 0;
        }
    } break;
    }
}

void Servo::demod_iir(void) {
    switch (_demod_state) {
    case 1 /* beating synchronization */:
    case 2 /* beating demodulation */: {
        if (1 == _demod_state) {
            if ((_d1_idx % FREQ_IIR_DIVISORS[3] * IIRLENGTH_DELAY == 0) &&
                (_d2_idx % FREQ_IIR_DIVISORS[3] * IIRLENGTH_DELAY == 0)) {
                _demod_state = 2;
                memset(_iir_raw, 0, IIRMAXLENGTH * sizeof(float));
                _demod_idx = 0;
                iir_num = 0;
            }
        }
        if (2 == _demod_state) {
            _iir_raw[iir_num++ % IIRLENGTH] += mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
            if (iir_num == IIRLENGTH * FREQ_IIR_SAMP_CYCLE[1]) {
                _demod_state = 0;
            }
        }
    } break;

    case 3 /* fundamental 1st order synchronization */:
    case 4 /* fundamental 1st order demodulation */: {
        if (3 == _demod_state) {
            if (_d1_idx % FREQ_IIR_DIVISORS[3] * IIRLENGTH_DELAY == 0) {
                _demod_state = 4;
                memset(_iir_raw, 0, IIRLENGTH * sizeof(float));
                _demod_idx = 0;
                iir_num = 0;
            }
        }
        if (4 == _demod_state) {
            _iir_raw[iir_num++ % IIRLENGTH] += mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
            if (iir_num == IIRLENGTH * FREQ_IIR_SAMP_CYCLE[0]) {
                _demod_state = 0;
            }
        }
    } break;

    case 5 /* fundamental 2nd order synchronization */:
    case 6 /* fundamental 2nd order demodulation */: {
        if (5 == _demod_state) {
            if (_d1_idx % (FREQ_IIR_DIVISORS[3] * 2) == 0) {
                _demod_state = 6;
                memset(_iir_raw, 0, IIRLENGTH * sizeof(float));
                _demod_idx = 0;
                iir_num = 0;
            }
        }
        if (6 == _demod_state) {
            if (iir_num < IIRLENGTH)
                _iir_raw[iir_num++] = mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC);
            else
                _demod_state = 0;
        }
    } break;
    }
}

void Servo::demod_calc(int method, F32 &i, F32 &q) {
    static F32 results[MAXLENGTH];
    F32 sine_component = 0.0f, cosine_component = 0.0f;
    int length;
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

    // F32 adc_mean, adc_min, adc_max;
    // U32 adc_min_idx, adc_max_idx;
    // arm_mean_f32(_demods, length, &adc_mean);
    // arm_min_f32(_demods, length, &adc_min, &adc_min_idx);
    // arm_max_f32(_demods, length, &adc_max, &adc_max_idx);
    // debug_printf("demods (min. mean max.) = (%f, %f, %f).\n", adc_min, adc_mean, adc_max);

    F32 adc_mean;
    // F32 adc_min;
    // U32 adc_min_idx;
    // arm_min_f32(_demods, length, &adc_min, &adc_min_idx);
    arm_mean_f32(_demods, length, &adc_mean);
    for (int i = 0; i < length; i++) {
        // _demods[i] -= adc_min;
        _demods[i] -= adc_mean;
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
    i = sine_component;
    q = cosine_component;
}

void Servo::demod_calc_iir(int _ph, F32 &_i, F32 &_q) {
    F32 sine_component_iir = 0.0f, cosine_component_iir = 0.0f;
    float fIndex = 1.0f;
    Output_iir[0] = 0;
    Output_iir[1] = 0;

    if ((_ph == 0) || (_ph == 3)) {
        fIndex = FREQ_IIR_INDEX[1] / FREQ_IIR_SAMP_CYCLE[1];
        for (int i = 0; i < IIRLENGTH - 2; i++) {
            Output_iir[i + 2] = iir_coeff_gain_p * (_iir_raw[i + 2] * 1.0f + _iir_raw[i + 1] * 0.0f + _iir_raw[i] * (-1.0f)) - (Output_iir[i + 1] * (iir_coeff_Den0_p) + Output_iir[i] * iir_coeff_Den1_p);
        }
    } else {
        fIndex = FREQ_IIR_INDEX[0] / FREQ_IIR_SAMP_CYCLE[0];
        for (int i = 0; i < IIRLENGTH - 2; i++) {
            Output_iir[i + 2] = iir_coeff_gain_c * (_iir_raw[i + 2] * 1.0f + _iir_raw[i + 1] * 0.0f + _iir_raw[i] * (-1.0f)) - (Output_iir[i + 1] * (iir_coeff_Den0_c) + Output_iir[i] * iir_coeff_Den1_c);
        }
    }
    for (int i = IIRLENGTH_First; i < IIRLENGTH - IIRLENGTH_End; i++) {
        Output_iir[i - IIRLENGTH_First] = Output_iir[i];
    }

    for (int i = 0; i < (IIRLENGTH - IIRLENGTH_First - IIRLENGTH_End); i++) {
        sine_component_iir += Output_iir[i] * _demod_sine[i % FREQ_IIR_DIVISORS[3]];
        cosine_component_iir += Output_iir[i] * _demod_cosine[i % FREQ_IIR_DIVISORS[3]];
    }

    _i = sine_component_iir * fIndex / (IIRLENGTH - IIRLENGTH_End - IIRLENGTH_First);
    _q = cosine_component_iir * fIndex / (IIRLENGTH - IIRLENGTH_End - IIRLENGTH_First);
}

void Servo::demod_now(int method, F32 &i, F32 &q) {
    // debug_printf("demod now.\n");
    switch (method) {
    case 0:
        demod_state(1);
        break;
    case 1:
        demod_state(3);
        break;
    case 2:
        demod_state(5);
        break;
    }
    while (demod_state())
        ;

    if (_iir_enable) {
        //change_theta(_theta,_ph);   //?
        demod_calc_iir(method, i, q);
    } else {
        change_theta(_theta);
        demod_calc(method, i, q);
    }
    // debug_printf("demod value %f, %f.\n", i, q);
}

float *Servo::demod_table(int method, int &length) {
    // debug_printf("demod table.\n");
    switch (method) {
    case 0:
        demod_state(1);
        break;
    case 1:
        demod_state(3);
        break;
    case 2:
        demod_state(5);
        break;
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
    if (_iir_enable) {
        return _iir_raw;
    } else {
        return _demods;
    }
}

void MZ_Controller_PID::active(bool state) {
    _stage = COARSE_STAGE;
    // utils::debug::printf("MZ_Controller_PID COARSE_STAGE\n");
    utils::PID::active(state);
}

F32 MZ_Controller_PID::x(void) {
    int fidx, amp, theta, iter;
    abc_servo.setting(&fidx, &amp, &theta, &iter);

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
        if (abc_servo.enable_iir()) {
            abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], amp);
            abc_servo.dither2(d2, FREQ_IIR_DIVISORS[1], amp);
        } else {
            abc_servo.dither1(d1, FREQ_DIVISORS[fidx][0], amp);
            abc_servo.dither2(d2, FREQ_DIVISORS[fidx][1], amp);
        }
        abc_servo.enable_dither(true); //start mod() in timer.isr()

        utils::rtos::delay(BLACKOUT_TIME_IN_MS);

        abc_servo.demod_state(1);   //start demod() in timer.isr()
        while (abc_servo.demod_state())
            ;                            //wait for demod[] ready

        abc_servo.enable_dither(false); //close mode()
    } break;

    case 1 /* fundamental 1st */: {
        int d1, d2;
        if (abc_servo.enable_iir()) {
            switch (_ph) {
            case 0:
                d1 = 1, d2 = 2;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(0));
                abc_servo.dither2(d2, FREQ_IIR_DIVISORS[1], abc_servo.iir_coeff_amp(0));
                break;
            case 1:
                d1 = 1;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(1));
                break;
            case 2:
                d1 = 2;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(1));
                break;
            case 3:
                d1 = 4, d2 = 5;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(0));
                abc_servo.dither2(d2, FREQ_IIR_DIVISORS[1], abc_servo.iir_coeff_amp(0));
                break;
            case 4:
                d1 = 4;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(1));
                break;
            case 5:
                d1 = 5;
                abc_servo.dither1(d1, FREQ_IIR_DIVISORS[0], abc_servo.iir_coeff_amp(1));
                break;
            }
        } else
            abc_servo.dither1(_ph, FREQ_DIVISORS[fidx][2], amp);
        abc_servo.enable_dither(true);

        utils::rtos::delay(BLACKOUT_TIME_IN_MS);
        if (abc_servo.enable_iir()) {
            if (0 == _ph || 3 == _ph)
                abc_servo.demod_state(1);
            else
                abc_servo.demod_state(3);
        } else {
            abc_servo.demod_state(3);
        }

        while (abc_servo.demod_state())
            ;

        abc_servo.enable_dither(false);
    } break;

    case 2 /* fundamental 2nd */: {
        if (abc_servo.enable_iir())
            abc_servo.dither1(_ph, FREQ_IIR_DIVISORS[3] * 2, amp);
        else
            abc_servo.dither1(_ph, FREQ_DIVISORS[fidx][2] * 2, amp);
        abc_servo.enable_dither(true);

        utils::rtos::delay(BLACKOUT_TIME_IN_MS);

        abc_servo.demod_state(5);
        while (abc_servo.demod_state())
            ;
        abc_servo.enable_dither(false);
    } break;
    }

    float i, q;
    if (abc_servo.enable_iir()) {
        abc_servo.change_theta(_theta, _ph);
        abc_servo.demod_calc_iir(_ph, i, q);
    } else {
        abc_servo.change_theta(_theta);
        abc_servo.demod_calc(_method, i, q);
    }
    auto ret_amp = sqrt(i * i + q * q);
    // if (ret_amp > 2.0f) {
    _curr_demod = ret_amp * _polarity * (i > 0 ? 1 : -1);
    // } else {
    //     _curr_demod = 0.0f;
    // }
    return _curr_demod;
}

void MZ_Controller_PID::y(F32 out) {
    float fFineStepThreshold = 0.0f;
    if (abc_servo.enable_iir()) {
        if (FINE_STAGE == _stage) {
            if (0 == _ph || 3 == _ph) {
                if (fabs(_curr_demod) > 20) {
                    fFineStepThreshold = 0.001f; //0.002f;
                } else if (fabs(_curr_demod) < 7) {
                    fFineStepThreshold = 0.0004f; //0.0008f;
                } else {
                    fFineStepThreshold = 0.0006f; //0.0012f;
                }
            } else {
                if (fabs(_curr_demod) > 15) {
                    fFineStepThreshold = 0.001f; //0.002f;
                } else {
                    fFineStepThreshold = 0.0005f; //0.001f;
                }
            }
            auto fine_step = fabs(out) > fFineStepThreshold ? fFineStepThreshold : fabs(out);
            out = (_target - _curr_demod) > 0 ? fine_step : -fine_step;
        } else {
            if (0 == _ph || 3 == _ph) {
                if (fabs(_curr_demod) < 7) {
                    _stage_cnt++;
                    if (_stage_cnt >= 6) {
                        _stage = FINE_STAGE;
                        _stage_cnt = 0;
                    }
                } else {
                    _stage_cnt = 0;
                }
            } else {
                if (fabs(_curr_demod) < 15) {
                    _stage_cnt++;
                    if (_stage_cnt >= 6) {
                        _stage = FINE_STAGE;
                        _stage_cnt = 0;
                    }
                } else {
                    _stage_cnt = 0;
                }
            }
        }
    } else {
        if (FINE_STAGE == _stage) {
            if (0 == _ph || 3 == _ph) {
                if (fabs(out) > 0.008) {
                    _stage_cnt++;
                    if (_stage_cnt >= 4) { // 8 -> 4
                        _stage = COARSE_STAGE;
                        _stage_cnt = 0;
#ifdef DEBUG
                        if (_stage = COARSE_STAGE) {
                            utils::debug::printf("ABC COARSE_STAGE, ph=%d, s=%10.5f \n", _ph, (sys_hrc.current() - abc_control._start_ticks) / (float)utils::clock::hrc::TICKS_PER_S);
                        }
#endif
                    }
                } else {
                    _stage_cnt = 0;
                }
            } else {
                if (fabs(out) > 0.014) {
                    _stage_cnt++;
                    if (_stage_cnt >= 4) {
                        _stage = COARSE_STAGE;
                        _stage_cnt = 0;
#ifdef DEBUG
                        if (_stage = COARSE_STAGE) {
                            utils::debug::printf("ABC COARSE_STAGE, ph=%d, s=%10.5f \n", _ph, (sys_hrc.current() - abc_control._start_ticks) / (float)utils::clock::hrc::TICKS_PER_S);
                        }
#endif
                    }
                } else {
                    _stage_cnt = 0;
                }
            }
            auto fine_step = fabs(out) > 0.001 ? 0.001f : fabs(out);
            out = out > 0 ? fine_step : -fine_step;
        } else {
            if (0 == _ph || 3 == _ph) {
                if (fabs(out) < 0.008) {
                    _stage_cnt++;
                    if (_stage_cnt >= 4) {
                        _stage = FINE_STAGE;
                        _stage_cnt = 0;
#ifdef DEBUG
                        if (_stage = FINE_STAGE) {
                            utils::debug::printf("ABC FINE_STAGE, ph=%d, s=%10.5f \n", _ph, (sys_hrc.current() - abc_control._start_ticks) / (float)utils::clock::hrc::TICKS_PER_S);
                        }
#endif
                    }
                } else {
                    _stage_cnt = 0;
                }
            } else {
                if (fabs(out) < 0.014) {
                    _stage_cnt++;
                    if (_stage_cnt >= 4) {
                        _stage = FINE_STAGE;
                        _stage_cnt = 0;
#ifdef DEBUG
                        if (_stage = FINE_STAGE) {
                            utils::debug::printf("ABC FINE_STAGE, ph=%d, s=%10.5f \n", _ph, (sys_hrc.current() - abc_control._start_ticks) / (float)utils::clock::hrc::TICKS_PER_S);
                        }
#endif
                    }
                } else {
                    _stage_cnt = 0;
                }
            }
        }
    }
    auto pre_out = 2.0f * ad5668.aval(_ch);
    auto cur_out = pre_out + out;
    if (cur_out > _out_max)
        cur_out = _out_min + cur_out - _out_max;
    else if (cur_out < _out_min)
        cur_out = _out_max + cur_out - _out_min;
    assert(cur_out >= _out_min && cur_out <= _out_max);
    ad5668.aval(_ch, cur_out / 2.0f);
    //if(_ph == 1)
    //    debug_printf("%4.5f \t%1.5f\t %d\n",_curr_demod,cur_out,_stage);
}

F32 MZ_Controller_PID::y(void) { return ad5668.aval(_ch) * 2.0f; }

void MZ_Controller_ButterFly::output(float v) {
    if (v > _out_max) {
        v = _out_min + (v - _out_max);
    } else if (v < _out_min) {
        v = _out_max - (_out_min - v);
    }
    ad5668.aval(_ch, v / 2.0f);
    // debug_printf("PH #%d => demod %f, output %f v., step = %f.\n", _ph, _curr_demod, v, _curr_step);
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
        auto pre_out = 2.0f * ad5668.aval(_ch);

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
            if (abc_servo.enable_iir())
                abc_servo.demod_calc_iir(0, sin, cos);
            else
                abc_servo.demod_calc(0, sin, cos);
            auto amp = sqrt(sin * sin + cos * cos);
            // // utils::debug::printf("amp = %f, sin = %f, cos = %f\n", amp, sin,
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
            if (_curr_step < MINIMUM_STEP)
                _curr_step = MINIMUM_STEP;
        }
    }
}

ABC_Controller::ABC_Controller()
    : utils::ActiveObject{"ABC_control", osPriorityNormal, ABC_CTRL_STACKSIZE},
      _algo{ABC_Controller::PID} {}

void ABC_Controller::spin(void) {
#ifdef DEBUG
    utils::debug::printf("ABC_Controller\n");
#endif // DEBUG
    while (true) {
        for (int i = 0; i < 6; i++) {
            utils::rtos::delay(5);
            if (_algo == PID)
                abc_mzms[i].service();
            else if (_algo == BUTTERFLY)
                abc_mzms_bf[i].service();
        }
    }
}


ABC_polling::ABC_polling()
    : utils::ActiveObject{"ABC_polling", osPriorityLow, ABC_POLL_STACKSIZE} {}

void ABC_polling::spin(void) {
#ifdef DEBUG
    utils::debug::printf("ABC_polling\n");
#endif // DEBUG
    
    while (true) {
        abc_collect_modulator_bias();
        utils::rtos::delay(100);
        abc_collect_cdm_gain_peak();
        utils::rtos::delay(100);
        write_msa(0x92D4, abc_stage_get_all());
        utils::rtos::delay(200);
        abc_demod_get_all();
        utils::rtos::delay(200);
    }
}
void ABC_polling::abc_demod_get_all() {
    for(int i =0;i<6;i++){
        write_msa_float(0x9310 + 2*i, abc_mzms[i].curr_demod(), LITTLE_ENDIAN);
    }
}
uint16_t ABC_polling::abc_stage_get_all() {
    uint16_t sta = 0x0;
    for (int i = 0; i < 6; i++) {
        if (utils::abc::ABC_Controller::PID == abc_control.algo()) {
            if (abc_mzms[i].stage()) {
                sta |= 1 << i;
            }
        } else {
            sta |= 1 << i; // abc_mzms_bf[i].stage();
        }
    }
    return sta;
}

void ABC_polling::abc_collect_modulator_bias() {
    app::vio::AOUT ph_xi_dac(app::vio::AOUT::ID::PH_XI_DAC);
    app::vio::AOUT ph_xq_dac(app::vio::AOUT::ID::PH_XQ_DAC);
    app::vio::AOUT ph_xp_dac(app::vio::AOUT::ID::PH_XP_DAC);
    app::vio::AOUT ph_yi_dac(app::vio::AOUT::ID::PH_YI_DAC);
    app::vio::AOUT ph_yq_dac(app::vio::AOUT::ID::PH_YQ_DAC);
    app::vio::AOUT ph_yp_dac(app::vio::AOUT::ID::PH_YP_DAC);

    write_msa(0xB3A0, (uint16_t)(ph_xi_dac.aval() * 1000 / 2.0f));
    write_msa(0xB3B0, (uint16_t)(ph_xq_dac.aval() * 1000 / 2.0f));
    write_msa(0xB3C0, (uint16_t)(ph_xp_dac.aval() * 1000 / 2.0f));
    write_msa(0xB3D0, (uint16_t)(ph_yi_dac.aval() * 1000 / 2.0f));
    write_msa(0xB3E0, (uint16_t)(ph_yq_dac.aval() * 1000 / 2.0f));
    write_msa(0xB3F0, (uint16_t)(ph_yp_dac.aval() * 1000 / 2.0f));
}

void ABC_polling::abc_collect_cdm_gain_peak() {
    uint16_t ch;
    for (uint8_t ch = 0; ch < 4; ch++) {
        write_msa(0x92CC + ch, cdm_driver.gain(ch)); // 0x92CC: XI gain, 0x92CD: XQ, 0x92CE:YI, 0x92CF:YQ
    }
    for (uint8_t ch = 0; ch < 4; ch++) {
        write_msa(0x92D0 + ch, cdm_driver.peak_detector(ch)); // 0x92D0: XI, 0x92D1: XQ, 0x92D2:YI, 0x92D3:YQ
    }
}

app::msa::MSA::REG_TYPE ABC_polling::abc_within(uint16_t addr) {
    if ((addr >= app::msa::MSA::MODULE_VR1_BASEADDR) &&
        (addr < app::msa::MSA::MODULE_VR1_BASEADDR + app::msa::MSA::MODULE_VR1_SIZE)) {
        return app::msa::MSA::REG_TYPE::MODULE_VR1;
    } else if ((addr >= app::msa::MSA::NETWORK_VR1_BASEADDR) &&
               (addr < app::msa::MSA::NETWORK_VR1_BASEADDR + app::msa::MSA::NETWORK_VR1_SIZE)) {
        return app::msa::MSA::REG_TYPE::NETWORK_VR1;
    } else if ((addr >= app::msa::MSA::NETWORK_VR2_BASEADDR) &&
               (addr < app::msa::MSA::NETWORK_VR2_BASEADDR + app::msa::MSA::NETWORK_VR2_SIZE)) {
        return app::msa::MSA::REG_TYPE::NETWORK_VR2;
    // } else if ((addr >= app::msa::MSA::HOST_VR1_BASEADDR) &&
    //            (addr < app::msa::MSA::HOST_VR1_BASEADDR + app::msa::MSA::HOST_VR1_SIZE)) {
    //     return app::msa::MSA::REG_TYPE::HOST_VR1;
    // } else if ((addr >= app::msa::MSA::NETWORK_PM_VR2_BASEADDR) &&
    //            (addr < app::msa::MSA::NETWORK_PM_VR2_BASEADDR + app::msa::MSA::NETWORK_PM_VR2_SIZE)) {
    //     return app::msa::MSA::REG_TYPE::NETWORK_PM_VR2;
    } else if ((addr >= app::msa::MSA::VENDOR_PRIVATE_BASEADDR) &&
               (addr < app::msa::MSA::VENDOR_PRIVATE_BASEADDR + app::msa::MSA::VENDOR_PRIVATE_SIZE)) {
        return app::msa::MSA::REG_TYPE::VENDOR_PRIVATE;
    } else if ((addr >= app::msa::MSA::EXT_VENDOR_PRIVATE_BASEADDR && addr < app::msa::MSA::EXT_VENDOR_PRIVATE_BASEADDR + app::msa::MSA::EXT_VENDOR_PRIVATE_SIZE)) {
        return app::msa::MSA::REG_TYPE::EXT_VENDOR_PRIVATE;
    } else {
        return app::msa::MSA::REG_TYPE::INVALID_REG;
    }
}

uint16_t ABC_polling::read_msa(uint16_t addr) { // internal read, no cor
    app::msa::MSA::REG_TYPE regType = abc_within(addr);
    if (app::msa::MSA::REG_TYPE::INVALID_REG == regType) {
        return 0xffff;
    }
    uint16_t ret = 0xffff;
    switch (regType) {
    case app::msa::MSA::REG_TYPE::MODULE_VR1:
        ret = _module_vr1[addr - app::msa::MSA::MODULE_VR1_BASEADDR]; // if (addr >= 0xB000 && addr <= 0xB003)
        break;
    case app::msa::MSA::REG_TYPE::NETWORK_VR1:
        ret = _network_vr1[addr - app::msa::MSA::NETWORK_VR1_BASEADDR];
        break;
    case app::msa::MSA::REG_TYPE::NETWORK_VR2:
        ret = _network_vr2[addr - app::msa::MSA::NETWORK_VR2_BASEADDR];
        break;
    // case app::msa::MSA::REG_TYPE::HOST_VR1:
    //     ret = _host_vr1[addr - app::msa::MSA::HOST_VR1_BASEADDR];
    //     break;
    // case app::msa::MSA::REG_TYPE::NETWORK_PM_VR2:
    //     ret = _network_pm_vr2[addr - app::msa::MSA::NETWORK_PM_VR2_BASEADDR];
    //     break;
    case app::msa::MSA::REG_TYPE::VENDOR_PRIVATE:
        ret = _vendor_private[addr - app::msa::MSA::VENDOR_PRIVATE_BASEADDR];
        break;
    case app::msa::MSA::REG_TYPE::EXT_VENDOR_PRIVATE:
        ret = _ext_vendor_private[addr - app::msa::MSA::EXT_VENDOR_PRIVATE_BASEADDR];
        break;
    }
    return ret;
}

void ABC_polling::write_msa(uint16_t addr, uint16_t val) {
    uint16_t oldVal;
    app::msa::MSA::REG_TYPE regType = abc_within(addr);
    if (app::msa::MSA::REG_TYPE::INVALID_REG == regType) {
        return;
    }

    oldVal = read_msa(addr);
    switch (regType) {
    case app::msa::MSA::REG_TYPE::MODULE_VR1:
        _module_vr1[addr - app::msa::MSA::MODULE_VR1_BASEADDR] = val;
        break;
    case app::msa::MSA::REG_TYPE::NETWORK_VR1:
        _network_vr1[addr - app::msa::MSA::NETWORK_VR1_BASEADDR] = val;
        break;
    case app::msa::MSA::REG_TYPE::NETWORK_VR2:
        _network_vr2[addr - app::msa::MSA::NETWORK_VR2_BASEADDR] = val;
        break;
    // case app::msa::MSA::REG_TYPE::HOST_VR1:
    //     _host_vr1[addr - app::msa::MSA::HOST_VR1_BASEADDR] = val;
    //     break;
    // case app::msa::MSA::REG_TYPE::NETWORK_PM_VR2 /* All RO */: //
    //     _network_pm_vr2[addr - app::msa::MSA::NETWORK_PM_VR2_BASEADDR] = val;
    //     break;
    case app::msa::MSA::REG_TYPE::VENDOR_PRIVATE:
        _vendor_private[addr - app::msa::MSA::VENDOR_PRIVATE_BASEADDR] = val;
        break;
    case app::msa::MSA::REG_TYPE::EXT_VENDOR_PRIVATE:
        _ext_vendor_private[addr - app::msa::MSA::EXT_VENDOR_PRIVATE_BASEADDR] = val;
        break;
    default:
        break;
    }
}
void ABC_polling::write_msa_float(uint16_t start_addr, float data, uint8_t endian) {
    uint16_t data_buf[2];
    memcpy(data_buf, &data, 4);  
    if (endian == BIG_ENDIAN)  //big_endian
    {  
        write_msa(start_addr, data_buf[1]);
        write_msa(start_addr+1, data_buf[0]);
    } else {        //little_endian
        write_msa(start_addr, data_buf[0]);
        write_msa(start_addr+1, data_buf[1]);
    }
}

} // namespace abc
} // namespace utils

extern "C" {
void GP_Tmr1_Int_Handler(void) { abc_tmr.isr(); }
}
