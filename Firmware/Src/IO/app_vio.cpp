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
 * @brief Virtual IO Layer
 *
 */

#include <cmath>

#include "app_vio.h"
#include "bd_ad5592.h"
#include "bd_ad527x.h"
#include "bd_ad5668.h"
#include "mcu_adc.h"
#include "mcu_dac.h"
#include "mcu_gpio.h"
#include "util_imc.h"
#include "util_abc.h"

namespace app {
namespace vio {

DIO::DIO(ID id) : _id{id} {}

DIO::State DIO::state(void) {
#if defined(MCU_MAIN)
    if (_id < ID::PRG_ALRM1) {
        mcu::gpio::Pin pin(static_cast<mcu::gpio::ID>(_id));
        return static_cast<State>(pin.state());
    } else if (_id < ID::MCU2_SPI0_CS) {
        return static_cast<State>(
            ad5592_u59.state((int)_id - (int)ID::PRG_ALRM1));
    } else if (_id < ID::ID_MAX) {
        utils::imc::IMC_DIO dio((int)_id - (int)ID::MCU2_SPI0_CS);
        return static_cast<State>(dio.state());
    }
#elif defined(MCU_ABC)
    if (_id < ID::ID_MAX) {
        mcu::gpio::Pin pin(static_cast<mcu::gpio::ID>(_id));
        _state = static_cast<State>(pin.state());
        return _state;
    }
#endif
    // return static_cast<State>(0);
}

void DIO::state(DIO::State s) {
#if defined(MCU_MAIN)
    if (_id < ID::PRG_ALRM1) {
        mcu::gpio::Pin pin(static_cast<mcu::gpio::ID>(_id));
        pin.state(static_cast<mcu::gpio::State>(s));
    } else if (_id < ID::MCU2_SPI0_CS) {
        ad5592_u59.state((int)_id - (int)ID::PRG_ALRM1, (bool)s);
    } else if (_id < ID::ID_MAX) {
        utils::imc::IMC_DIO dio((int)_id - (int)ID::MCU2_SPI0_CS);
        dio.state((bool)s);
    }
#elif defined(MCU_ABC)
    if (_id < ID::ID_MAX) {
        mcu::gpio::Pin pin(static_cast<mcu::gpio::ID>(_id));
        pin.state(static_cast<mcu::gpio::State>(s));
    }
#endif
}

static const float C_AIN[(int)AIN::ID::ID_MAX][2] = {
#if defined(MCU_MAIN)
        {0.0f, 1.0f},// TX_MPD_DC_ADC,          // AIN0     TX optical power, Vadc = (0.375* log10 (PD Current/1uA) + 2.5 ) * 12/(3.3+12), Beta:Vlog = 0.2* log10 (PD Current/0.1uA) + 1.5
        {0.0f, 1.0f},// TX_MPD_AC_ADC,          // AIN1     TX optical AC amplitude, Vadc = 20*Vac/(2*1.414), Beta: Vout = 40*Vac/2/1.44
        {0.0f, 3.0f},// DRV_4V_ADC,             // AIN2     Vadc=4V_DRV/3
        {0.0f, 2.0f},// ICR_3V3_ADC,            // AIN3     Vadc = 3V3_ICR/2
        {0.0f, 0.67f},// SOA_CURR_ADC,          // AIN5     SOA current monitor , Vadc1, I = Vadc/1.5 = 0.67* Vadc
        {0.0f, 2.0f},// SOA_VOL_ADC,            // AIN6	    SOA_Vadc = Vsoa/2 -> Vsoa = 2*Vadc
        {0.0f, 1.0f},// HW_VER_ADC,             // AIN7     HW_VER monitor, 000= 0V~0.2V
        {0.0f, 1.0f},// RX_MPD_ADC,             // AIN8     Rx optical power, Vadc = (0.375* log10 (PD Current/1uA) + 2.5 ) * 10/(4.75+10)
        {0.0f, 1.0f},// PI_XI,                  // AIN9     TIA output peak indicator for XI
        {0.0f, 1.0f},// PI_YI,                  // AIN10    TIA output peak indicator for YI
        {0.0f, 1.0f},// PI_XQ,                  // AIN11    TIA output peak indicator for XQ
        {0.0f, 1.0f},// PI_YQ,                  // AIN12    TIA output peak indicator for YQ
        {0.0f, 1.0f},// CASE_THM_ADC,           // AIN13    Case temperature monitor
        {0.0f, 1.0f},// PCB_TEMP_ADC,           // AIN14    PCB temperature monitor
        {0.0f, 1.0f},// MOD_THERM_ADC,          // AIN15    CDM TEC RTD ADC
        {0.0f, 1.0f},// MCU1INTERNAL_TEMP_SNS,  // AIN20    Temperature Sensor Channel Data
        {0.0f, 2.0f},// MCU1INTERNAL_AVDD,      // AIN21    AVDD/2 Channel Data.
        {0.0f, 2.0f},// MCU1INTERNAL_IOVDD0,    // AIN22    IOVDD0/2 Channel Data
        {0.0f, 1.0f},// MCU1INTERNAL_IOVDD1,    // AIN23    IOVDD1 Channel Data

        // // AD5592-U28        
        {0.0f, 1.0f},// GA_XI, 
        {0.0f, 1.0f},// GA_XQ,
        {0.0f, 1.0f},// GA_YI,
        {0.0f, 1.0f},// GA_YQ,

        // // AD5592-U59, 6 pins in
        {0.0f, 1.0f},// ITEC,   // ITEC  //TEC current, Vadc = 1.25+I*0.525
        {0.0f, 1.0f},// VTEC,   // VTEC  //TEC voltage,  Vadc = 1.25+0.25*Vtec
        {0.0f, 2.0f},// IN_3V3_ADC,  //3V3_IN voltage monitor, Vadc = V/2
#endif
        // // MCU_ABC MCU ADC
        {0.0f, 1.0f},// MZ_MPD_DC_ADC,          // AIN0     TX Optical PWR detection from  MZM, Vadc = I*20k
        {0.0f, 1.0f},// DSP_VDD18_ADC,          // AIN1     DSP VDD18 power monitor, Vadc = V
        {0.0f, 1.0f},// MZ_MPD_AC_ADC,          // AIN2     ABC AC IN, Vadc=20K*Iin*51*(Rset/1K+1)
        {0.0f, 1.0f},// DSP_VDDM_ADC,           // AIN3     DSP VDDM power monitor, Vadc = V
        {0.0f, 2.0f},// MCU_3V3_ADC,            // AIN4     3V3_MCU power monitor, Vadc = V/2
        {0.0f, 11.0f},// PWR_15V_ADC,           // AIN5     15V power monitor, Vadc = V/11
        {0.0f, 1.0f},// DSP_VDD_ADC,            // AIN6     DSP VDD power monitor, Vadc = V
        {0.0f, 3.0f},// PVIN_TEC_ADC,            // AIN7     3V3_TEC voltage monitor, Vadc = V/2
        {0.0f, 1.0f},// DSP_VDDA12_ADC,         // AIN8     DSP VDDA12 power monitor, Vadc = V
        {0.0f, 2.0f},// DRV_3V3_ADC,            // AIN9     DRV_3V3 power monitor, Vadc = V/2
        {-25.0f, 11.0f},// N2V5_ADC,            // AIN10    N2V5 power monitor, Vadc=(25 + V)/11
        {0.0f, 3.0f}, //SOA_PW_ADC,             // AIN11,   Vadc= Vsoa_pw/3
        {0.0f, 1.0f},// DSP_VDDA_ADC,           // AIN12    DSP VDDA power monitor, Vadc = V
        {0.0f, 3.0f},// RX_5V_ADC,              // AIN13    5V_RX power monitor, Vadc=V/3
        {0.0f, 3.0f},// TX_5V_ADC,              // AIN14    5V_TX power monitor, Vadc=V/3
        {0.0f, 2.0f},// REF_A_3V_ADC,           // AIN15    3V reference
        {0.0f, 1.0f},// MCU2INTERNAL_TEMP_SNS,  // AIN20    Temperature Sensor Channel Data
        {0.0f, 2.0f},// MCU2INTERNAL_AVDD,      // AIN21    AVDD/2 Channel Data
        {0.0f, 2.0f},// MCU2INTERNAL_IOVDD0,    // AIN22    IOVDD0/2 Channel Data
        {0.0f, 1.0f},// MCU2INTERNAL_IOVDD1,    // AIN23    IOVDD1 Channel Data
};

#if 0
static const float TEMP2THERM[][2] = {
    // {-40, 195.652}, {-35, 148.171}, {-30, 113.347}, {-25, 87.559}, {-20, 68.237}, {-15, 53.65}, {-10, 42.506}, {-5, 33.892}, {0, 27.219}, {5, 22.021}, {10, 17.926}, {15, 14.674}, {20, 12.081}, {25, 10}, {30, 8.315}, {35, 6.948}, {40, 5.834}, {45, 4.917}, {50, 4.161}, {55, 3.535}, {60, 3.014}, {65, 2.586}, {70, 2.228}, {75, 1.925}, {80, 1.669}, {85, 1.452}, {90, 1.268}, {95, 1.11}, {100, 0.974}, {105, 0.858}, {110, 0.758}, {115, 0.672}, {120, 0.596}, {125, 0.531}
    {-40,	248.0444777},
    {-39,	232.9223578},
    {-38,	218.8392115},
    {-37,	205.716204},
    {-36,	193.4810151},
    {-35,	182.0672592},
    {-34,	171.41396},
    {-33,	161.4650753},
    {-32,	152.1690661},
    {-31,	143.4785065},
    {-30,	135.3497294},
    {-29,	127.7425047},
    {-28,	120.6197473},
    {-27,	113.9472518},
    {-26,	107.6934507},
    {-25,	101.8291946},
    {-24,	96.32755223},
    {-23,	91.16362769},
    {-22,	86.31439441},
    {-21,	81.75854322},
    {-20,	77.47634379},
    {-19,	73.44951812},
    {-18,	69.66112477},
    {-17,	66.09545313},
    {-16,	62.73792657},
    {-15,	59.57501382},
    {-14,	56.59414775},
    {-13,	53.78365094},
    {-12,	51.13266743},
    {-11,	48.63110008},
    {-10,	46.26955309},
    {-9,	44.03927911},
    {-8,	41.93213077},
    {-7,	39.940516},
    {-6,	38.05735697},
    {-5,	36.27605227},
    {-4,	34.59044212},
    {-3,	32.99477628},
    {-2,	31.48368449},
    {-1,	30.05214915},
    {0,	28.69548022},
    {1,	27.40929195},
    {2,	26.18948141},
    {3,	25.03220867},
    {4,	23.9338785},
    {5,	22.89112334},
    {6,	21.9007877},
    {7,	20.95991356},
    {8,	20.06572694},
    {9,	19.21562547},
    {10,	18.40716677},
    {11,	17.63805779},
    {12,	16.90614484},
    {13,	16.20940437},
    {14,	15.5459344},
    {15,	14.91394656},
    {16,	14.31175869},
    {17,	13.73778797},
    {18,	13.1905445},
    {19,	12.66862538},
    {20,	12.17070915},
    {21,	11.69555063},
    {22,	11.24197613},
    {23,	10.80887896},
    {24,	10.39521523},
    {25,	10},
    {26,	9.62230362},
    {27,	9.261248343},
    {28,	8.916005159},
    {29,	8.585790838},
    {30,	8.269865164},
    {31,	7.967528358},
    {32,	7.678118656},
    {33,	7.401010053},
    {34,	7.135610189},
    {35,	6.881358372},
    {36,	6.637723722},
    {37,	6.404203437},
    {38,	6.180321171},
    {39,	5.965625502},
    {40,	5.759688513},
    {41,	5.562104442},
    {42,	5.372488434},
    {43,	5.190475353},
    {44,	5.015718681},
    {45,	4.847889473},
    {46,	4.68667538},
    {47,	4.531779734},
    {48,	4.382920683},
    {49,	4.239830378},
    {50,	4.102254209},
    {51,	3.969950091},
    {52,	3.842687785},
    {53,	3.72024826},
    {54,	3.602423098},
    {55,	3.489013925},
    {56,	3.379831883},
    {57,	3.274697125},
    {58,	3.173438346},
    {59,	3.075892336},
    {60,	2.981903558},
    {61,	2.891323752},
    {62,	2.804011563},
    {63,	2.719832184},
    {64,	2.638657024},
    {65,	2.560363394},
    {66,	2.484834206},
    {67,	2.411957694},
    {68,	2.341627146},
    {69,	2.273740654},
    {70,	2.208200874},
    {71,	2.144914804},
    {72,	2.083793568},
    {73,	2.024752213},
    {74,	1.967709523},
    {75,	1.912587834},
    {76,	1.859312863},
    {77,	1.807813549},
    {78,	1.758021894},
    {79,	1.709872822},
    {80,	1.663304036},
    {81,	1.618255893},
    {82,	1.574671273},
    {83,	1.532495465},
    {84,	1.491676054},
    {85,	1.452162814},
    {86,	1.413907609},
    {87,	1.376864295},
    {88,	1.340988628},
    {89,	1.306238181},
    {90,	1.27257226},
    {91,	1.239951824},
    {92,	1.208339413},
    {93,	1.177699077},
    {94,	1.147996308},
    {95,	1.119197976},
    {96,	1.091272268},
    {97,	1.064188633},
    {98,	1.037917721},
    {99,	1.012431336},
    {100,	0.987702383},
    {101,	0.963704822},
    {102,	0.94041362},
    {103,	0.917804712},
    {104,	0.895854956},
    {105,	0.874542094},
    {106,	0.853844716},
    {107,	0.833742226},
    {108,	0.814214804},
    {109,	0.795243373},
    {110,	0.776809573},
    {111,	0.758895728},
    {112,	0.741484817},
    {113,	0.72456045},
    {114,	0.708106839},
    {115,	0.692108774},
    {116,	0.676551601},
    {117,	0.661421201},
    {118,	0.646703963},
    {119,	0.632386767},
    {120,	0.618456967},
    {121,	0.604902365},
    {122,	0.591711202},
    {123,	0.578872131},
    {124,	0.566374211},
    {125,	0.554206883}
};
#endif
float AIN::aval_raw(void) {
    float aval = 0.0f;
#if defined(MCU_MAIN)
    if (_id < ID::GA_XI) {
        aval = mcu_adc.aval((int)_id);
    } else if (_id < ID::ITEC) {
        aval = ad5592_u28.aval_adc((int)_id - (int)ID::GA_XI + 4);
    } else if (_id < ID::MZ_MPD_DC_ADC) {
        aval = ad5592_u59.aval_adc((int)_id - (int)ID::ITEC + 3);

    } else {
        utils::imc::IMC_AIN ain((int)_id - (int)ID::MZ_MPD_DC_ADC);
        uint16_t dval;
        ain.val(aval, dval);
    }


#elif defined(MCU_ABC)
    if (_id < ID::ID_MAX) {
        aval = mcu_adc.aval((int)_id);
    } 
#endif
    return aval;
}

float AIN::aval(void) {
    float aval = aval_raw(); 
#if defined(MCU_MAIN)
    // if (_id == MZ_MPD_AC_ADC) { // TODO?
    //     auto r = 180000.0f * 51 * (100000.0f / 1000.0f + 1);
    //     return aval / r;
    // }
    if (_id == MOD_THERM_ADC) {
        float r = 10000.0f / (2.5f / aval - 1);
        return 1.0f / (log(r / 10000.0f) / 3892.0f + 1.0f / (25.0f + 273.15f)) - 273.15f; // change 3900 into 3892
    }
    if (_id == CASE_THM_ADC) {
        if (1 <= mcu_flash.hardware_version_id()) { //beta 001 + beta 002
            return -191.3f * aval + 209.59f;
        }
        //default alpha
        float r = 10000.0f / (2.5f / aval - 1);
        return 1.0f / (log(r / 10000.0f) / 3434.0f + 1.0f / (25.0f + 273.15f)) - 273.15f;

    }
    if (_id == PCB_TEMP_ADC) {
        if (1 <= mcu_flash.hardware_version_id()) { //beta 001  + beta 002
            return -191.3f * aval + 209.59f;
        }
        //default alpha
        float r = 10000.0f / (2.5f / aval - 1);
        return 1.0f / (log(r / 10000.0f) / 3434.0f + 1.0f / (25.0f + 273.15f)) - 273.15f;
    }
#endif
    return C_AIN[(int)_id][0] + C_AIN[(int)_id][1] * aval;
}


uint16_t AIN::dval(void) {
    uint16_t dval;
#if defined(MCU_MAIN)
    if (_id < ID::GA_XI) {
        dval = mcu_adc.dval((int)_id);
    } else if (_id < ID::ITEC) {
        dval = ad5592_u28.dval_adc((int)_id - (int)ID::GA_XI + 4);
    } else if (_id < ID::MZ_MPD_DC_ADC) {
        dval = ad5592_u59.dval_adc((int)_id - (int)ID::ITEC + 3);     
    } else {
        utils::imc::IMC_AIN ain((int)_id - (int)ID::MZ_MPD_DC_ADC);
        float aval;
        ain.val(aval, dval);
    }
#elif defined(MCU_ABC)
    if (_id < ID::ID_MAX) {
        dval = mcu_adc.dval((int)_id);
    } 
#endif
    return dval;
}

static float C_AOUT_UP[AOUT::ID::ID_MAX][2] = { // C_AOUT_UP : read aval by dac
#if defined(MCU_MAIN)    
        //  MCU_Main VDAC
        {0.0f, 3.0f},   // TX_VOA_DAC,     //DAC0  TX VOA control, Vtx_voa = Vdac * 3
        {5.03f, -1.0f}, // DRV_4V_DAC,     //DAC1  4V_DRV Control, 4V_DRV = 5.03 -Vdac
        {0.0f, 1.0f},   // TEC_DAC,        //DAC4  TEC control, VTEC= Vdac

        // // AD5592-U28
        {0.0f, 1.0f},   // OA_XI,      // I/O0 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},   // OA_XQ,      // I/O1 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},   // OA_YI,      // I/O2 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},   // OA_YQ,      // I/O3 Output Amplitude Adjustment voltage, V = Vdac

        // // AD5592-U59, 2 pins out
        {0.0f, 0.3033f},   // SOA_DAC,    // I/O6, SOA  current control, I =  0.3033*Vdac
        {0.0f, 2.0f},   // RX_VOA_DAC, // I/O7, RX_VOA control, V = 2*Vdac

        // // AD5272
        {0.0f, 1.0f},// TRACE_R,
#endif
        // // MCU_ABC VDAC
        {0.0f, 1.0f},       // RX_LOS_TH_DAC,  //DAC1  //RX_LOS_TH control, V = Vdac
        {0.0f, 6.17f},      // MOD_VBX_DAC,    //DAC3/P4.0 //modulator bias voltage, V = 6.17* Vdac
        {0.0f, 6.17f},      // MOD_VBY_DAC,    //DAC4      //modulator bias voltage, V = 6.17* Vdac
        {0.0f, 0.033167f},  // PH_XI_AC_DAC,   //DAC5/P4.4 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {0.0f, 0.033167f},  // PH_XQ_AC_DAC,   //DAC6/P4.1 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {0.0f, 0.033167f},  // PH_YI_AC_DAC,   //DAC7/P4.2 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {0.0f, 0.033167f},  // PH_YQ_AC_DAC,   //DAC8/P5.0 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {0.0f, 0.033167f},  // PH_XP_AC_DAC,   //DAC9/P5.1 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {0.0f, 0.033167f},  // PH_YP_AC_DAC,   //DAC10/P5.2 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        {3.3f, -2.249f},    //SOA_PW_DAC,      //DAC11/P5.3, //V_SOA_PW = 3.3V - 2.249*VDAC

        // // AD5668, 
        {0.0f, 1.991f}, // PH_XI_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 1.991f}, // PH_XQ_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 1.991f}, // PH_XP_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 1.991f}, // PH_YI_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 1.991f}, // PH_YQ_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 1.991f}, // PH_YP_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        {0.0f, 6.17f},  // EQ_XP_DAC,  //modulator equalization control voltage, V = 6.17*Vdac
        {0.0f, 6.17f},  // EQ_YP_DAC,  //modulator equalization control voltage, V = 6.17*Vdac

        // // AD5274
        {0.0f, 1.0f},// ABC_VGA_R,
};

static float C_AOUT_DN[AOUT::ID::ID_MAX][2] = {         //C_AOUT_DN : set dac by aval
#if defined(MCU_MAIN) 
        // MCU_Main VDAC
        {0.0f, 1.0f / 3.0f},// TX_VOA_DAC,     //DAC0  TX VOA control, Vtx_voa = Vdac * 3
        {5.03f, -1.0f},// DRV_4V_DAC,     //DAC1  4V_DRV Control, 4V_DRV = 5.03 -Vdac
        {0.0f, 1.0f},// TEC_DAC,        //DAC4  TEC control, VTEC= Vdac

        // // AD5592-U28
        {0.0f, 1.0f},// OA_XI,      // I/O0 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},// OA_XQ,      // I/O1 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},// OA_YI,      // I/O2 Output Amplitude Adjustment voltage, V = Vdac
        {0.0f, 1.0f},// OA_YQ,      // I/O3 Output Amplitude Adjustment voltage, V = Vdac

        // // AD5592-U59, 2 pins out
        {0.0f, 3.297f},// SOA_DAC,    // I/O6, SOA  current control, I =  0.3033*Vdac, Vdac = I*3.297
        {0.0f, 1.0f / 2.0f},// RX_VOA_DAC, // I/O7, RX_VOA control, V = 2*Vdac

        // // AD5272
        {0.0f, 1.0f},// TRACE_R,
#endif
        // // MCU_ABC VDAC
        {0.0f, 1.0f},// RX_LOS_TH_DAC,  //DAC1  //RX_LOS_TH control, V = Vdac
        {0.0f, 1.0f / 6.17f},// MOD_VBX_DAC,    //DAC3/P4.0 //modulator bias voltage, V = 6.17* Vdac
        {0.0f, 1.0f / 6.17f},// MOD_VBY_DAC,    //DAC4      //modulator bias voltage, V = 6.17* Vdac
        {0.0f, 1.0f / 0.033167f},// PH_XI_AC_DAC,   //DAC5/P4.4 //modulator dither AC signal, V =  Vdac/3
        {0.0f, 1.0f / 0.033167f},// PH_XQ_AC_DAC,   //DAC6/P4.1 //modulator dither AC signal, V =  Vdac/3
        {0.0f, 1.0f / 0.033167f},// PH_YI_AC_DAC,   //DAC7/P4.2 //modulator dither AC signal, V =  Vdac/3
        {0.0f, 1.0f / 0.033167f},// PH_YQ_AC_DAC,   //DAC8/P5.0 //modulator dither AC signal, V =  Vdac/3
        {0.0f, 1.0f / 0.033167f},// PH_XP_AC_DAC,   //DAC9/P5.1 //modulator dither AC signal, V =  Vdac/3
        {0.0f, 1.0f / 0.033167f},// PH_YP_AC_DAC,   //DAC10/P5.2    //modulator dither AC signal, V =  Vdac/3
        {3.3f/2.249f, -1.0f/2.249f},    //SOA_PW_DAC,      //DAC11/P5.3, //V_SOA_PW = 3.3V - 2.249*VDAC
        // // AD5668, 
        {0.0f, 1.0f / 1.991f},// PH_XI_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 1.991f},// PH_XQ_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 1.991f},// PH_XP_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 1.991f},// PH_YI_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 1.991f},// PH_YQ_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 1.991f},// PH_YP_DAC,  //modulator bias voltage control(DC), V = 1.991*Vdc +/- 0.01658*Vac.
        {0.0f, 1.0f / 6.17f},// EQ_XP_DAC,  //modulator equalization control voltage, V = 6.17*Vdac
        {0.0f, 1.0f / 6.17f},// EQ_YP_DAC,  //modulator equalization control voltage, V = 6.17*Vdac

        // // AD5274
        {0.0f, 1.0f},// ABC_VGA_R,
};

float AOUT::aval_raw(void) {
    float aval = 0.0f;
#if defined(MCU_MAIN) 
    if (_id < ID::OA_XI) {
        aval = mcu_vdac.aval((int)_id);
    } else if (_id < ID::SOA_DAC) {
        aval = ad5592_u28.aval_dac((int)_id - (int)ID::OA_XI);
    } else if (_id < ID::TRACE_R) {
        aval = ad5592_u59.aval_dac((int)_id - (int)ID::SOA_DAC + 6);
    } else if (_id < ID::RX_LOS_TH_DAC) {
        // aval = ad5272.aval_dac((int)_id - (int)ID::TRACE_R);
        aval = ad5272.aval();
    } else {
        utils::imc::IMC_AOUT aout((int)_id - (int)ID::RX_LOS_TH_DAC);
        uint16_t dval;
        // aout.val(aval, dval);
        aout.vals(dval, aval);
    }
#elif defined(MCU_ABC)
    if (_id < ID::PH_XI_DAC) {
        aval = mcu_vdac.aval((int)_id);
    } else if (_id < ID::ABC_VGA_R) {
        aval = ad5668.aval((int)_id - (int)ID::PH_XI_DAC);
    } else {
        aval = ad5274.aval();
    }
#endif
    return aval;
}

float AOUT::aval(void) {
    float aval = aval_raw();
    return C_AOUT_UP[(int)_id][0] + C_AOUT_UP[(int)_id][1] * aval;
}
void AOUT::aval_raw(float aval_raw) {
#if defined(MCU_MAIN) 
    if (_id < ID::OA_XI) {
        mcu_vdac.aval((int)_id, aval_raw);
    } else if (_id < ID::SOA_DAC) {
        ad5592_u28.aval_dac((int)_id - (int)ID::OA_XI, aval_raw);
    } else if (_id < ID::TRACE_R) {
        ad5592_u59.aval_dac((int)_id - (int)ID::SOA_DAC + 6, aval_raw);
    } else if (_id < ID::RX_LOS_TH_DAC) {
        // ad5272.aval((int)_id - (int)ID::TRACE_R, aval);
        ad5272.aval(aval_raw);
    } else {
        utils::imc::IMC_AOUT aout((int)_id - (int)ID::RX_LOS_TH_DAC);
        aout.aval(aval_raw);
    }
#elif defined(MCU_ABC)
    if (_id < ID::PH_XI_DAC) {
        mcu_vdac.aval((int)_id, aval_raw);
    } else if (_id < ID::ABC_VGA_R) {
        ad5668.aval((int)_id - (int)ID::PH_XI_DAC,aval_raw);
        if(_id < EQ_XP_DAC) {
            abc_mzms[utils::abc::DCCH2PH_5668[(int)_id - (int)ID::PH_XI_DAC]].last_y(aval_raw *1.991f);
        }

    } else {
        ad5274.aval(aval_raw);
    }
#endif
}

void AOUT::aval(float aval) {
#if defined(MCU_MAIN)
    if (_id == SOA_DAC && aval >= 0.6f) {   // SOA_MAX = 0.6f
        aval = 0.6f;
    }
#endif
    if (_id == SOA_PW_DAC && aval >= 3.3f) {   // SOA_PW_DAC_MAX = 3.3f
        aval = 3.3f;
    }
    float aval_raw_value = C_AOUT_DN[(int)_id][0] + C_AOUT_DN[(int)_id][1] * aval;
    aval_raw(aval_raw_value);
}

void AOUT::vals_raw(uint16_t &r_dval_raw, float &r_aval_raw) {
    float aval = 0.0f;
    uint16_t dval;
#if defined(MCU_MAIN) 
    if (_id < ID::OA_XI) {
        aval = mcu_vdac.aval((int)_id);
        dval = mcu_vdac.dval((int)_id);
    } else if (_id < ID::SOA_DAC) {
        aval = ad5592_u28.aval_dac((int)_id - (int)ID::OA_XI);
        dval = ad5592_u28.dval_dac((int)_id - (int)ID::OA_XI);
    } else if (_id < ID::TRACE_R) {
        aval = ad5592_u59.aval_dac((int)_id - (int)ID::SOA_DAC + 6);
        dval = ad5592_u59.dval_dac((int)_id - (int)ID::SOA_DAC + 6);
    } else if (_id < ID::RX_LOS_TH_DAC) {
        // aval = ad5272.aval_dac((int)_id - (int)ID::TRACE_R);
        // dval = ad5272.dval_callback((int)_id - (int)ID::TRACE_R);
        aval = ad5272.aval();
        dval = ad5272.dval();
    } else {
        utils::imc::IMC_AOUT aout((int)_id - (int)ID::RX_LOS_TH_DAC);
        // aout.val(aval, dval);
        aout.vals(dval, aval);
    }
#elif defined(MCU_ABC)
    if (_id < ID::PH_XI_DAC) {
        aval = mcu_vdac.aval((int)_id);
        dval = mcu_vdac.dval((int)_id);
    } else if (_id < ID::ABC_VGA_R) {
        aval = ad5668.aval((int)_id - (int)ID::PH_XI_DAC);
        dval = ad5668.dval((int)_id - (int)ID::PH_XI_DAC);
    } else {
        aval = ad5274.aval();
        dval = ad5274.dval();
    }
#endif
    // aval = C_AOUT_UP[(int)_id][0] + C_AOUT_UP[(int)_id][1] * aval;
    r_aval_raw = aval;
    r_dval_raw = dval;
}

void AOUT::vals(uint16_t &r_dval, float &r_aval) {
    float aval = 0.0f;
    uint16_t dval;
    vals_raw(dval, aval);
    r_aval = C_AOUT_UP[(int)_id][0] + C_AOUT_UP[(int)_id][1] * aval;
    r_dval = dval;
}

uint16_t AOUT::dval(void) {
    uint16_t dval;
#if defined(MCU_MAIN) 
    if (_id < ID::OA_XI) {
        dval = mcu_vdac.dval((int)_id);
    } else if (_id < ID::SOA_DAC) {
        dval = ad5592_u28.dval_dac((int)_id - (int)ID::OA_XI);
    } else if (_id < ID::TRACE_R) {
        dval = ad5592_u59.dval_dac((int)_id - (int)ID::SOA_DAC + 6);
    } else if (_id < ID::RX_LOS_TH_DAC) {
        // dval = ad5272.dval_callback((int)_id - (int)ID::TRACE_R);
        dval = ad5272.dval();
    } else {
        utils::imc::IMC_AOUT aout((int)_id - (int)ID::RX_LOS_TH_DAC);
        float aval;
        // uint16_t dval;
        // aout.val(aval, dval);
        aout.vals(dval, aval);
    }
#elif defined(MCU_ABC)
    if (_id < ID::PH_XI_DAC) {
        dval = mcu_vdac.dval((int)_id);
    } else if (_id < ID::ABC_VGA_R) {
        dval = ad5668.dval((int)_id - (int)ID::PH_XI_DAC);
    } else {
        dval = ad5274.dval();
    }
#endif
    return dval;
}

void AOUT::dval(uint16_t dval) {

#if defined(MCU_MAIN)
    uint16_t dval_soa_max = (uint16_t)((float)0xFFF * 0.6f / 2.5f); //SOA_MAX = 0.6f
    if (_id == SOA_DAC && dval >= dval_soa_max) {  
        dval = dval_soa_max;
    }
    if (_id < ID::OA_XI) {
        mcu_vdac.dval((int)_id, dval);
    } else if (_id < ID::SOA_DAC) {
        ad5592_u28.dval_dac((int)_id - (int)ID::OA_XI, dval);
    } else if (_id < ID::TRACE_R) {
        ad5592_u59.dval_dac((int)_id - (int)ID::SOA_DAC + 6, dval);
    } else if (_id < ID::RX_LOS_TH_DAC) {
        // ad5272.dval((int)_id - (int)ID::TRACE_R, dval);
        ad5272.dval(dval);
    } else {
        utils::imc::IMC_AOUT aout((int)_id - (int)ID::RX_LOS_TH_DAC);
        aout.dval(dval);
    }
#elif defined(MCU_ABC)
    if (_id < ID::PH_XI_DAC) {
        mcu_vdac.dval((int)_id, dval);
    } else if (_id < ID::ABC_VGA_R) {
        ad5668.dval((int)_id - (int)ID::PH_XI_DAC,dval);
    } else {
        ad5274.dval(dval);
    }
#endif
}

} // namespace vio
} // namespace app
