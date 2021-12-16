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

#pragma once

#include <AdcLib.h>
#include <DioLib.h>
#include <DmaLib.h>
#include <stdint.h>

//ADC Channel numbers
#define	AIN0		0
#define	AIN1		1
#define	AIN2		2
#define	AIN3		3
#define	AIN4		4
#define	AIN5		5
#define	AIN6		6
#define	AIN7		7
#define	AIN8		8
#define	AIN9		9
#define	AIN10		0xa
#define	AIN11		0xb
#define	AIN12		0xc
#define	AIN13		0xd
#define	AIN14		0xe
#define	AIN15		0xf
#define	AIN20		20
#define	AIN21		21
#define	AIN22		22
#define	AIN23		23
//ADC sequencer Channel numbers
#define	AIN0_Seq		0x1
#define	AIN1_Seq		0x2
#define	AIN2_Seq		0x4
#define	AIN3_Seq		0x8
#define	AIN4_Seq		0x10
#define	AIN5_Seq		0x20
#define	AIN6_Seq		0x40
#define	AIN7_Seq		0x80
#define	AIN8_Seq		0x100
#define	AIN9_Seq		0x200
#define	AIN10_Seq       0x400
#define	AIN11_Seq	    0x800
#define	AIN12_Seq	    0x1000
#define	AIN13_Seq	    0x2000
#define	AIN14_Seq	    0x4000
#define	AIN15_Seq	    0x8000
#define	AIN20_Seq		(1 << 20)
#define	AIN21_Seq		(1 << 21)
#define	AIN22_Seq		(1 << 22)
#define	AIN23_Seq		(1 << 23)

namespace mcu {
namespace adc {


#if defined(MCU_MAIN)

enum class ID : uint8_t {
    TX_MPD_DC_ADC,          // AIN0     TX optical power, Vadc = (0.375* log10 (PD Current/1uA) + 2.5 ) * 12/(3.3+12)
    TX_MPD_AC_ADC,          // AIN1     TX optical AC amplitude, Vadc = 20*Vac/(2*1.414)
    DRV_4V_ADC,             // AIN2     Vadc=4V_DRV/3
    ICR_3V3_ADC,            // AIN3     Vadc = 3V3_ICR/2
    SOA_CURR_ADC,           // AIN5     SOA current monitor positive, Vadc1, I = Vadc/1.5
    SOA_VOL_ADC,            // AIN6	    SOA_Vadc = Vsoa/2
    HW_VER_ADC,             // AIN7     HW_VER monitor, 000= 0V~0.2V
    RX_MPD_ADC,             // AIN8     Rx optical power, Vadc = (0.375* log10 (PD Current/1uA) + 2.5 ) * 10/(4.75+10)
    PI_XI,                  // AIN9     TIA output peak indicator for XI
    PI_YI,                  // AIN10    TIA output peak indicator for YI
    PI_XQ,                  // AIN11    TIA output peak indicator for XQ
    PI_YQ,                  // AIN12    TIA output peak indicator for YQ
    CASE_THM_ADC,           // AIN13    Case temperature monitor
    PCB_TEMP_ADC,           // AIN14    PCB temperature monitor
    MOD_THERM_ADC,          // AIN15    CDM TEC RTD ADC
    MCU1INTERNAL_TEMP_SNS,  // AIN20    Temperature Sensor Channel Data
    MCU1INTERNAL_AVDD,      // AIN21    AVDD/2 Channel Data.
    MCU1INTERNAL_IOVDD0,    // AIN22    IOVDD0/2 Channel Data
    MCU1INTERNAL_IOVDD1,    // AIN23    IOVDD1 Channel Data
    ID_MAX
};

#elif defined(MCU_ABC)

enum class ID : uint8_t {
    MZ_MPD_DC_ADC,          // AIN0     TX Optical PWR detection from  MZM, Vadc = I*20k
    DSP_VDD18_ADC,          // AIN1     DSP VDD18 power monitor, Vadc = V
    MZ_MPD_AC_ADC,          // AIN2     ABC AC IN, Vadc=20K*Iin*51*(Rset/1K+1)
    DSP_VDDM_ADC,           // AIN3     DSP VDDM power monitor, Vadc = V
    MCU_3V3_ADC,            // AIN4     3V3_MCU power monitor, Vadc = V/2
    PWR_15V_ADC,            // AIN5     15V power monitor, Vadc = V/11
    DSP_VDD_ADC,            // AIN6     DSP VDD power monitor, Vadc = V
    PVIN_TEC_ADC,           // AIN7     3V3_TEC voltage monitor, Vadc = V/2
    DSP_VDDA12_ADC,         // AIN8     DSP VDDA12 power monitor, Vadc = V
    DRV_3V3_ADC,            // AIN9     DRV_3V3 power monitor, Vadc = V/2
    N2V5_ADC,               // AIN10    N2V5 power monitor, Vadc=(25 + V)/11
    SOA_PW_ADC,             // AIN11,   Vadc= Vsoa_pw/3
    DSP_VDDA_ADC,           // AIN12    DSP VDDA power monitor, Vadc = V
    RX_5V_ADC,              // AIN13    5V_RX power monitor, Vadc=V/3
    TX_5V_ADC,              // AIN14    5V_TX power monitor, Vadc=V/3
    REF_A_3V_ADC,           // AIN15    REF_A_3V_ADC
    MCU2INTERNAL_TEMP_SNS,  // AIN20    Temperature Sensor Channel Data
    MCU2INTERNAL_AVDD,      // AIN21    AVDD/2 Channel Data
    MCU2INTERNAL_IOVDD0,    // AIN22    IOVDD0/2 Channel Data
    MCU2INTERNAL_IOVDD1,    // AIN23    IOVDD1 Channel Data
    ID_MAX
};

#else
#warning "only support MCU_MAIN and MCU_ABC"
#endif

#define ADC_SAMPLE_AVERAGE      1

#define ADC_SINGLE_MODE         0 
#define ADC_SEQUENCE_MODE       1

#if ADC_SAMPLE_AVERAGE
#if defined(MCU_MAIN)
static constexpr int SAMPLE_COUNT = 8;
#elif defined(MCU_ABC)
static constexpr int SAMPLE_COUNT = 8;
#endif
#endif

class ADC_Sequencer {
  public:
    ADC_Sequencer();
    ~ADC_Sequencer() = default;
    static constexpr uint16_t FULLSCALE = 0xFFFF; // 65535

    uint16_t dval(int id, bool wait = false);

    void sequence_isr(void);
    
    float aval(int id) {
        #if defined(MCU_MAIN)
        if(id == (int)ID::MCU1INTERNAL_TEMP_SNS) {
            float v = 1.0f * dval(id) / 6.01f -273.15f;
            return v;   
        }
        #elif defined(MCU_ABC)
        if(id == (int)ID::MCU2INTERNAL_TEMP_SNS) {
            float v = 1.0f * dval(id) / 6.01f -273.15f;
            return v;   
        }
        #endif
        float v = 1.0f * dval(id) / FULLSCALE * 2.5f;
        return v;
    }

    float dvalToAval(uint16_t dValue) {
        float v = 1.0f * dValue / FULLSCALE * 2.5f;
        return v;
    }

    #if defined(MCU_MAIN)
    void siop_rxLosCheck();
    void handle_rx_los(); 
    // #elif defined(MCU_ABC)
    // bool ADC_sequence = true;
    // bool ADC_single = false;
    #endif
    bool ADC_sequence = true;
    bool ADC_single = false;
    #if defined(MCU_ABC)
    void adc_mode_switch(uint8_t mode); // 0:single 1:sequence 
    #endif
    private:
    #if ADC_SAMPLE_AVERAGE
        uint16_t _AdcBuff[(int)ID::ID_MAX][SAMPLE_COUNT] = {0};
        uint8_t _sample_index[(int)ID::ID_MAX] = {0};
    #else
        uint16_t _AdcBuff[(int)ID::ID_MAX];
    #endif
};

} // namespace adc
} // namespace mcu

extern mcu::adc::ADC_Sequencer mcu_adc;
