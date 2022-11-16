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
 * @brief AD5592, 12-bits 8-channels ADC/DAC
 *
 * MCU_MAIN SPI0, multiplexed with S25FL064, the external FLASH.
 * to control ICR: GA_XI/XQ/YI/YQ, OA_XI/XQ/YI/YQ
 */
/*
ad5592_u28, pin assignment:  REF_OUT3V
        OA_XI,      // I/O0 DAC Output 
        OA_XQ,      // I/O1 DAC Output 
        OA_YI,      // I/O2 DAC Output 
        OA_YQ,      // I/O3 DAC Output

        GA_XI,      //I/O4  ADC Input 
        GA_XQ,      //I/O5  ADC Input 
        GA_YI,      //I/O6  ADC Input 
        GA_YQ,      //I/O7  ADC Input 

ad5592_u59, pin assignment: REF_INTER2V5
        PRG_ALRM1,  // I/O0   GPIO-OUT
        PRG_ALRM2,  // I/O1   GPIO-OUT
        PRG_ALRM3,  // I/O2   GPIO-OUT
        
        ITEC,       // I/O3   ADC TEC current,
        VTEC,       // I/O4   ADC TEC voltage,
        IN_3V3_ADC, // I/O5   ADC 3V3_IN voltage monitor, Vadc = V/2

        SOA_DAC,    // I/O6,  DAC  SOA  current control, I =  0.032128*Vdac
        RX_VOA_DAC, // I/O7,  DAC  RX_VOA control, V = 2*Vdac
*/
#include "mcu_gpio.h"
#include "mcu_spi.h"
#include <stdint.h>
#include "util_rtos.h"

#define REF_INTER2V5      1
#define REF_OUT3V         0
#define HAS_AD5592_ADC_DELAY     1

namespace bd {
namespace aio {
using F32 = float;
using F64 = double;
using U32 = uint32_t;
using U16 = uint16_t;

class AD5592 {
  public:
    float aval_adc(int);
    uint16_t dval_adc(int);

    void dval_dac(int, uint16_t);
    uint16_t dval_dac(int channel);
    float aval_dac(int channel);
    void aval_dac(int, float);

    void state(int channel, bool state);
    bool state(int channel);

    float temperature();
    uint16_t dacValShadow[8];
    uint8_t _gpio_shadow;

    void initialize();
    void reset();

    AD5592(mcu::spi::SPI_BasicMaster &, utils::rtos::mutex &, mcu::gpio::ID, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t );
    ~AD5592() = default;


  protected:

    // static constexpr F32 AD5592VREF = 2.5f;
    static constexpr U32 FULLSCALE = 0xFFF;
    static constexpr U32 COMMAND_WRITEDAC = 0b1;
    static constexpr U32 COMMAND_READDAC = 0b0001;
    static constexpr U32 COMMAND_DISABLE_READDAC = 0b00;
    static constexpr U32 COMMAND_ENABLE_READDAC = 0b11;
    static constexpr U32 COMMAND_CFGDAC = 0b0101;
    static constexpr U32 COMMAND_CFGADC = 0b0100;
    static constexpr U32 COMMAND_ADCSEQ = 0b0010;
    static constexpr U32 COMMAND_ADCREP = 1;
    static constexpr U32 DELAYCOUNT_MAX = 999;
    static constexpr U32 DELAYCOUNT_MIN = 5;
    static constexpr U32 COMMAND_PWRREF = 0b1011;
    static constexpr U32 COMMAND_RESET = 0b1111;

    static constexpr U32 COMMAND_CFGGPO = 0b1000;
    static constexpr U32 COMMAND_WRITEGPO = 0b1001;
    static constexpr U32 COMMAND_CFGGPO_OD = 0b1100;
    static constexpr U32 COMMAND_CFGGPI = 0b1010;

  private:
    bool _tempadc_en;      // built-in temperature in adc-sequence, True: enable, false: disable 
    uint8_t _cfgVal_ad;   // 1-adc, 0-other
    uint8_t _cfgVal_da;   // 1-dac, 0-other
    uint8_t _cfgVal_gpi;  // 1-gpio_in, 0-other
    uint8_t _cfgVal_gpo;  // 1-gpio_out, 0-other
    bool _initialized;
    uint8_t adcChannels;
    mcu::spi::SPI_BasicMaster &_spi;
    utils::rtos::mutex &_mutex;
    mcu::gpio::Pin _cs;
    uint8_t _ref_source; //REF_OUT3V(0): outside-reference, REF_INTER2V5(1):internal-reference 
    F32 AD5592VREF;

    void cmd_tx(uint16_t cmd);
    uint8_t cmdBuf[2];
    int tx(const uint8_t *data, size_t len);
    int rx(uint8_t *data, size_t len);
};

} // namespace aio
} // namespace bd

extern bd::aio::AD5592 ad5592_u28;
extern bd::aio::AD5592 ad5592_u59;
