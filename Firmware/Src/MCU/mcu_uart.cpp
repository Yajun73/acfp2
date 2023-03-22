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

#include "mcu_uart.h"
#include "stdlib.h"
#include <cstdarg>
#include <cstring>
#include "util_clock.h"
#include "prj_common.h"
#include "util_debug.h"

namespace mcu {
namespace uart {

Urt_SETUP_t gUrtSetup = {
    //--------- configuration ---------
    // 9600-8-1
    .baudrate = 9600,                       //9600
    .bitLength = ENUM_UART_LCR_WLS_BITS8,   // 8 bits data
    .stopBit = ENUM_UART_STOPBIT1,          //1 stop bit
    .parityEn = 0,                          //no parity
    .parityType = ENUM_UART_LCR_EPS_ODD,
    .stickParityEn = 0,
    .loopback = 0,
    //----------- FIFO ------------
    .fifoEn = 1,
    .fifoIntTrigger = ENUM_UART_FCR_RFTRIG_BYTE1, ///* 1 Byte to Trig RX Interrupt */
    .fifoDmaMode = 0,
    //--------- Interrupt -----------
    .rxBufFullIntEn = 0,
    .txIntEn = 0,
    .lineErrIntEn = 0,
    .modemIntEn = 0,
    //---------- Dma ------------
    .rxDmaEn = 0,
    .txDmaEn = 0,
};

uint32_t UART::_baud_rate __attribute__((section(".state_hitless")))= 9600;

UART::UART(ADI_UART_TypeDef *uart) : _uart{uart} {
    if (pADI_UART0 == _uart) {
        DioCfgPin(pADI_GPIO0, PIN4, P0_4_UART0_RX);
        DioCfgPin(pADI_GPIO0, PIN5, P0_5_UART0_TX);

        DioPullCfgPin(pADI_GPIO0, PIN4, 1);
        DioPullCfgPin(pADI_GPIO0, PIN5, 1);
        DioPulPin(pADI_GPIO0, PIN4, 1);
        DioPulPin(pADI_GPIO0, PIN5, 1);
    } else if (pADI_UART1 == _uart) {
        DioCfgPin(pADI_GPIO1, PIN0, P1_0_UART1_RX);
        DioCfgPin(pADI_GPIO1, PIN1, P1_1_UART1_TX);

        DioPullCfgPin(pADI_GPIO1, PIN0, 1); //select pull-up
        DioPullCfgPin(pADI_GPIO1, PIN1, 1);
        DioPulPin(pADI_GPIO1, PIN1, 1);     //enable pull-up
        DioPulPin(pADI_GPIO1, PIN0, 1);
    }

#if HAS_MODULE_HITLESS
    if (!a_cfp2::hitless_flag) {
        _baud_rate = 9600;
    }
#endif
    gUrtSetup.baudrate = _baud_rate;
    UrtSetup(_uart, &gUrtSetup);

    // UrtCfg(_uart, 9600, 3, 0); // 3 for 8bits data, 0 = URT_STP1 -> 1 stop
    // bits, no parity.

    if (pADI_UART0 == _uart) {
        NVIC_EnableIRQ(UART0_IRQn);
    } else if (pADI_UART1 == _uart) {
        NVIC_EnableIRQ(UART1_IRQn);
    }
}

void UART::baud_rate(uint32_t baud) {
    if(_baud_rate == baud) return;
    
    if (pADI_UART0 == _uart) {
        NVIC_DisableIRQ(UART0_IRQn);
    } else if (pADI_UART1 == _uart) {
        NVIC_DisableIRQ(UART1_IRQn);
    }   

    _baud_rate = baud;
    gUrtSetup.baudrate = _baud_rate;
    UrtSetup(_uart, &gUrtSetup);   

    if (pADI_UART0 == _uart) {
        NVIC_EnableIRQ(UART0_IRQn);
    } else if (pADI_UART1 == _uart) {
        NVIC_EnableIRQ(UART1_IRQn);
    } 
}

uint32_t UART::baud_rate() {
    return _baud_rate;
}

void UART::clear_rx(uint16_t maxtimes) {
    uint16_t idx=0;
    while(UrtLinSta(_uart) & BITM_UART_LSR_DR) {
        UrtRx(_uart);
        if(idx++ >= maxtimes){
            break;
        }
    }
}

int UART::write(const uint8_t *datap, size_t len) {
    UrtIntCfg(_uart, COMIEN_ETBEI);  // COMIEN_ERBFI to enable UART RX IRQ.
                                     // COMIEN_ETBEI to enable UART TX IRQ.
    _txp = datap;
    _txl = len;
    _txi = 0;
    _state = 0;
    // uint32_t delay = len * 1000000; // 1 * 1000000 is about 100-150ms
    uint64_t lastTime = sys_hrc.current();
    uint32_t timeout_ms = len * 200; //1 * 1000000 is about 100-150ms, previous is 500ms per byte, 200ms/byte could reduce polling period


    UrtTx(_uart, _txp[_txi++]);

    if (timeOutEnable) {
        while (!_state) {
            if (llabs(sys_hrc.current() - lastTime) > (uint64_t)timeout_ms * (uint64_t)utils::clock::hrc::MS_TICKS) {
                break;
            }
        }
        // while ((!_state) && delay--)
        // ;
    } else {
        while (!_state)
            ;
    }

    _txp = nullptr;
    UrtIntCfg(_uart, 0);  // disable irq
    int ret = (_txi >= _txl) ? UART_RETURN_OK : UART_RETURN_ERROR;
    _txi = 0;
    _txl = 0;
    _state = 0;
    return ret;
}

int UART::read(uint8_t *datap, size_t len) {

    _rxp = datap;
    _rxl = len;
    _rxi = 0;
    _state = 0;
    // uint32_t delay = len * 1000000; // 1 * 1000000 is about 100-150ms
    uint64_t lastTime = sys_hrc.current();
    uint32_t timeout_ms = len * 200; //1 * 1000000 is about 100-150ms, previous is 500ms per byte, 200ms/byte could reduce polling period

    UrtIntCfg(_uart, COMIEN_ERBFI);  // COMIEN_ERBFI to enable UART RX IRQ.
                                     // COMIEN_ETBEI to enable UART TX IRQ.

    if (timeOutEnable) {
        while (!_state) {
            if (llabs(sys_hrc.current() - lastTime) > (uint64_t)timeout_ms * (uint64_t)utils::clock::hrc::MS_TICKS) {
                #ifdef DEBUG
                    utils::debug::printf("uart read timeout, current= %llu, lasttime=%llu, timeout_ms=%llu\n", sys_hrc.current(), lastTime, (uint64_t)timeout_ms * utils::clock::hrc::MS_TICKS);
                    utils::debug::printf("uart read timeout, _rxi=%d, _rxl=%d, _rxp = %d, %d, %d, %d,\n", _rxi, _rxl, _rxp[0], _rxp[1],_rxp[2],_rxp[3]);
                #endif 
                break;
            }
        }
        // while ((!_state) && delay--)
        // ;
    } else {
        while (!_state)
            ;
    }

    _rxp = nullptr;
    UrtIntCfg(_uart, 0);  // disable irq

    int ret = (_rxi >= _rxl) ? UART_RETURN_OK : UART_RETURN_ERROR;
    _rxl = 0;
    _rxi = 0;
    _state = 0;
    return ret;
}

void UART::isr() {
    uint16_t status = UrtIntSta(_uart);

    if (!(status & 0x01)) {              // NIRQ Low, interrup occurred
        switch ((status >> 1) & 0x07) {  // STA
            case 1:                      // tx buffer empty
                if ((nullptr != _txp) && (_txi < _txl)) {
                    UrtTx(_uart, _txp[_txi++]);
                }
                if (_txi >= _txl) {
                    _state = 1;
                }
                break;
            case 2:  // rx buffer full
                if ((nullptr != _rxp) && (_rxi < _rxl)) {
                    _rxp[_rxi++] = UrtRx(_uart);
                }

                if(_rxi >= _rxl){
//                  UrtIntCfg(_uart, 0);
                    _state = 2;
                }
                break;
            
            case 6:  // rx fifo time-out 
                UrtRx(_uart);
                break;
            default:
                break;
        }
    } else {
        UrtRx(_uart);
    }
}

}  // namespace uart
}  // namespace mcu

extern "C" {

void UART1_Int_Handler() { 
    uart1.isr(); 
}

} //extern "C"
