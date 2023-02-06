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

#include "mcu_adc.h"
#ifdef MCU_ABC
#include "util_abc.h"
#include "util_clock.h"
#elif defined(MCU_MAIN)

#include "app_ddm.h"
#include "app_msa.h"
#include "app_vio.h"
#include "util_debug.h"
#include "util_fsm.h"
#endif

#include <math.h>
// #include "util_debug.h"


static bool sequencer_in_progress = false;

namespace mcu {
namespace adc {
ADC_SETUP_t gAdcSetup =
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 0, //no DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  //edge trigger if ADC conversion triggered by GPIO
   .timerTrigConv = 0,  //ADC conversion not triggered by timer event
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
#if defined(MCU_ABC)
   .cnvFreqHighDiv = 64, //16,   //conversion frequency = ADC clock Freq/cnvFreqHighDiv = 32MHz/cnvFreqHighDiv. ADC Sampling frequency for Channel AIN0 to Channel AIN15
#elif defined(MCU_MAIN)
    .cnvFreqHighDiv = 16, //16,   //conversion frequency = ADC clock Freq/cnvFreqHighDiv = 32MHz/cnvFreqHighDiv. ADC Sampling frequency for Channel AIN0 to Channel AIN15
#endif
   .cnvFreqLowDiv = 80,     //conversion frequency = ADC clock Freq/cnvFreqLowDiv = 32 MHz/ADCCNVCSLOW. Internal Channels and PGA/TIA Channels
   .bypassPChanPreBuf = 0, //bypass P channel precharge buffer
   .bypassNChanPreBuf = 0, //bypass N channel precharge buffer
//------------ sequence ---------
   .seqInterval = 150,  //repeat sequence, ADCSEQC set to 255 later
   .seqEn = 0,       //enable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 0, //Enable ADC conversion interrupt
   .seqIntEn = 0, //Enable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};

/////only for ABC MCU 
ADC_SETUP_t gDmaAdcSetup = 
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 1, //DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode  
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  
   .timerTrigConv = 1,  //ADC conversion triggered by timer event 
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
   .cnvFreqHighDiv = 64,   //conversion frequency = ADC clock(32M)
   .cnvFreqLowDiv = 400,     //conversion frequency = ADC clock(32M)
   .bypassPChanPreBuf = 0, //P channel precharge buffer
   .bypassNChanPreBuf = 0, //N channel precharge buffer
//------------ sequnce ---------
   .seqInterval = 255,  //run sequence once, single-sequence mode 
   .seqEn = 0,       //enable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 0, //disable ADC conversion interrupt
   .seqIntEn = 0, //disable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};

static int ADC_CHANNEL[] = {
#if defined(MCU_MAIN)
    AIN0,
    AIN1,
    AIN2,
    AIN3,
    AIN5,
    AIN6,
    AIN7,
    AIN8,
    AIN9,
    AIN10,
    AIN11,
    AIN12,
    AIN13,
    AIN14,
    AIN15,
    AIN20,
    AIN21,
    AIN22,
    AIN23
#elif defined(MCU_ABC)
    AIN0,
    AIN1,
    AIN2,
    AIN3,
    AIN4,
    AIN5,
    AIN6,
    AIN7,
    AIN8,
    AIN9,
    AIN10,
    AIN11,
    AIN12,
    AIN13,
    AIN14,   
    AIN15, 
    AIN20,
    AIN21,
    AIN22,
    AIN23

#endif
};


ADC_Sequencer::ADC_Sequencer() {
    AdcSetup(&gAdcSetup);
#if defined(MCU_MAIN)
    pADI_ADC->ADCSEQCH = AIN0_Seq | AIN1_Seq | AIN2_Seq | AIN3_Seq | AIN5_Seq | AIN6_Seq | AIN7_Seq | AIN8_Seq | 
                         AIN9_Seq | AIN10_Seq | AIN11_Seq | AIN12_Seq | AIN13_Seq | AIN14_Seq | AIN15_Seq | 
                         AIN20_Seq | AIN21_Seq | AIN22_Seq | AIN23_Seq;
    pADI_ADC->ADCSEQC =  255;//sequencer no auto repeat,single-sequence mode 

    pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));
    
    NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt

    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
#elif defined(MCU_ABC)
//    pADI_ADC->ADCSEQ &= 0xFFFE;//clear bit0, disable sequencer
    pADI_ADC->ADCSEQCH = AIN0_Seq | AIN1_Seq | AIN2_Seq | AIN3_Seq | AIN4_Seq | AIN5_Seq | AIN6_Seq | AIN7_Seq |
                         AIN8_Seq | AIN9_Seq | AIN10_Seq | AIN11_Seq | AIN12_Seq | AIN13_Seq | AIN14_Seq | AIN15_Seq | 
                         AIN20_Seq | AIN21_Seq | AIN22_Seq | AIN23_Seq;
    
    pADI_ADC->ADCSEQC =  255;//sequencer no auto repeat, single-sequence mode 

    pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));
    
    NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt

    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
#endif
    // NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
    #if HAS_MODULE_HITLESS
    if(a_cfp2::hitless_flag) {
        return;
    }
    #endif
    ADC_sequence = true;
    ADC_single = false;
    #if ADC_SAMPLE_AVERAGE
    _AdcBuff[(int)ID::ID_MAX][SAMPLE_COUNT] = {0};
    _sample_index[(int)ID::ID_MAX] = {0};
    #else
    uint16_t _AdcBuff[(int)ID::ID_MAX] = {0};
    #endif
}

uint16_t ADC_Sequencer::dval(int id, bool wait) {

    uint32_t * adcResStart = (uint32_t *)ADI_ADC_BASE;
    uint32_t val = 0;

    if (wait) {     //wait to get new ADCDAT value
        val = adcResStart[ADC_CHANNEL[id]];
        while(!(val & (1 << 2))){//ready flag
            val = adcResStart[ADC_CHANNEL[id]];
        }
    }
    else{   //Sequence buff
        #if ADC_SAMPLE_AVERAGE
            uint32_t sum = 0;
            for (int i = 0; i < SAMPLE_COUNT; i++) {        
                sum += _AdcBuff[id][i];    
            }    
            return (uint16_t)(sum / SAMPLE_COUNT);
        #else
            return _AdcBuff[id];
        #endif
    }
    uint16_t res = 0;
    res = (val >> 4) & 0xffff;
    return res;

    
}

#if TIMING_DEBUG
static uint64_t last_ticks = sys_hrc.current();
static uint64_t ticks_used_period;
static uint64_t ticks_used_isr;
#endif
// adc total period measured as 58-60us(291-300 ticks); 78us(after adding rxpower_calib)
// Main MCU adc_sequence period calc as 15 * 1/(32M/16) + 4 *1/(32M/80) = 17.5us
// sequence_isr() used 18us(90ticks); 36us(after adding rxpower_calib)
void ADC_Sequencer::sequence_isr(void)
{
    #if TIMING_DEBUG
    uint64_t ticks_start = sys_hrc.current();
    #endif
    uint32_t status = pADI_ADC->ADCIRQSTAT;

    if(status & (1<<BITP_ADC_ADCIRQSTAT_SEQIRQSTAT)){
        if( !(pADI_ADC->ADCSEQS & (1<<BITP_ADC_ADCSEQS_SEQSTAT))){ // sequence idle
            // pADI_GPIO3->CLR = (uint8_t)PIN4; // for time test
            uint32_t * adcResStart = (uint32_t *)ADI_ADC_BASE;
            uint32_t val;

            for(int id = 0; id < (int)ID::ID_MAX; id++) {
                val = adcResStart[ADC_CHANNEL[id]];

                if( val & (1 << 2) ){   //ready flag
                    #if ADC_SAMPLE_AVERAGE
                        _sample_index[id]++;
                        _AdcBuff[id][_sample_index[id] % SAMPLE_COUNT] = (val >> 4) & FULLSCALE;
                        // _sample_index[id]++;
                    #else
                        _AdcBuff[id] = (val >> 4) & FULLSCALE;
                    #endif
                }
                // else{
                //     val = 0;
                // }                             
            }

            #if defined(MCU_MAIN)
                #if TIMING_DEBUG
                ticks_used_period = sys_hrc.current() - last_ticks;
                last_ticks = sys_hrc.current();                 //adc period measured as 291-300 ticks, 58-60us, adc_sequence period calc as 15 * 1/(32M/16) + 4 *1/(32M/80) = 17.5us,
                #endif
                siop_rxLosCheck();
                pADI_ADC->ADCSEQ |= (1<<BITP_ADC_ADCSEQ_SEQEN); 
            #elif defined(MCU_ABC)
                if (ADC_sequence){
                    pADI_ADC->ADCSEQ |= (1<<BITP_ADC_ADCSEQ_SEQEN);
                    ADC_single = false;

                }else{
                    ADC_single = true;
                } 
            #endif
                         
        }               
    } else { //added by xianqing, sometimes ADCIRQSTAT = 0 when using JTAG debug 
        #if defined(MCU_MAIN)
            // siop_rxLosCheck();
            pADI_ADC->ADCSEQ |= (1<<BITP_ADC_ADCSEQ_SEQEN); 
        #elif defined(MCU_ABC)
            if (ADC_sequence){
                pADI_ADC->ADCSEQ |= (1<<BITP_ADC_ADCSEQ_SEQEN);
                ADC_single = false;

            }else{
                ADC_single = true;
            } 
        #endif        
    }
    // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
    // pADI_ADC->ADCSEQ |= (1<<BITP_ADC_ADCSEQ_SEQEN);
    #if TIMING_DEBUG
    ticks_used_isr = sys_hrc.current() - ticks_start; // 90ticks, 18us
    #endif

}
#if defined(MCU_ABC)
// 0:sequence -> single,  1:single/dma -> sequence
void ADC_Sequencer::adc_mode_switch(uint8_t mode) { 
    if(ADC_SEQUENCE_MODE == mode){ //single/dma -> sequence
        AdcSetup(&gAdcSetup);

    //    pADI_ADC->ADCSEQ &= 0xFFFE;//clear bit0, disable sequencer
        pADI_ADC->ADCSEQCH = AIN0_Seq | AIN1_Seq | AIN2_Seq | AIN3_Seq | AIN4_Seq | AIN5_Seq | AIN6_Seq | AIN7_Seq |
                            AIN8_Seq | AIN9_Seq | AIN10_Seq | AIN11_Seq | AIN12_Seq | AIN13_Seq | AIN14_Seq | AIN15_Seq | 
                            AIN20_Seq | AIN21_Seq | AIN22_Seq | AIN23_Seq;
        
        pADI_ADC->ADCSEQC =  255;//sequencer no auto repeat

        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);

        pADI_ADC->ADCSEQ |= ((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN));             
        NVIC_EnableIRQ(SEQ_IRQn);//enable sequence interrupt
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
  
        ADC_sequence = true;
        ADC_single = false;

     }
    else if (ADC_SINGLE_MODE == mode) // sequence -> single 
    {
        // disable ADC sequence sample
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);
        NVIC_DisableIRQ(SEQ_IRQn);//disable sequence interrupt
        pADI_ADC->ADCSEQ &= ~(((1 << BITP_ADC_ADCSEQ_SEQEN)|(1 << BITP_ADC_ADCSEQ_SEQIRQEN))); 

        // enable signal channel sample
        AdcPinSingleExt(SING_END_CHAN_REFN_AIN2);
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_CONT);//ADC continous conversion
        
    }
}
#endif

#if defined(MCU_MAIN)
// uint8_t has_rx_los = 0;
uint16_t rxLosAssertAdc, rxLosDeassertAdc;
uint16_t rxLosAin;
int rxLos_id;
float rxLosSop;

void ADC_Sequencer::handle_rx_los() {
    //get has_rx_lof_los
    uint8_t los_lof_mode = app::msa::MSA::internal_read_sub(0x900A, app::msa::MSA::REG_TYPE::VENDOR_PRIVATE) &0b1;
    if (los_lof_mode == 0) {
        sys_ddm.has_rx_lof_los = sys_ddm.has_rx_los;
    } else {
        sys_ddm.has_rx_lof_los = (sys_ddm.has_rx_los || sys_ddm.has_rx_lof)? 1: 0;
    }
    //refresh pin.state
    // app::vio::DIO rx_los_pin(app::vio::DIO::ID::RX_LOS);
    // rx_los_pin.state(sys_ddm.has_rx_lof_los? app::vio::DIO::State::HIGH: app::vio::DIO::State::LOW);
    mcu::gpio::Pin rx_los_pin(mcu::gpio::ID::RX_LOS);
    rx_los_pin.state(sys_ddm.has_rx_lof_los? mcu::gpio::State::HIGH: mcu::gpio::State::LOW);
    #if 0
    if (sys_ddm.has_rx_lof_los_last != sys_ddm.has_rx_lof_los) {
        app::vio::DIO rx_los_pin(app::vio::DIO::ID::RX_LOS);
        if(sys_ddm.has_rx_lof_los) {
            rx_los_pin.state(app::vio::DIO::State::HIGH);
        } else {
            rx_los_pin.state(app::vio::DIO::State::LOW);
        }
    }
    sys_ddm.has_rx_lof_los_last = sys_ddm.has_rx_lof_los; //rx_los_pin.state() == app::vio::DIO::State::HIGH? 1: 0;
    #endif

    #if 0 //move to polling
    //refresh rx_los register
    if(sys_ddm.has_rx_los_last != sys_ddm.has_rx_los) {
        if (sys_ddm.has_rx_los) {
            sys_msa.internal_bits_write(0xb01d, 1 << 5, 1 << 5);
            sys_msa.internal_bits_write(0xb1a0, 1 << 4, 1 << 4); // LANE RX_LOS
            sys_msa.internal_bits_write(0xb1d0, 1 << 4, 1 << 4); // LANE RX_LOS latch, 0 -> 1
        } else {
            sys_msa.internal_bits_write(0xb01d, 1 << 5, 0);
            sys_msa.internal_bits_write(0xb1a0, 1 << 4, 0); // LANE RX_LOS
        }
        sys_msa.internal_bits_write(0xb023, 1 << 5, 1 << 5); // Assert RX_LOS latch if 0->1 or 1->0
    }
    sys_ddm.has_rx_los_last = sys_ddm.has_rx_los;
    #endif
}

void ADC_Sequencer::siop_rxLosCheck(){
    if (sys_ddm.rxLosEn && task_fsm.is_txOffOrAbove()) {
        static bool initialized = false;
        if (!initialized) {
            if (sys_ddm.ddm_other_inram.rxLosSrc != 0 && sys_ddm.ddm_other_inram.rxLosSrc != 1) {
                return;
            }
            // rxLosAssertAdc = (sys_ddm.ddm_other_inram.rxLosAssert - sys_ddm.ddm_common_inram.rxB) / sys_ddm.ddm_common_inram.rxK;
            // rxLosDeassertAdc = (sys_ddm.ddm_other_inram.rxLosDeassert - sys_ddm.ddm_common_inram.rxB) / sys_ddm.ddm_common_inram.rxK;
            // rxLos_id = sys_ddm.ddm_other_inram.rxLosSrc == 0 ? (int)ID::RX_MPD_ADC: (int)ID::PI_XI;
            initialized = true;
        }

        // uint16_t value;
        static uint8_t rxLosAssertAdc_times = 0;
        static uint8_t rxLosDeassertAdc_times = 0;
        uint16_t rxLos_max_times = 3;
        // uint32_t * adcResStart = (uint32_t *)ADI_ADC_BASE;
        // value = (adcResStart[rxLosAin] >> 4) & FULLSCALE;
        // value  = (adcResStart[ADC_CHANNEL[rxLos_id]] >> 4) & FULLSCALE;
        // float value = (float)(sys_ddm.ddm_common_inram.rxK * (double)mcu_adc.dval(rxLos_id) + sys_ddm.ddm_common_inram.rxB);
        

        if (sys_ddm.ddm_other_inram.rxLosSrc == 0) {
            float rxpower = sys_ddm.getDDMRxPower(); 
            // float txpower = (float) (sys_ddm.ddm_common_inram.txK * (double)mcu_adc.dval((int)ID::TX_MPD_DC_ADC) + sys_ddm.ddm_common_inram.txB);
            if (sys_ddm.has_rx_los && rxpower > sys_ddm.ddm_other_inram.rxLosDeassert) {
                rxLosDeassertAdc_times++;
                if (rxLosDeassertAdc_times >= rxLos_max_times) {
                    sys_ddm.has_rx_los = 0;
                    sys_msa.rxLosStaus = false;
                    // handle_rx_los();
                }
            } else if (!sys_ddm.has_rx_los && rxpower < sys_ddm.ddm_other_inram.rxLosAssert) {
                rxLosAssertAdc_times++;
                if (rxLosAssertAdc_times >= rxLos_max_times) {   //Timing = rxLosAssertAdc_times*SAMPLE_COUNT*period = 8 * 60us + 2*60 = 600us(max), min_time is 8/2 * 60us + 60 *2 = 360us(min)
                    sys_ddm.has_rx_los = 1;
                    sys_msa.rxLosStaus = true;
                    // utils::debug::write_log("rxLos power = %d *0.001dbm, tx= %d *0.001dbm ", (int)(rxpower*1000), (int)(txpower*1000));
                    // debug_printf("rxLos power = %f dbm\n", rxpower);
                    // handle_rx_los();
                }
            } else {
                rxLosAssertAdc_times = 0;
                rxLosDeassertAdc_times = 0;
            }
        } else {
            rxLosSop = sys_ddm.siopCalTotal(); // TODO, potential bug, cause mutex.acquire in ISR
            if (sys_ddm.has_rx_los && rxLosSop > sys_ddm.ddm_other_inram.rxLosDeassert) {
                rxLosDeassertAdc_times++;
                if (rxLosDeassertAdc_times >= 3) {
                    sys_ddm.has_rx_los = 0;
                    sys_msa.rxLosStaus = false;
                    // handle_rx_los();
                }
            } else if (!sys_ddm.has_rx_los && rxLosSop < sys_ddm.ddm_other_inram.rxLosAssert) {
                rxLosAssertAdc_times++;
                if (rxLosAssertAdc_times >= 3) {
                    sys_ddm.has_rx_los = 1;
                    sys_msa.rxLosStaus = true;
                    // handle_rx_los();
                }
            } else {
                rxLosAssertAdc_times = 0;
                rxLosDeassertAdc_times = 0;
            }
        }
        handle_rx_los();
    }
}

#endif
} // namespace adc
} // namespace mcu


extern "C" void Sequencer_Int_Handler(void){ mcu_adc.sequence_isr(); }
    


    
