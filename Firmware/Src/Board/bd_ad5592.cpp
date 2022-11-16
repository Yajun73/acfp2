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

#include "bd_ad5592.h"

#include "util_clock.h"
#include "prj_common.h"
/*
    // ad5592_u28
    OA_XI,      // I/O0     DAC
    OA_XQ,      // I/O1     DAC
    OA_YI,      // I/O2     DAC
    OA_YQ,      // I/O3     DAC

    GA_XI,      // I/O4     ADC
    GA_XQ,      // I/O5     ADC
    GA_YI,      // I/O6     ADC
    GA_YQ,      // I/O7     ADC

    // ad5592_u59 
    PRG_ALRM1,  // I/O0     GPO  
    PRG_ALRM2,  // I/O1     GPO
    PRG_ALRM3,  // I/O2     GPO
    
    ITEC,       // I/O3     ADC     TEC current,
    VTEC,       // I/O4     ADC     TEC voltage,
    IN_3V3_ADC, // I/O5     ADC     3V3_IN voltage monitor

    SOA_DAC,    // I/O6     DAC     SOA current control
    RX_VOA_DAC, // I/O7     DAC     RX_VOA control
*/
namespace bd {
namespace aio {

void AD5592::cmd_tx(uint16_t cmd) {
#if !HAS_5592
    return;
#endif
    cmdBuf[0] = cmd >> 8;
    cmdBuf[1] = cmd & 0xFF;
    _cs.state(mcu::gpio::State::LOW);
    tx(cmdBuf, 2);
    sys_hrc.wait_us(1);
    _cs.state(mcu::gpio::State::HIGH);
}
// static uint16_t adc_convert_us_used = 0;
// static uint16_t adc_convert_us_used_ch8 = 0;
//ADC dval_READ
uint16_t AD5592::dval_adc(int channel) { // read adc as adc value
    _mutex.acquire(osWaitForever);
    #if HAS_AD5592_ADC_DELAY
    static uint64_t adc_convert_last_ticks = sys_hrc.current();  //TWO AD5292 share the spi bus, could use one common last_ticks
    #endif
    uint8_t buf[2] = {0};
    uint16_t res = 0;

    for(int i = 0; i < adcChannels; i++){
        #if HAS_AD5592_ADC_DELAY
        uint16_t convert_min_us = 8==channel? 22:3; //The temperature conversion takes 20 μs when the buffer is disabled,other chan need 2us
        sys_hrc.wait_us(convert_min_us, adc_convert_last_ticks);
        // if(8== channel) {
        //     adc_convert_us_used_ch8 = (sys_hrc.current() - adc_convert_last_ticks)/utils::clock::hrc::US_IN_TICKS;
        // } else {
        //     adc_convert_us_used = (sys_hrc.current() - adc_convert_last_ticks)/utils::clock::hrc::US_IN_TICKS;
        // }
        #endif
        _cs.state(mcu::gpio::State::LOW);
        #if HAS_AD5592_ADC_DELAY
        adc_convert_last_ticks = sys_hrc.current();
        #endif
        rx(buf, 2);
        _cs.state(mcu::gpio::State::HIGH);
        res = (buf[0] << 8) | buf[1];
        // if(channel == ((res >> 12) & 0x07)){
        //     _mutex.release();
        //     return res & 0xFFF;
        // }
        if((channel <= 8) && (channel == ((res >> 12) & 0xf))) {
            _mutex.release();
            return res & 0xFFF;
        }
    }
    _mutex.release();
    return 0x540; //DEFAULT VALUE?
}

//ADC aval_READ
float AD5592::aval_adc(int channel) { // read adc as voltage
    uint16_t adcVal = dval_adc(channel);
    float vol = 0.0;
    vol = ((float)adcVal / (float)FULLSCALE) * AD5592VREF;
    return vol;
}
float AD5592::temperature() {
    uint16_t adcVal = dval_adc(8);
    float temp = 25.0f + ((float)(adcVal -820))/2.654f;
    return temp;
}
//DAC dval_SET
void AD5592::dval_dac(int channel, uint16_t dacVal) { // set dac as dac value
    if ((channel >= 0) && (channel <= 7) && (dacVal <= FULLSCALE)) {
        _mutex.acquire(osWaitForever);
        uint16_t dacSet = (COMMAND_WRITEDAC << 15) | (channel << 12) | dacVal;
        cmd_tx(dacSet);
        dacValShadow[channel] = dacVal;
        _mutex.release();
    }
}
//DAC dval_READ
uint16_t AD5592::dval_dac(int channel) { // read dac setting value as dac value
    // if ((channel >= 0) && (channel <= 7)) {
    if((1 << channel) & _cfgVal_da) {
//       uint16_t dacReadBack = (COMMAND_READDAC << 11) | (COMMAND_ENABLE_READDAC << 3) | channel;
//
//       cmd_tx(dacReadBack);
//
//       uint8_t buf[2] = {0};
//       _cs.state(mcu::gpio::State::LOW);
//       rx(buf, 2);
//       _cs.state(mcu::gpio::State::HIGH);
//
//       dacReadBack = (COMMAND_READDAC << 11) | (COMMAND_DISABLE_READDAC << 3) | channel;
//       cmd_tx(dacReadBack);//disabel dac readback
//
//       return ((buf[0] & 0x0f) << 8) | buf[1];
        return dacValShadow[channel];
    } else {
        return 0;
    }
}

//DAC aval_READ
float AD5592::aval_dac(int channel) { // read dac as voltage
    uint16_t adcVal = dval_dac(channel);
    float vol = 0.0;
    vol = ((float)adcVal / (float)FULLSCALE) * AD5592VREF;
    return vol;
}
//DAC aval_SET
void AD5592::aval_dac(int channel, float vol) { // set dac as voltage
    uint16_t dacVal = (vol / AD5592VREF) * FULLSCALE;
    dval_dac(channel, dacVal);
}
//GPO set
void AD5592::state(int channel, bool state){
    if((1 << channel) & _cfgVal_gpo){
        _mutex.acquire(osWaitForever);
        _gpio_shadow &= ~(1<<channel);              //clear pin bit
        _gpio_shadow |= (uint8_t)state << channel;  //set pin bit
        uint16_t gpoSet = (COMMAND_WRITEGPO << 11) | _gpio_shadow;
        cmd_tx(gpoSet);
        _mutex.release();            
    }
}
//GPO READ
bool AD5592::state(int channel){
    return _gpio_shadow & (1 << channel);
}

void AD5592::reset() {
    uint16_t cmd = (COMMAND_RESET << 11) | (1 << 10) | (1 << 8) | (1 << 7) | (1 << 5) | (1 << 3) | (1 << 2);
    cmd_tx(cmd);
}

void AD5592::initialize() {
    if (_cfgVal_ad & _cfgVal_da & _cfgVal_gpi & _cfgVal_gpo) {
        return;
    }

    _mutex.acquire(osWaitForever);

    // reset();
    sys_hrc.wait_us(10);
    //pwr reference
    if(REF_INTER2V5 == _ref_source){ //config as internal ref
        uint16_t configPwrRef = (COMMAND_PWRREF << 11) | (1 << 9);
        cmd_tx(configPwrRef);
        sys_hrc.wait_us(10);
    } 
    // PIN as ADC
    if (0!=_cfgVal_ad){
        uint16_t configAsAdc = (COMMAND_CFGADC << 11) | _cfgVal_ad;
        cmd_tx(configAsAdc);
        sys_hrc.wait_us(10);
        // config ADC sequence, enable adc repeated
        uint16_t configAdcSeq = (COMMAND_ADCSEQ << 11) | (COMMAND_ADCREP << 9)| (_tempadc_en << 8) | _cfgVal_ad;
        cmd_tx(configAdcSeq);
        adcChannels = 0;
        for(int i=0;i<8;i++){
            if((_cfgVal_ad >> i) & 0x01){
                adcChannels++;
            }
        }
        if(_tempadc_en){
            adcChannels++;
        }
        sys_hrc.wait_us(10);
    }
    // PIN as DAC
    if (0!=_cfgVal_da){
        uint16_t configAsDac = (COMMAND_CFGDAC << 11) | _cfgVal_da;
        cmd_tx(configAsDac);
        sys_hrc.wait_us(10);
    }
    // PIN as GPI
    if (0!=_cfgVal_gpi){
        uint16_t configAsGpi = (COMMAND_CFGGPI << 11) | _cfgVal_gpi;
        cmd_tx(configAsGpi);
        sys_hrc.wait_us(10);
    }
    // PIN as GPO, default as PULL_PUSH
    if (0!=_cfgVal_gpo){
        uint16_t configAsGpo = (COMMAND_CFGGPO << 11) | _cfgVal_gpo;
        cmd_tx(configAsGpo);
        sys_hrc.wait_us(10);
    }
    _initialized = true;
    _mutex.release();
}

int AD5592::tx(const uint8_t *data, size_t len) {
    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN);  //CPOL=0,CPHA=1
    int ret = _spi.tx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
    return ret;
}

int AD5592::rx(uint8_t *data, size_t len) {
    //    _cs.state(mcu::gpio::State::LOW);
    _spi.configure(BITM_SPI_CTL_CON | BITM_SPI_CTL_RXOF | BITM_SPI_CTL_ZEN | BITM_SPI_CTL_TIM |
                                          BITM_SPI_CTL_CPHA | BITM_SPI_CTL_SPIEN); //CPOL=0,CPHA=1
    int ret = _spi.rx(data, len);
    //    _cs.state(mcu::gpio::State::HIGH);
    return ret;
}

AD5592::AD5592(mcu::spi::SPI_BasicMaster &spi, utils::rtos::mutex &mutex, mcu::gpio::ID cs_id, uint8_t ref_src, uint8_t cfgVal_ad, uint8_t cfgVal_da, uint8_t cfgVal_gpi, uint8_t cfgVal_gpo) 
:   _spi{spi},
    _mutex{mutex},
    _cs{cs_id},
    _ref_source{ref_src}, 
    _cfgVal_ad{cfgVal_ad}, 
    _cfgVal_da{cfgVal_da}, 
    _cfgVal_gpi{cfgVal_gpi}, 
    _cfgVal_gpo{cfgVal_gpo}
{
    _tempadc_en = true;
    #if HAS_MODULE_HITLESS
    if (a_cfp2::hitless_flag) {
        _cs.state(mcu::gpio::State::HIGH);
        return;
    }
    #endif
    _initialized = false;
    initialize();
    memset(dacValShadow, 0, sizeof(uint16_t)*8);
    _gpio_shadow = 0;
    cmdBuf[2] = {0};
    AD5592VREF = REF_INTER2V5==_ref_source? 2.5f : 3.0f;
}

} // namespace aio
} // namespace bd
