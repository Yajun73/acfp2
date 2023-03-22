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

#include <cstddef>
#include "UrtLib.h"
#include <DioLib.h>


namespace mcu {
namespace uart {

static constexpr int UART_RETURN_OK = 0;
static constexpr int UART_RETURN_ERROR = 1;
// static constexpr int UART_CHIP_TRY_COUNT = 9;

class UART {
   public:
    UART(ADI_UART_TypeDef* uart);
    ~UART() = default;
    int write(const uint8_t *datap, size_t len);
    void clear_rx(uint16_t maxtimes = 10); 
    int read(uint8_t *datap, size_t len);
    void isr();
    void baud_rate(uint32_t baud);
    uint32_t baud_rate();
    // void irq_en();

   private:
    ADI_UART_TypeDef * _uart;
    const uint8_t *_txp;
    int _txl;
    int _txi;
    uint8_t *_rxp;
    int _rxl;
    int _rxi;
    int _state;
    bool timeOutEnable = true;
    static uint32_t _baud_rate; 
};



}  // namespace uart
}  // namespace mcu
extern mcu::uart::UART uart1;
