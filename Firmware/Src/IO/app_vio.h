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
#pragma once

#include <stdint.h>


namespace app {
namespace vio {

class DIO {
  public:
    enum ID {
#if defined(MCU_MAIN)

         // MCU-MAIN GPIOs
        DSP_CS,             // P0.3
        RX_SSF_0_1,         // p1.2 1v8
        RX_SSF_2_3,         // p1.3 1v8
        CLK_SEC,            // P1.4 1v8
        DSP_GPIO0,          // P1.5 1v8    
        DSP_GPIO1,          // P1.6 1v8
        LINE_LOS,           // P1.7
        MCU_INT_MAIN,	      // P2.0
        MCU_INT2_MAIN,      // P2.2       
        PRG_CNTL2,          // P2.7    
        MCU1_SPI2_CS2,      // P3.3
        LOW_PWR_MAIN,       // P3.4
        RX_LOS,             // P3.7
        MCU1_SPI2_CS1,      // P4.0
        GLB_ALRM_N,         // P4.1
        BER_THD_ALRM,       // P4.2
        INNER_RST1,         // P4.3
        MCU1_SPI2_CS3,      // P4.4
        EN_PS,              // P4.5
        TX_DIS,             // P4.7
        EN_3V3_TEC,         // P5.0
        EN_3V3_DRV,         // P5.1
        EN_3V3_ICR,         // P5.2
        ITLA_OIF_RST_N,     // P5.3
        PRG_CNTL1,          // P5.4
        PRG_CNTL3,          // P5.5
        INNER_RST2,         // P5.6

        // ad5592_u59 external GPIOs
        PRG_ALRM1,  // channel 0
        PRG_ALRM2,  // channel 1
        PRG_ALRM3,  // channel 2
#endif
        // MCU-ABC GPIOs
        MCU2_SPI0_CS,       // P0.3
        DSP_RST_N,          // P1.0
        ITLA_DIS,           // P1.1    
        ITLA_OIF_MODSEL,    // P1.2          
        AD5272_RST_N,	      // P1.3
        ITLA_OIF_SRQ_N,     // P1.4
        EN_TEC,             // P1.5
        EN_SOA_PW,          // P1.6
        TRACE_BER_SEL,      // P1.7
        LOW_PWR_SLAVE,      // P2.0 
        MCU_INT2_SLAVE,     // P2.2
        AD5274_RST_N,       // P2.5
        MCU2_SPI2_CS,       // P2.7
        MCU_INT_SLAVE,      // P3.0
        EN_DSP_VDD18,       // P3.1
        EN_N4V,             // P3.2
        UMOD_SPI_RST,       // P3.3 
        EN_DSP_VDDA,        // P3.4
        EN_5V_RX,           // P3.5
        EN_5V_TX,           // P3.6
        EN_15V,             // P3.7
        EN_DSP_VDDA12,      // P4.3
        ICR_SD_N,           // P4.5
        MC_AGC_SEL,         // P4.7
        EN_DSP_VDDM,        // P5.4
        EN_DSP_VDD,         // P5.5
        EN_4V_DRV,          // P5.6
        ID_MAX
    };

    enum State { LOW,
                 HIGH };

    DIO(ID);
    ~DIO() = default;

    State state(void);
    void state(State);
    ID id() { return _id; }

  private:
    ID _id;
    State _state;
};


class AIN {
  public:
    enum ID {
#if defined(MCU_MAIN)
        // MCU_Main MCU ADC
        TX_MPD_DC_ADC,          // AIN0     TX optical power, Vadc = (0.375* log10 (PD Current/1uA) + 2.5 ) * 12/(3.3+12)
        TX_MPD_AC_ADC,          // AIN1     TX optical AC amplitude, Vadc = 20*Vac/(2*1.414)
        DRV_4V_ADC,             // AIN2     Vadc=4V_DRV/3
        ICR_3V3_ADC,            // AIN3     Vadc = 3V3_ICR/2
        SOA_CURR_ADC,           // AIN5     SOA current monitor , Vadc1, I = Vadc/1.5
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

        // AD5592-U28        
        GA_XI,      //I/O4  Gain Adjustment Voltage, Vadc = V
        GA_XQ,      //I/O5  Gain Adjustment Voltage, Vadc = V
        GA_YI,      //I/O6  Gain Adjustment Voltage, Vadc = V
        GA_YQ,      //I/O7  Gain Adjustment Voltage, Vadc = V

        // AD5592-U59, 6 pins in
        ITEC,       // I/O3 TEC current,
        VTEC,       // I/O4 TEC voltage,
        IN_3V3_ADC, // I/O5 3V3_IN voltage monitor, Vadc = V/2
#endif
        // MCU_ABC MCU ADC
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
        REF_A_3V_ADC,           // AIN15    3V reference
        MCU2INTERNAL_TEMP_SNS,  // AIN20    Temperature Sensor Channel Data
        MCU2INTERNAL_AVDD,      // AIN21    AVDD/2 Channel Data
        MCU2INTERNAL_IOVDD0,    // AIN22    IOVDD0/2 Channel Data
        MCU2INTERNAL_IOVDD1,    // AIN23    IOVDD1 Channel Data

        ID_MAX
    };

    AIN(ID id) : _id{id} {}

    float aval_raw(void);
    uint16_t dval_raw(void);

    float aval(void);
    uint16_t dval(void);

  private:
    ID _id;
};

class AOUT {
  public:
    enum ID {
#if defined(MCU_MAIN)
        // MCU_Main VDAC
        TX_VOA_DAC,     //DAC0  TX VOA control, Vtx_voa = Vdac * 3
        DRV_4V_DAC,     //DAC1  4V_DRV Control, 4V_DRV = 5.03 -Vdac
        TEC_DAC,        //DAC4  TEC control, VTEC= -5* (Vdac - 1.25)

        // AD5592-U28
        OA_XI,      // I/O0 Output Amplitude Adjustment voltage, V = Vdac
        OA_XQ,      // I/O1 Output Amplitude Adjustment voltage, V = Vdac
        OA_YI,      // I/O2 Output Amplitude Adjustment voltage, V = Vdac
        OA_YQ,      // I/O3 Output Amplitude Adjustment voltage, V = Vdac

        // AD5592-U59, 2 pins out
        SOA_DAC,    // I/O6, SOA  current control, I =  0.3033*Vdac
        RX_VOA_DAC, // I/O7, RX_VOA control, V = 2*Vdac

        // AD5272
        TRACE_R,
#endif
        // MCU_ABC VDAC
        RX_LOS_TH_DAC,  //DAC1      //RX_LOS_TH control, V = Vdac
        MOD_VBX_DAC,    //DAC3/P4.0 //modulator bias voltage, V = 6.17* Vdac
        MOD_VBY_DAC,    //DAC4      //modulator bias voltage, V = 6.17* Vdac
        PH_XI_AC_DAC,   //DAC5/P4.4 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        PH_XQ_AC_DAC,   //DAC6/P4.1 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        PH_YI_AC_DAC,   //DAC7/P4.2 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        PH_YQ_AC_DAC,   //DAC8/P5.0 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        PH_XP_AC_DAC,   //DAC9/P5.1 //modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        PH_YP_AC_DAC,   //DAC10/P5.2//modulator dither AC signal, AC: V= VAC/3*1/20.1*2=0.033167* VAC
        SOA_PW_DAC,     //DAC11/P5.3,    used to control the output voltage of SOA_PW.  Vout(0.6~3.3) = 3.3V - 2.249*VDAC(0~1.2)

        // AD5668, 
        PH_XI_DAC,  //VOUTA(0), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        PH_XQ_DAC,  //VOUTB(1), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        PH_XP_DAC,  //VOUTC(2), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        PH_YI_DAC,  //VOUTD(3), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        PH_YQ_DAC,  //VOUTE(4), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        PH_YP_DAC,  //VOUTF(5), modulator bias voltage control(DC), V = 1.991*Vdc(DC) +/- 0.01658*Vac(AC).
        EQ_XP_DAC,  //VOUTG(6), modulator equalization control voltage, V = 6.17*Vdac
        EQ_YP_DAC,  //VOUTA(7), modulator equalization control voltage, V = 6.17*Vdac

        // AD5274
        ABC_VGA_R,
        ID_MAX
    };

    AOUT(ID id) : _id{id} {}
    ~AOUT() = default;

    float aval_raw(void);
    void aval_raw(float);
    void vals_raw(uint16_t &, float &);

    float aval(void);
    void aval(float);
    uint16_t dval(void);
    void dval(uint16_t);
    void vals(uint16_t &, float &);

  private:
    ID _id;
};

} // namespace vio
} // namespace app
