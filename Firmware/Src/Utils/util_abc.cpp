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

    #if ABC_GPT
    // GptLd(pADI_GPT1, 50);//PCLK0  80MHz, 80M/16/50, 100kHZ
    GptLd(pADI_GPT1, 224);//PCLK0  80MHz, 80M/16/224, 22.32kHZ
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);
    NVIC_SetPriority(GPT1_IRQn, 2);
    NVIC_EnableIRQ(GPT1_IRQn);
    
    #else
    #if FS_100K_P10K_C7K
    //Gpt0 for DMA_PLA CLOCK Source
    GptLd(pADI_GPT0, 200);//160M/4/200 = 200k, DMA PLA CLK= 200k/2 = 100k
    GptCfg(pADI_GPT0,ENUM_TMR_CON_CLK_HCLK, ENUM_TMR_CON_PRE_DIV1OR4,BITM_TMR_CON_MOD); //default stop GPT
    // GptGo(pADI_GPT0);    //GPT
    NVIC_EnableIRQ(GPT0_IRQn);

    //Gpt1 for mod&demod
    GptLd(pADI_GPT1, 125);//160M/256/125 = 5K
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_HCLK, ENUM_TMR_CON_PRE_DIV256,BITM_TMR_CON_MOD); //default stop GPT
    GptGo(pADI_GPT1);
    NVIC_EnableIRQ(GPT1_IRQn);
    #elif FS_22K_P1p8K_C1p1K
        //Gpt0 for DMA_PLA CLOCK Source
    GptLd(pADI_GPT0, 112);//PCLK0  80MHz, 80M/16/112/2, 22.32kHZ
    GptCfg(pADI_GPT0,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV1OR4,BITM_TMR_CON_MOD); //default stop GPT
    // GptGo(pADI_GPT0);    //GPT
    NVIC_EnableIRQ(GPT0_IRQn);

    //Gpt1 for mod&demod
    GptLd(pADI_GPT1, 125);//160M/256/125 = 5K
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_HCLK, ENUM_TMR_CON_PRE_DIV256,BITM_TMR_CON_MOD); //default stop GPT
    GptGo(pADI_GPT1);
    NVIC_EnableIRQ(GPT1_IRQn);
    #else
    //Gpt0 for DMA_PLA CLOCK Source
    GptLd(pADI_GPT0, 283);//160M/4/283 = 141.3k, DMA PLA CLK= 141k/2 = 70.7k
    GptCfg(pADI_GPT0,ENUM_TMR_CON_CLK_HCLK, ENUM_TMR_CON_PRE_DIV1OR4,BITM_TMR_CON_MOD); //default stop GPT
    // GptGo(pADI_GPT0);    //GPT
    NVIC_EnableIRQ(GPT0_IRQn);

    //Gpt1 for mod&demod
    // if(Servo::METHOD_DMA == abc_servo.ServoMethod()) { /*Method_DMA*/
    GptLd(pADI_GPT1, 125);//160M/256/125 = 5K
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_HCLK, ENUM_TMR_CON_PRE_DIV256,BITM_TMR_CON_MOD); //default stop GPT
    GptGo(pADI_GPT1);
    NVIC_EnableIRQ(GPT1_IRQn);
    #endif
    #endif
}

#if ABC_GPT

void Timer::isr(void) {
    abc_servo.mod();
    abc_servo.demod();

}

void Timer::setting(int iTLd) {
    GptLd(pADI_GPT1, iTLd);//PCLK0  80MHz, 80M/16/224, 22.32kHZ
    GptCfg(pADI_GPT1,ENUM_TMR_CON_CLK_PCLK0, ENUM_TMR_CON_PRE_DIV16,BITM_TMR_CON_MOD|BITM_TMR_CON_ENABLE);
    NVIC_SetPriority(GPT1_IRQn, 2);
    NVIC_EnableIRQ(GPT1_IRQn);
}

#else

void Timer::isr0(void) //Gpt0 for DMA_PLA CLOCK Source
{
}

void Timer::isr1(void) //GPT1 for DMA Dither trigger(dither mod/demod)
{
    #if IRQ_TIME_MEASURE
    uint64_t ticks_start = sys_hrc.current();
    #endif
    abc_servo.DmaStart();
    #if IRQ_TIME_MEASURE
    uint64_t ticks_used = sys_hrc.current() - ticks_start;
    ticks_used_GP_Tmr1_Int_Handler += ticks_used; //parent_period = 3.3ms, child_period = 1.7ms
    time_ticks_in_isr += ticks_used;
    #endif
}
#endif

#if ABC_GPT

static constexpr float FREQ_IIR_INDEX[2] = {1.0, 40.0};
static constexpr int FREQ_IIR_SAMP_CYCLE[2] = {1, 3};
static constexpr int FREQ_IIR_DIVISORS[4] = {20, 30, 12, 60};  //iir, Dither0: 22.32k/20=1.116k, Dither1: 22.32k/30=0.744k, sum_freq= 22.32k/12= 1.86k

static constexpr int FREQ_DIVISORS[][4] = {{20, 30, 12, 60},        //iir, Dither0: 22.32k/20=1.116k, Dither1: 22.32k/30=0.744k, sum_freq= 22.32k/12= 1.86k
                                           {28, 21, 12, 84},
                                           {35, 14, 10, 70},
                                           {40, 24, 15, 120},       //selected, 100k/40=2.5k, 100k/24=4.167k, 100k/15=6.667k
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
static constexpr int FREQ_DIVISORS_LEN = sizeof(FREQ_DIVISORS) /(4*sizeof(int));
#endif

Servo::Servo() {


    #if ABC_GPT

    #if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
    _dither_enable = false;
    #endif
    _freq_idx = 0;
    IIRLENGTH = IIRMAXLENGTH;
    IIRLENGTH_First = 3 * FREQ_DIVISORS[_freq_idx][3];
    IIRLENGTH_End = FREQ_DIVISORS[_freq_idx][3];
    _demod_iter = 1;
    _d1_phase = -1;
    _d2_phase = -1;
    _iir_enabled = true;

    memset(tick_step, 0, sizeof(uint64_t)*10);
    _en_dac_set = true;
    #else
    #if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) return;
    #endif
    _servo_method = METHOD_DMA;
    _en_dac_set = true;
    #endif
}
#if ABC_GPT

void Servo::iir_enable(bool sta) { 
    _iir_enabled = sta; 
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
    
    for (int i = 0; i < freq; i++) {
        _dithers[0][i] = DITHER_BASE + arm_sin_f32(2 * PI * i / freq) * amp;
    }
}

void Servo::dither2(int ph, int freq, int amp) {
    _d2_phase = ph, _d2_idx = 0, _d2_freq = freq;
    for (int i = 0; i < freq; i++) {
        _dithers[1][i] = DITHER_BASE + arm_sin_f32(2 * PI * i / freq) * amp;
    }
}

void Servo::setting(int freq_idx, int amplitude, int theta, int iter) {
    assert(freq_idx < FREQ_DIVISORS_LEN);
    assert(amplitude <= AMP_MAX && amplitude >= 0);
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

void Servo::change_theta(int t, int ph, bool iir_en) {
    _theta = t;
    int demod_freq;
    int demod_len;
    if (iir_en) {
        if (ph == 0 || ph == 3) {
            demod_freq = FREQ_DIVISORS[_freq_idx][2];

        } else {
            demod_freq = FREQ_DIVISORS[_freq_idx][0];
        }
        demod_len = FREQ_DIVISORS[_freq_idx][3];
    } else {
        demod_freq = FREQ_DIVISORS[_freq_idx][2];
        demod_len = FREQ_DIVISORS[_freq_idx][3];
    }
    for (int i = 0; i < demod_len; i++) {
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
ADI_DACx_TypeDef *PHASE_VDACs[6] = {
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
            // // disable ADC sequence sample
            // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
            // NVIC_DisableIRQ(SEQ_IRQn);//disable sequence interrupt
            // pADI_ADC->ADCSEQ &= ~(((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN))); 

            // // enable signal channel sample
            // AdcPinSingleExt(SING_END_CHAN_REFN_AIN2);
            // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion

            mcu_adc.adc_mode_switch(ADC_SINGLE_MODE);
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

            // // enable ADC sequence sample
            // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
            // mcu_adc.ADC_sequence = true; 

            // pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));             
            // NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
            // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion

            mcu_adc.adc_mode_switch(ADC_SEQUENCE_MODE);

            dither_en_now = 0;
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
                    (_d2_idx % FREQ_DIVISORS[_freq_idx][3] == 0)) {
                    _demod_state = 2;
                    if(_iir_enabled) {
                        memset(iir_demods_adc, 0, sizeof(iir_demods_adc));
                    } else {
                        memset(_demods, 0, sizeof(_demods));
                    }    
                    _demod_idx = 0;
                }
            }
            if (2 == _demod_state) {
                mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC, true);
                if(_iir_enabled) {
                    iir_demods_adc[_demod_idx++ % IIRLENGTH] += mpd_ac_cur;
                    if (_demod_idx == IIRLENGTH * _demod_iter) {
                        _demod_state = 0;
                    }
                } else {
                    _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][3]] += mpd_ac_cur;
                    if (_demod_idx == FREQ_DIVISORS[_freq_idx][3] * _demod_iter) {
                        _demod_state = 0;
                    }                       
                }
            }
        } break;

        case 3 /* fundamental 1st order synchronization */:
        case 4 /* fundamental 1st order demodulation */: {
            if (3 == _demod_state) {

                if (_d1_idx % FREQ_DIVISORS[_freq_idx][3] == 0) {
                    _demod_state = 4;
                    if(_iir_enabled) {
                        memset(iir_demods_adc, 0, sizeof(iir_demods_adc));
                    } else {
                        memset(_demods, 0, sizeof(_demods));
                    }    
                    _demod_idx = 0;
                }
            }
            if (4 == _demod_state) {

                mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC, true);
                if(_iir_enabled) {
                    iir_demods_adc[_demod_idx++ % IIRLENGTH] += mpd_ac_cur;
                    if (_demod_idx == IIRLENGTH * _demod_iter) {
                        _demod_state = 0;
                    }
                } else {
                    _demods[_demod_idx++ % FREQ_DIVISORS[_freq_idx][2]] += mpd_ac_cur;
                    if (_demod_idx == FREQ_DIVISORS[_freq_idx][2] * _demod_iter) {
                        _demod_state = 0;
                    }                       
                }
            }
        } break;

        // case 5 /* fundamental 2nd order synchronization */:
        // case 6 /* fundamental 2nd order demodulation */: {
        //     if (5 == _demod_state) {
        //         if (_d1_idx % (FREQ_DIVISORS[_freq_idx][2] * 2) == 0) {
        //             _demod_state = 6;
        //             memset(_demods, 0, MAXLENGTH * sizeof(float));
        //             _demod_idx = 0;
        //         }
        //     }
        //     if (6 == _demod_state) {
        //         mpd_ac_cur = mcu_adc.dval((int)mcu::adc::ID::MZ_MPD_AC_ADC, true); 
        //         #if ADC_TABLE
        //             if (_demod_idx < DEMOD_LENGTH){
        //                 iir_demods_adc[_demod_idx] = mpd_ac_cur;
        //             }
        //         #endif 
        //         _demods[_demod_idx++ % (FREQ_DIVISORS[_freq_idx][2] * 2)] += mpd_ac_cur;
        //         if (_demod_idx == FREQ_DIVISORS[_freq_idx][2] * _demod_iter * 2)
        //             _demod_state = 0;
        //     }
        // } break;
    }
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);
}

void Servo::demod_calc(int method, int ph, F32 &real, F32 &img) {
    F32 sine_component = 0.0f, cosine_component = 0.0f;
    int length;
    float fDemodDivisor = 5.0f / 65535 * 1000 * 0x800/10;
    static F32 results[MAXLENGTH];
    uint16_t vga_gain = 1;  //except vga_base

    if (_iir_enabled) {
        if ((ph == 0) || (ph == 3)) {
            // vga_gain = VGA_RATIO * vga_debug_gain;
            vga_gain = vga_debug_gain;

            iir_numerators(0.01546629f,  0.0f, -0.01546629f);   
            iir_denominators(1.0f, -1.70547281f, 0.96906742f);    
        } else {
            vga_gain = vga_debug_gain;
            // iir_numerators(0.013881f,0,-0.013881f);
            // iir_denominators(1.0f, -1.87590f, 0.97224f);
            iir_numerators(0.01241106f,  0.0f, -0.01241106f);
            iir_denominators(1.0f, -1.87865412f,  0.97517788f);
        }
        length = IIRLENGTH;
        assert(length < DEMOD_LENGTH);
        memset(filtered_demod_adc, 0 , sizeof(filtered_demod_adc));
        filtered_demod_adc[0] = 0;
        filtered_demod_adc[1] = 0;
        for (int i = 2; i < length; i++) {
            filtered_demod_adc[i] = (F32)((_iir_numerators[2] * iir_demods_adc[i-2] + 
                _iir_numerators[1] * iir_demods_adc[i-1] + 
                _iir_numerators[0] * iir_demods_adc[i]) -
                ( _iir_denominators[2] * filtered_demod_adc[i-2] + 
                _iir_denominators[1] * filtered_demod_adc[i-1]));
        }

        for (int i = 0; i < (IIRLENGTH - IIRLENGTH_First - IIRLENGTH_End); i++) {
            sine_component += filtered_demod_adc[i] * _demod_sine[i % FREQ_DIVISORS[_freq_idx][3]];
            cosine_component += filtered_demod_adc[i] * _demod_cosine[i % FREQ_DIVISORS[_freq_idx][3]];
        }
        real = _sine = sine_component * 10 / (vga_gain * _demod_iter* (IIRLENGTH - IIRLENGTH_End - IIRLENGTH_First)); 
        img = _cosine = cosine_component * 10 / (vga_gain * _demod_iter* (IIRLENGTH - IIRLENGTH_End - IIRLENGTH_First));
        #if ABC_DEBUG 
            
        if(abc_debug.en_demod_copy && ph == abc_debug.demod_tab_ph()) {
            memcpy(abc_debug.demods_adc, iir_demods_adc, sizeof(iir_demods_adc));
            memcpy(abc_debug.filtered_demod_adc, filtered_demod_adc, sizeof(filtered_demod_adc));
            abc_debug.filtered_demod_adc[0] = _sine;
            abc_debug.filtered_demod_adc[1] = _cosine;
            abc_debug.en_demod_copy = false;
        }

        #endif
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

        for (int i = 0; i < length; i++) {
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
        real = _sine = sine_component;
        img = _cosine = cosine_component;
    }
}

// void Servo::demod_now(int method, F32 &i, F32 &q) {
//     // debug_printf("demod now.\n");
//     switch (method) {
//     case 0:
//         demod_state(1); break;
//     case 1:
//         demod_state(3); break;
//     case 2:
//         demod_state(5); break;
//     }
//     while (demod_state())
//         ;
//     change_theta(_theta);
//     demod_calc(method, i, q);
//     // debug_printf("demod value %f, %f.\n", i, q);
// }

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

void MZ_Controller_PID::active(bool state) {
    _stage = COARSE_STAGE;
    // utils::debug::printf("MZ_Controller_PID COARSE_STAGE\n");
    utils::PID::active(state);
}

F32 MZ_Controller_PID::x(void) {
    // int fidx, amp, theta, iter;
    // float factor, dither_factor = _dither_factor;
    // abc_servo.setting(&fidx, &amp, &theta, &iter);
    abc_servo.setting(_freq_idx, _amp, _theta, _iter);

    uint16_t amp_dval = ABC_DITHER_AMP_TO_CODE(_amp);

    // if( (0 == _ph) || (3 == _ph)) {
    if( (0 == _method)) {
        // ucVgaSet = abc_control.vga_base *vga_debug_gain* VGA_RATIO;
        ucVgaSet = (uint16_t)(abc_control.vga_gain_base)* VGA_RATIO;
    } else {
        // ucVgaSet = abc_control.vga_base*vga_debug_gain;
        ucVgaSet = (uint16_t)(abc_control.vga_gain_base);
    }

    ad5274.dval(ucVgaSet);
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
            abc_servo.dither1(d1, FREQ_DIVISORS[_freq_idx][0], amp_dval);
            abc_servo.dither2(d2, FREQ_DIVISORS[_freq_idx][1], amp_dval);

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
            if(_iir_enabled) {
                abc_servo.dither1(_ph, FREQ_DIVISORS[_freq_idx][0], amp_dval); //IIR use child freq
            } else {
                abc_servo.dither1(_ph, FREQ_DIVISORS[_freq_idx][2], amp_dval);  //non-iir use parent freq
            }
            abc_servo.enable_dither(true);

            utils::rtos::delay(BLACKOUT_TIME_IN_MS);

            abc_servo.demod_state(3);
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

        // case 2 /* fundamental 2nd */: {
        //     abc_servo.dither1(_ph, FREQ_DIVISORS[_freq_idx][2] * 2, amp_dval);
        //     abc_servo.enable_dither(true);

        //     utils::rtos::delay(BLACKOUT_TIME_IN_MS);

        //     abc_servo.demod_state(5);
        //     while (abc_servo.demod_state())
        //         ;

        //     abc_servo.enable_dither(false);
        // } break;
    }

    abc_servo.iir_enable(_iir_enabled);
    abc_servo.change_theta(_theta, _ph, _iir_enabled);
    // abc_servo.change_theta(_theta,_ph);
    abc_servo.demod_calc(_method,  _ph, fDemod[0], fDemod[1]);
    // abc_debug.en_demod_copy = 0;
    auto ret_amp = sqrt(fDemod[0] * fDemod[0] + fDemod[1] * fDemod[1]);
    _curr_demod = ret_amp * _polarity * (fDemod[0] > 0 ? 1 : -1);
    return _curr_demod;   
}

void MZ_Controller_PID::y(F32 out) {    

    if(_bias_update == false)  {
        return;
    }
    if (FINE_STAGE == _stage)  /*FINE_STAGE*/
    {
        if (fabs(_curr_demod) > fFineStageThresh) {
            _stage_cnt++;
            if (_stage_cnt >= 12) {
                _stage = COARSE_STAGE;
                _stage_cnt = 0;
            }
        } else {
            _stage_cnt = 0;
        } 

        if (fabs(_curr_demod) > fFineStageThresh)
        {
            fFineTuneStep = fCoarStepThreshold;
        } 
        else 
        {
            fFineTuneStep = fFineStepThreshold;
        }
        
        auto fine_step = fabs(out) > fFineTuneStep ? fFineTuneStep : fabs(out);
        // out = (_target - _curr_demod) > 0 ? fine_step : -fine_step;
    } 
    else    /*COARSE_STAGE*/
    {        
        if (fabs(_curr_demod) < fFineStageThresh) {
            _stage_cnt++;
            if (_stage_cnt >= 6) {
                _stage = FINE_STAGE;
                _stage_cnt = 0;
            }
        } else {
            _stage_cnt = 0;
        }        
    }
    prev_out = 1.991f * ad5668.aval(_ch); // for debug

    if(abc_servo.enDacSet())
    {
        last_out = last_out + out;
        if (last_out > _out_max || last_out < _out_min) {
            last_out = 2.2;  //if out of range, recover to mid value
        }
        ad5668.aval(_ch, last_out / 1.991f); 
        #if ABC_DEBUG & Grab_Abnomal_Bias
        float abs_out = fabs(out);
        if(abs_out > (fCoarStepThreshold + 0.0001)) {
            abc_debug.logging(_ph);
        }
        #endif
    }

    // if(_ph == ucTestPh)
    // {
    //     debug_printf("%4.5f \t%1.5f\n",_curr_demod,last_out);
    // }   
}

F32 MZ_Controller_PID::y(void) { 
    _curr_y = ad5668.aval(_ch) * 1.991f;
    return _curr_y; 
}
#else

void Servo::enable_dither(bool ena) {

    if( (!_dither_enable) && (ena) ){ // from disable to enable        
        mcu_adc.ADC_sequence = false;
        while(!mcu_adc.ADC_single);
        // wait ADC handling finished in sequence ISR          
    }

    _dither_enable = ena;
}

void Servo::DmaStart(void)
{
    if (_dither_enable) 
    {
        if(0 == dither_en_now)
        {
            mcu_adc.adc_mode_switch(ADC_SINGLE_MODE);                     //switching ADCmode, and x() will wait ADC sequence ISR to finish last sequence sample and disable sequence
            dither_en_now = 1;
        }
        if((!dma_inprocess) && mcu_adc.ADC_single){
            AbcDma_Trigger(_dma_phase); //start 
            dma_inprocess = true;
        }

    } else {
        if(1 == dither_en_now){
            mcu_adc.adc_mode_switch(ADC_SEQUENCE_MODE);             //switching ADCmode to sequence(from dma/signal), no wait
            dither_en_now = 0;
        }
    }
}

float *Servo::Dma_Demod_Table(uint16_t &Length) {
    Length = ABC_LCM_LEN;
    return gAbcDataBuf.usDemodTab;
}

void MZ_Controller_PID::active(bool state) {
    _stage = COARSE_STAGE;
    // utils::debug::printf("MZ_Controller_PID COARSE_STAGE\n");
    utils::PID::active(state);
}

F32 MZ_Controller_PID::x(void) {

    if( (0 == _ph) || (3 == _ph)) {
        // ucVgaSet = abc_control.vga_base *vga_debug_gain* VGA_RATIO;
        ucVgaSet = abc_polling.vga_gain_base_parent_new;
    } else {
        // ucVgaSet = abc_control.vga_base*vga_debug_gain;
        ucVgaSet = abc_polling.vga_gain_base_new;
    }

    ad5274.dval(ucVgaSet);

    abc_servo.dmaPhase(_ph);
    abc_servo.enable_dither(true);
    #if IRQ_TIME_MEASURE
    uint64_t ticks_start = sys_hrc.current();
    #endif
    for(uint8_t i = 0; i < 100; i++)
    {
        utils::rtos::delay(2); 
        if(abc_servo.dmadone())
        {
            i = 100;            
        }
    }
    #if IRQ_TIME_MEASURE
    last_hrc_tick = sys_hrc.current() - ticks_start; //measure time: parent=19.8ms, child=17.8ms
    #endif
    abc_servo.enable_dither(false);
    abc_servo.dmaInProcess(false);

    AbcDma_DemodCalc(_ph,fDemod);

    auto ret_amp = sqrt(fDemod[0] * fDemod[0] + fDemod[1] * fDemod[1]);
    _curr_demod = ret_amp * _polarity * (fDemod[0] > 0 ? 1 : -1);
     
    return _curr_demod;
}

void MZ_Controller_PID::y(F32 out) {    

    if (FINE_STAGE == _stage)  /*FINE_STAGE*/
    {
        if (fabs(_curr_demod) > fFineStageThresh) {
            _stage_cnt++;
            if (_stage_cnt >= 12) {
                _stage = COARSE_STAGE;
                _stage_cnt = 0;
            }
        } else {
            _stage_cnt = 0;
        } 

        if (fabs(_curr_demod) > fFineStageThresh) {
            fFineTuneStep = fCoarStepThreshold;
        } else {
            fFineTuneStep = fFineStepThreshold;
        }
        
        auto fine_step = fabs(out) > fFineTuneStep ? fFineTuneStep : fabs(out);
        out = (_target - _curr_demod) > 0 ? fine_step : -fine_step; // limit step or not
    } 
    else    /*COARSE_STAGE*/
    {        
        if (fabs(_curr_demod) < fFineStageThresh) {
            _stage_cnt++;
            if (_stage_cnt >= 6) {
                _stage = FINE_STAGE;
                _stage_cnt = 0;
            }
        } else {
            _stage_cnt = 0;
        }        
    }

    prev_out = 1.991f * ad5668.aval(_ch); // for debug

    if(abc_servo.enDacSet())
    {
        last_out = last_out + out;
        if (last_out > _out_max || last_out < _out_min) {
            last_out = 2.2;  //if out of range, recover to mid value
        }
        ad5668.aval(_ch, last_out / 1.991f); 
        #if ABC_DEBUG & Grab_Abnomal_Bias
        float abs_out = fabs(out);
        if(abs_out > (fCoarStepThreshold + 0.0001)) {
            abc_debug.logging(_ph);
        }
        #endif
    }

    if(_ph == ucTestPh)
    {
        debug_printf("%4.5f \t%1.5f\n",_curr_demod,last_out);
    }   
}

F32 MZ_Controller_PID::y(void) { 
    _curr_y = ad5668.aval(_ch) * 1.991f;
    return _curr_y; 
}
#endif

#if ABC_DEBUG

ABC_Debug::ABC_Debug() {}

ABC_Debug::~ABC_Debug() {}

void ABC_Debug::log_clear(void) {
    _log_enabled = false;
    _log_id = 0;
    memset(_log_buf,0,sizeof(_log_buf));

    _loop_id = 0;
}

void ABC_Debug::logging(uint8_t ph) {
    uint8_t fine = 0;
   
    _logging = true; // log starting

    if (_log_enabled) {
        if(LOG_MAXLENGTH > _log_id) {
            log_struct * buf = &_log_buf[_log_id++];

            buf->loop_id = _loop_id;
            buf->time_tick = (float)sys_hrc.current()/sys_hrc.SEC_TICKS;
            buf->phase_id = ph;

            for (uint8_t i = 0; i < 6; i++) {
                buf->phase_bias = 1.991f * ad5668.aval(PH2DCCH_5668[ph]);
                if(abc_mzms[i].stage()) {
                    fine |= (1 << i);
                } 
            
            }
            buf->vgar = abc_mzms[ph].vgar();
            buf->converged = fine;
            float sine,cosine;
            abc_mzms[ph].demod_now(sine,cosine);
            buf->sine_demod = sine;
            buf->cosine_demod = cosine;
            buf->curr_demod = abc_mzms[ph].curr_demod();
        } else {
            _log_enabled = false;
        }
    }
    _loop_id++;
    _logging = false; // log ending
}

uint16_t ABC_Debug::export_abc_log(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_log_count, uint16_t *remain_count) {

    uint16_t count = 0;
    if((32*export_log_count)>buf_size) {  //sizeof(log_struct) = 32
        *remain_count = 0;
        count = 0;
        return count;
    }
    // uint64_t startTime = sys_hrc.current();
    // while(_logging) {
    //     if(sys_hrc.gettime_diff(startTime) > 2*sys_hrc.SEC_TICKS) {
    //         return 0;
    //     }
    // }
    
    
    uint16_t total_log_count = _log_id; //total log count from _log_id
    if(index_offset >= total_log_count) {
        *remain_count = 0;
        count = 0;
        return count;
    }
    uint16_t left_count = total_log_count - index_offset;
    count = export_log_count>left_count? left_count: export_log_count;
    memset(buf, 0, buf_size);
    memcpy(buf, (uint8_t *)_log_buf + index_offset*sizeof(log_struct), count*sizeof(log_struct));
    *remain_count = left_count - count;
    return count;
}

void ABC_Debug::demod_tab_clear(void) {
    en_demod_copy =false;
    memset(demods_adc,0,sizeof(demods_adc));
    memset(filtered_demod_adc,0,sizeof(filtered_demod_adc));
}

uint16_t ABC_Debug::export_abc_tab(uint8_t *buf, size_t buf_size, uint16_t index_offset, uint16_t export_data_count, uint16_t *remain_count, uint8_t data_type) {

    uint16_t count = 0;
    uint8_t data_size[] = {2,4};

    if(data_type >2) {
       *remain_count = 0;
        count = 0;
        return count; 
    } 
    if((data_size[data_type]*export_data_count)>buf_size) {
        *remain_count = 0;
        count = 0;
        return count;
    }
    #if !ABC_GPT
    uint64_t startTime = sys_hrc.current();
    while(!abc_servo.dmadone()) {
        if(sys_hrc.gettime_diff(startTime) > 2*sys_hrc.SEC_TICKS) {
            *remain_count = 0;
            count = 0;
            return count;
        }
        utils::rtos::delay(1);
    }
    #endif
    
    uint16_t total_data_count = DEMOD_LENGTH; //total log count from DEMOD_LENGTH
    if(index_offset >= total_data_count) {
        *remain_count = 0;
        count = 0;
        return count;
    }
    uint16_t left_count = total_data_count - index_offset;
    count = export_data_count>left_count? left_count: export_data_count;
    memset(buf, 0, buf_size);
    if(0 == data_type)/*demod raw data, uint16_t*/ {
        memcpy(buf, (uint8_t *)demods_adc + index_offset*2, count*2);
    } else /*demod filter data, float*/{
        memcpy(buf, (uint8_t *)filtered_demod_adc + index_offset*4, count*4);
    }
    
    *remain_count = left_count - count;
    return count;
}
#endif

ABC_Controller::ABC_Controller()
    : utils::ActiveObject{"ABC_CTRL", osPriorityNormal, ABC_CTRL_STACKSIZE}
    {
        // initialize_default();
    #if HAS_MODULE_HITLESS
        if(a_cfp2::hitless_flag) {
            return;
        }
    #endif
        vga_base = 0x1;
        vga_gain_base = vga_base * vga_debug_gain;
        vga_gain_base_parent = vga_base * vga_debug_gain * VGA_RATIO;
        initialize_default();
    }

void ABC_Controller::initialize_default() {
    #if ABC_GPT
    for(uint8_t i = 0; i < 6; i++)
    {
        abc_mzms[i].iir_enable(true); 
        abc_mzms[i].freq(abc_mzms[i].iir_enable()? 0: 3);
        // abc_mzms[i].iter(256); //only for no-iir
        if (0 == i || 3 == i) //parent
        {           
            abc_mzms[i].method(0);
            abc_mzms[i].iter(abc_mzms[i].iir_enable()? 3: 256); ////FREQ_IIR_SAMP_CYCLE[1]
            abc_mzms[i].theta(210);
            abc_mzms[i].DitherAmp(8);   //dither amp , unit mV
            abc_mzms[i].polarity(1);
            abc_mzms[i].gain(0, 1e-5, 0);  // (0, 1e-5, 0); (2e-5, 3.3e-5, 0);
            abc_mzms[i].integral_range(-2500.0f, 2500.0f);
        } 
        else    //child
        {   
            abc_mzms[i].method(1);
            abc_mzms[i].iter(abc_mzms[i].iir_enable()? 1: 256); ////FREQ_IIR_SAMP_CYCLE[0]
            abc_mzms[i].theta(10);
            abc_mzms[i].DitherAmp(5);   //dither amp , unit mV
            abc_mzms[i].polarity(1);
            abc_mzms[i].gain(1.5e-6, 2.5e-6, 0);
            abc_mzms[i].integral_range(-15000.0f, 15000.0f);
        }
       //  abc_mzms[i].active(true);
    }

    #else
    // if(Servo::METHOD_DMA == abc_servo.ServoMethod()) { /*Method_DMA*/  
        AbcDma_ParamsInit();
    // }

    for(uint8_t i = 0; i < 6; i++)
    {
        if (0 == i || 3 == i) //parent
        {            
            #if FS_100K_P10K_C7K
            abc_mzms[i].theta(85);
            #elif FS_22K_P1p8K_C1p1K
            abc_mzms[i].theta(90);  
            #elif CHANGE_OPA_FILTER
            abc_mzms[i].theta(150); // OPA&filter modified
            #else
            abc_mzms[i].theta(233);   // (245+240+225+235+225+225+235+235)/8 =233
            #endif
            abc_mzms[i].DitherAmp(8);   //dither amp , unit mV
            abc_mzms[i].polarity(1);
            abc_mzms[i].gain(0, 1e-5, 0);  // (0, 1e-5, 0); (2e-5, 3.3e-5, 0);, max demod ripple =200, max bias ripple = 0.002, 0.002/200=1e-5
            abc_mzms[i].integral_range(-2500.0f, 2500.0f);
            abc_mzms[i].fineThresh(80);   //50.0
            abc_mzms[i].fFineStepThreshold = 0.0008;
            abc_mzms[i].fCoarStepThreshold = 0.0015;
        } 
        else    //child
        {            
            #if FS_100K_P10K_C7K
            abc_mzms[i].theta(290);
            #elif FS_22K_P1p8K_C1p1K
            abc_mzms[i].theta(255);  
            #elif CHANGE_OPA_FILTER
            abc_mzms[i].theta(350);  // OPA&filter modified
            #else
            abc_mzms[i].theta(70);  
            #endif
            abc_mzms[i].DitherAmp(5);   //dither amp , unit mV
            abc_mzms[i].polarity(1);
            abc_mzms[i].gain(1.5e-6, 2.5e-6, 0);
            abc_mzms[i].integral_range(-15000.0f, 15000.0f);
            abc_mzms[i].fineThresh(500);   //50.0
            abc_mzms[i].fFineStepThreshold = 0.001;
            abc_mzms[i].fCoarStepThreshold = 0.002;
        }
       //  abc_mzms[i].active(true);
    }

    #endif
    
}

void ABC_Controller::spin(void) {
#ifdef DEBUG
    utils::debug::printf("ABC_CTRL\n");
#endif // DEBUG

    while (true)
    {
        for (int i = 0; i < 6; i++) 
        {
            utils::rtos::delay(20);
            _breath_ticks ++;  
            #if IRQ_TIME_MEASURE
            time_ticks_in_isr = 0;   
            ticks_used_DMA_TRIG0_Int_Handler = 0;
            ticks_used_DMA_ADC_Int_Handler = 0;
            ticks_used_GP_Tmr1_Int_Handler = 0;  
            #endif     
            abc_mzms[i].service_incremental(); //timing based on log: interval between each phase =40ms, interval of one phase = 240ms
            #if ABC_DEBUG & !Grab_Abnomal_Bias
                if (abc_mzms[i].active()){ // log
                    abc_debug.logging(i);
                }
            #endif        
        }
         
    }
}


ABC_polling::ABC_polling()
    : utils::ActiveObject{"ABC_POLL", osPriorityLow, ABC_POLL_STACKSIZE} {
        memset(reserved, 0, sizeof(reserved));
    #if HAS_MODULE_HITLESS
        if(a_cfp2::hitless_flag) {
            //hitless params init
            if(0 == demodCalcFactor_child) { //default value in ram
                demodCalcFactor_child = DEMODCALCFACTOR_DEFAULT1;
            }
            if(0 == demodCalcFactor_parent) {
                demodCalcFactor_parent = DEMODCALCFACTOR_DEFAULT1;
            }
            if(0 == vga_gain_base_new) { //default value in ram
                vga_gain_base_new = (uint16_t)((float)abc_control.vga_gain_base * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
            }
            if(0 == vga_gain_base_parent_new) {
                vga_gain_base_parent_new = (uint16_t)((float)abc_control.vga_gain_base_parent * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
            }
            if(0x20221103 == a_cfp2::hitless_state.magic_version
             && 0x01020000 == utils::version::Inactive_version() 
             && 0x01020000 < utils::version::Active_version()) {
                vga_gain_base_new = (uint16_t)((float)abc_control.vga_gain_base * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
                vga_gain_base_parent_new = (uint16_t)((float)abc_control.vga_gain_base_parent * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
            }
            return;
        }
    #endif
        dis_polling = true;
        write_msa(0x9302,0);
        write_msa_float(0x9303, 1.0f, 1);
        demodCalcFactor_child = DEMODCALCFACTOR_DEFAULT1; //15 for TIA/ OPA increased
        demodCalcFactor_parent = DEMODCALCFACTOR_DEFAULT1;
        vga_gain_base_new = (uint16_t)((float)abc_control.vga_gain_base * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
        vga_gain_base_parent_new = (uint16_t)((float)abc_control.vga_gain_base_parent * (float)(vga_debug_gain) / VGA_DEBUG_GAIN_OLDVAL);
    }

void ABC_polling::spin(void) {
#ifdef DEBUG
    utils::debug::printf("ABC_POLL\n");
#endif // DEBUG
    
    while (true) {
        // if(abc_polling.dis_polling) {
        _breath_ticks ++;
        if(!ENABLE_ABC_POLLING()) {
            utils::rtos::delay(5);
            continue;
        }
        static uint64_t last_time_abc_collect_modulator_bias = 0;
        utils::abc::call_every(&last_time_abc_collect_modulator_bias, 2.0f, abc_collect_modulator_bias);

        static uint64_t last_time_abc_collect_cdm_gain_peak = 0;
        utils::abc::call_every(&last_time_abc_collect_cdm_gain_peak, 2.0f, abc_collect_cdm_gain_peak);

        static uint64_t last_time_abc_ctrl_status_refresh = 0;
        utils::abc::call_every(&last_time_abc_ctrl_status_refresh, 2.0f, abc_ctrl_status_refresh);

        if(ENABLE_CDM_GAIN_ADJ()) {
            static uint64_t last_time_adjust_cdm_drv_gain = 0;
            utils::abc::call_every(&last_time_adjust_cdm_drv_gain, 10.0f, adjust_cdm_drv_gain);
        }
    }
}

void ABC_polling::abc_ctrl_status_refresh() {
    abc_polling.write_msa(0x921C, abc_polling.stage_get_all());

    // for(int i =0;i<6;i++){
    //     abc_polling.write_msa_float(0x90C3 + 2*i, abc_mzms[i].curr_demod(), LITTLE_ENDIAN);
    // }
}

uint16_t ABC_polling::stage_get_all() {
    uint16_t sta = 0x0;
    for (int i = 0; i < 6; i++) {
        if (abc_mzms[i].stage()) {
            sta |= 1 << i;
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

    abc_polling.write_msa(0xB3A0, (uint16_t)(ph_xi_dac.aval() * 1000 / 2.0f));
    abc_polling.write_msa(0xB3B0, (uint16_t)(ph_xq_dac.aval() * 1000 / 2.0f));
    abc_polling.write_msa(0xB3C0, (uint16_t)(ph_yi_dac.aval() * 1000 / 2.0f));
    abc_polling.write_msa(0xB3D0, (uint16_t)(ph_yq_dac.aval() * 1000 / 2.0f));
    abc_polling.write_msa(0xB3E0, (uint16_t)(ph_xp_dac.aval() * 1000 / 2.0f));
    abc_polling.write_msa(0xB3F0, (uint16_t)(ph_yp_dac.aval() * 1000 / 2.0f));
}

void ABC_polling::abc_collect_cdm_gain_peak() {
    uint16_t ch;
    for (uint8_t ch = 0; ch < 4; ch++) {
        abc_polling.write_msa(0x9214 + ch, cdm_driver.gain(ch)); // 0x9214: XI gain, 0x9215: XQ, 0x9216:YI, 0x9217:YQ
    }
    for (uint8_t ch = 0; ch < 4; ch++) {
        abc_polling.write_msa(0x9218 + ch, cdm_driver.peak_detector(ch)); // 0x9218: XI, 0x9219: XQ, 0x921A:YI, 0x921B:YQ
    }
   
    app::vio::AIN mcu_slave(app::vio::AIN::ID::MCU2INTERNAL_TEMP_SNS);
    abc_polling.write_msa(0x921d, (uint16_t)(mcu_slave.aval()*256));
    
    float cdm_temp;
    if((cdm_temp = cdm_driver.temperature()) < 100.0f) {
        abc_polling.write_msa(0x921e, (uint16_t)(cdm_temp * 256.0f));
    }
    // abc_polling.write_msa(0x921e, (uint16_t)(cdm_driver.temperature()*256));//error val
}
 
float ABC_polling::get_average_peak(uint16_t ch) {
    //get the array
    if( ch > 3) return 0;
    static uint8_t index = 0;
    peak_dector[ch][index++] = cdm_driver.peak_detector(ch);
    if(index >= PD_AVERAGE_COUNT) {
        index = 0;
    }
    //sort the array
    for(uint8_t i=0; i<PD_AVERAGE_COUNT-1; i++){
        for(uint8_t j=0; j<PD_AVERAGE_COUNT-1-i; j++){
            if(peak_dector[ch][j] > peak_dector[ch][j+1]){
                uint16_t temp = peak_dector[ch][j];
                peak_dector[ch][j] = peak_dector[ch][j+1];
                peak_dector[ch][j+1] = temp;
            }
        }
    }
    //calc the average(except min/max)
    float sum =0;
    uint8_t count = 0;
    for(uint8_t i=1; i<PD_AVERAGE_COUNT-1; i++) { //except min/max
        if(peak_dector[ch][i] !=0){
            sum +=peak_dector[ch][i];
            count ++;
        }
    }
    if(count !=0) {
        peak_dector_average[ch] = sum/count;
    }
    return peak_dector_average[ch];
}

void ABC_polling::adjust_cdm_drv_gain() {

    if (!cdm_driver.initialized_cfg) {
        return;
    }

    app::vio::AIN drv_3v3(app::vio::AIN::ID::DRV_3V3_ADC);
    if(drv_3v3.aval() < 3.0f) {
        return;
    }
    
    app::vio::AIN mcu_temp(app::vio::AIN::ID::MCU2INTERNAL_TEMP_SNS);
    // if (bd::cdm::Driver::MACOM_DRV == cdm_driver.drv_type()) {
    float temperature = mcu_temp.aval();
    for (uint8_t ch = 0; ch < 4; ch++) {
        float aver_pd = abc_polling.get_average_peak(ch);
        if (aver_pd < 10) return;
        #if 1
        float delta = 0.0f;
        if(temperature < 50) {
            return; //disable gain adjust in low temperature
            delta = abc_polling.read_msa_float(0x9303,1) *(50.0f-temperature)/50.0f;
            if (delta > 5.0f) { //max 5
                delta = 5.0f;
            }
        }
        float diff = (float)cdm_driver.PeakingDetector[ch] + delta - aver_pd;

        #else
        float diff = (float)cdm_driver.PeakingDetector[ch] - aver_pd;
        #endif
        // delta = temperature > 30 ? diff * 10 / 60 : diff * 20 / 30;
        if(fabs(diff) <= 0.5) {
           continue;
        }
        int16_t step = diff > 0? 1: -1;
        abc_polling.gain[ch] = cdm_driver.gain(ch);
        if(abc_polling.gain[ch] < 50 ){ //limit gain
            continue;
        }
        cdm_driver.gain(ch, abc_polling.gain[ch] + step);
    }
    // }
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
    // } else if ((addr >= app::msa::MSA::VENDOR_0xD800_BASEADDR && addr < app::msa::MSA::VENDOR_0xD800_BASEADDR + app::msa::MSA::VENDOR_0xD800_SIZE)) {
    //     return app::msa::MSA::REG_TYPE::VENDOR_0xD800;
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
    // case app::msa::MSA::REG_TYPE::VENDOR_0xD800 /* value */:
    //     ret = _vendor_0xD800[addr - app::msa::MSA::VENDOR_0xD800_BASEADDR];
    //     break;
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
    // case app::msa::MSA::REG_TYPE::VENDOR_0xD800 /* value */:
    //     _vendor_0xD800[addr - app::msa::MSA::VENDOR_0xD800_BASEADDR] = val;
    //     break;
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

float ABC_polling::read_msa_float(uint16_t addr, uint8_t endian) {
    float val_f;
    uint16_t data_buf[2];

    if (endian == pdLITTLE_ENDIAN) {
        data_buf[0] = read_msa(addr);
        data_buf[1] = read_msa(addr +1);        
    } else {
        data_buf[1] = read_msa(addr);
        data_buf[0] = read_msa(addr +1);     
    }
    memcpy(&val_f, data_buf, 4);
    return val_f;
}

void ABC_polling::write_bits_msa(uint16_t addr, uint16_t bits, uint16_t val) { // bits 1 for write
    val = (read_msa(addr) & (~bits)) | val;
    write_msa(addr, val);
}

void ABC_polling::write_bit_msa(uint16_t addr, uint8_t idx, uint8_t val) { // idx: 0-15, val:0-1
    write_bits_msa(addr, 1 << idx, val << idx);
}

void call_every(uint64_t *last_time, float interval_seconds, void (*func)()) {
    uint64_t current;
    current = sys_hrc.current();
    if (current - *last_time > (uint64_t)(interval_seconds * utils::clock::hrc::TICKS_PER_S)) {
        (*func)();
        *last_time = sys_hrc.current();
    }
}

} // namespace abc
} // namespace utils
#if ABC_GPT
extern "C" {
void GP_Tmr1_Int_Handler(void) { abc_tmr.isr(); }
}
#else
extern "C" {
void GP_Tmr0_Int_Handler(void) { abc_tmr.isr0(); }
}

extern "C" {
void GP_Tmr1_Int_Handler(void) { abc_tmr.isr1(); }
}

extern "C" {
void dmadone_set(bool done){ abc_servo.dmadone(done); }
bool dmadone_get(){ return abc_servo.dmadone(); }
uint16_t vga_base() {return abc_control.vga_base;}
uint16_t vga_parent() {return abc_polling.vga_gain_base_parent_new;}
uint16_t vga_child() {return abc_polling.vga_gain_base_new;}
float demodCalcFactor_child() {return abc_polling.demodCalcFactor_child;}
float demodCalcFactor_parent() {return abc_polling.demodCalcFactor_parent;}
#if ABC_DEBUG
void demod_copy_set(bool en){ abc_debug.en_demod_copy = en; }
bool demod_copy_get(){ return abc_debug.en_demod_copy; }
uint8_t * demod_copy_adc_buff() {return (uint8_t *)(abc_debug.demods_adc);} //gAbcDataBuf.uAdcDataTab,gAbcDataBuf.fAdcCalcTab
uint8_t * demod_copy_filter_buff() {return (uint8_t *)(abc_debug.filtered_demod_adc);}
void demod_tab_ph_set(uint16_t ph) { abc_debug.demod_tab_ph(ph); }
uint16_t demod_tab_ph_get() { return abc_debug.demod_tab_ph(); }
#endif
uint64_t current_hrc_ticks() {return sys_hrc.current();}
}
#endif
