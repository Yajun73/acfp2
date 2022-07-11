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

#include "mcu_spi.h"
#include "DioLib.h"
#include "util_clock.h"
#include <cassert>
#if defined(MCU_MAIN)
#include "app_msa.h"
#endif

namespace mcu {
namespace spi {

/** ADuCM320 UG-498 P.125
Chip Select (CS Input) Pin
In SPI slave mode, a transfer is initiated by the assertion of CS, which is an
active low input signal. The SPI port then transmits and receives 8-bit data
until the transfer is concluded by deassertion of CS. In slave mode, CS is
always an input. In SPI master mode, the CS is an active low output signal. It
asserts itself automatically at the beginning of a transfer and deasserts itself
upon completion. CS should always be configured as an SPI pin in GPxCON when the
SPI is used. If an ADuCM320 master wants to communicate with multiple SPI
slaves, the CS should be left floating and the GPIOs can be connected to the CS
lines of the slaves. The CSRSG and CSFLG bits (SPIxSTA[14] and SPIxSTA[13],
respectively) can be used to determine when to pull the GPIOs low or high.
**/
  SPI_SETUP_t gSpiSetup =
  {
     .spiEn = 1,
     .masterEn = 1,     //master enable
     .cpha = 1,         //clock pahse
     .cpol = 1,         //clock polarity
     .wireOrEn = 0,     //0 - SPI wire or mode disabled
     .lsbFirst = 0,     //0 - MSB transfered first
     .txTrigTransfer = 1,
     .rxOverwrite = 1,//1 - Rx resigter is overwriten by new serial byte received
     .fifoEmtpyTx = FIFOEMPTY_TX_0,   //1 - send '0' when no valid data in Tx FIFO
     .misoEn = 0,  //1 - enable miso drive in slave mode
     .continousTx = 1,   //1 - transfer continous until no valid data in Tx register.
     .loopback = 0,   //1 - enable loopback
     .threePinMode = 0,  //0 - normal mode

     //----------- Interrupt -------------
     .txrxIrqByte = 0,//Interrupt Occurs After 4 Byte is Transfered or Received
     .csIntEn = 0,
     .txUnderflowIntEn = 0,
     .rxOverflowIntEn = 0,
     .readyIntEn = 0,
     .txDoneIntEn = 0,
     .frameEndIntEn = 0,
     .txFifoEmptyIntEn = 0,

     //------------- Dma -----------------
     .txDmaEn = 0,
     .rxDmaEn = 0,

     //-------------- Read command mode -----------
     .readCmdEn = 0, //0 - disable read command mode
     .txByte = 0,    //number of bytes to be transmitted before reading data
     .txRxOverlap = 0,
  };

SPI_BasicMaster::SPI_BasicMaster(ADI_SPI_TypeDef *spi)
    : _spi{spi}, _tx_ptr{nullptr}, _tx_len{0}, _tx_idx{0}, _rx_ptr{nullptr}, _rx_len{0}, _rx_idx{0}, _state{0} {
    if (pADI_SPI0 == _spi) {

        DioPulPin(pADI_GPIO0, PIN0, 0); // P0.0 SCLK0, disable pull-up
        DioCfgPin(pADI_GPIO0, PIN0, P0_0_SPI0_SCLK);
        DioPulPin(pADI_GPIO0, PIN1, 0); // P0.1 MISO0, disable pull-up
        DioCfgPin(pADI_GPIO0, PIN1, P0_1_SPI0_MISO);
        DioPulPin(pADI_GPIO0, PIN2, 0); // P0.2 MOSI0, disable pull-up
        DioCfgPin(pADI_GPIO0, PIN2, P0_2_SPI0_MOSI);
        // config CS in mcu_gpio.cpp
        NVIC_EnableIRQ(SPI0_IRQn);
#if defined(MCU_MAIN) 
        NVIC_SetPriority(SPI0_IRQn, 1);
        SpiBaud(_spi,3);   //20MHz = 160MHz/2/(1+3), canopus /deneb dsp
#elif defined(MCU_ABC)  
        NVIC_SetPriority(SPI0_IRQn, 1);
        SpiBaud(_spi,3);   //20MHz = 160MHz/2/(1+3),4MHz = 160MHz/2/(1+19), cdm_driver
#endif
    // } else if (pADI_SPI1 == _spi) {  
    //     DioPulPin(pADI_GPIO1, PIN4, 0); // P1.4 SCLK1
    //     DioCfgPin(pADI_GPIO1, PIN4, 1);

    //     DioPulPin(pADI_GPIO1, PIN5, 0); // P1.5 MISO1
    //     DioCfgPin(pADI_GPIO1, PIN5, 1);

    //     DioPulPin(pADI_GPIO1, PIN6, 0); // P1.6 MOSI1
    //     DioCfgPin(pADI_GPIO1, PIN6, 1);
    //     //        DioPulPin(pADI_GPIO1, PIN7, 0); // P1.7 CS1
    //     //        DioCfgPin(pADI_GPIO1, PIN7, 2);

    //     NVIC_EnableIRQ(SPI1_IRQn);

    //     SpiBaud(_spi,39);   //2MHz = 160MHz/2/(1+39)
    } else if (pADI_SPI2 == _spi) {
        DioPulPin(pADI_GPIO2, PIN4, 0); // P2.4 MOSI2
        DioCfgPin(pADI_GPIO2, PIN4, P2_4_SPI2_MOSI);
#ifdef MCU_MAIN
        DioPulPin(pADI_GPIO2, PIN5, 0); // P2.5 MISO2
        DioCfgPin(pADI_GPIO2, PIN5, P2_5_SPI2_MISO);
#endif
        DioPulPin(pADI_GPIO2, PIN6, 0); // P2.6 SCLK2
        DioCfgPin(pADI_GPIO2, PIN6, P2_6_SPI2_SCLK);

        NVIC_EnableIRQ(SPI2_IRQn);
        
#ifdef MCU_MAIN
        NVIC_SetPriority(SPI2_IRQn, 1);//s25fl064, ad5592
        SpiBaud(_spi,3);   //20MHz = 160MHz/2/(1+3) 10MHz = 160MHz/2/(1+7)
#else
        NVIC_SetPriority(SPI2_IRQn, 1);//ad5668,bias vol control
        SpiBaud(_spi,3);   //20MHz = 160MHz/2/(1+3) ad5668_max:50MHz
#endif
    }else {
        assert(false);
    }

}
// #if 1 //qdd
void SPI_BasicMaster::isr(void) {
    int status = _spi->STAT;

    _spi->STAT = status;
    if ((status & (1 << 5 /* Bit5: Tx */))){

        if (_tx_idx < _tx_len && nullptr != _tx_ptr) {
            // while(nullptr == _tx_ptr) 
            // ;
            SpiTx(_spi, _tx_ptr[_tx_idx++]);
            if (_tx_idx == _tx_len) _state = 0;            
        } else {
            if (_state == 1 || _state == 3) {
                _state = 0;
            }            
        }        
    }
    if ((status & (1 << 6 /* Bit6: Rx */ ))){

        while( _spi->FIFOSTAT & 0x0F00 ){
            if (_rx_idx < _rx_len && nullptr != _rx_ptr) {
                // while(nullptr == _rx_ptr) 
                // ;
                _rx_ptr[_rx_idx++] = SpiRx(_spi);             
            }
            else{
                break;
            }   
        }
    }
}
// #elif 0
// void SPI_BasicMaster::isr(void) {
//     int status = SpiSta(_spi);
//     if (status & (1 << 5 /* Bit5: Tx */)) {
//         if (nullptr != _tx_ptr) {
//             if (_state == 1 || _state == 3) {
//                 if (_tx_idx < _tx_len) {
//                     SpiTx(_spi, _tx_ptr[_tx_idx++]);
//                     if (_tx_idx == _tx_len)
//                         _state = 0;
//                 } else {
//                     _state = 0;
//                 }
//             }
//         }
//     }
//     if (status & (1 << 6 /* Bit6: Rx */)) {
//         if (nullptr != _rx_ptr) {
//             if (_state == 2 || _state == 3) {
//                 if (_rx_idx < _rx_len) {
//                     _rx_ptr[_rx_idx++] = SpiRx(_spi);
//                     if (_rx_len == _rx_idx)
//                         _state = 0;
//                 }
//                 // if ((256 == _rx_idx) && (_rx_len > 256)) {
//                 //     SpiCount(_spi, _rx_len - 256, 1,0);
//                 // }
//             }
//         }
//     }
// }
// #else
// void SPI_BasicMaster::isr(void) {
//     int status = SpiSta(_spi);
//     // _spi->STAT = status;
//     if ((status & (1 << 5 /* Bit5: Tx */))){
//         if (nullptr != _tx_ptr) {
//             if (_state == 1 || _state == 3) {
//                 if (_tx_idx < _tx_len) {
//                     SpiTx(_spi, _tx_ptr[_tx_idx++]);
//                     if (_tx_idx == _tx_len){               
//                         _state = 0;
//                     }
                    
//                 } else {
//                     _state = 0;
//                 }
//             }
//         }
//     }
//     if ((status & (1 << 6 /* Bit6: Rx */ ))){
//         if (nullptr != _rx_ptr) {
//             if (_state == 2 || _state == 3) {
//                 if (_rx_idx < _rx_len) {
//                     if(_rx_idx == (_rx_len -1)){//the last byte
//                         _spi->CTL |= BITM_SPI_CTL_TIM;//disable read trig transfer
//                     }
//                     _rx_ptr[_rx_idx++] = SpiRx(_spi);
//                     if (_rx_len == _rx_idx){
//                         SpiCfg(_spi, 0, 0, 0);//disable spi master to solve isr cannot stop issue
//                         _state = 0;
//                     }
//                 }
//             }
//         }
//     }
//     _spi->STAT = status;
// }
// #endif
//BITM_SPI_CTL_CSRST
int SPI_BasicMaster::configure(uint32_t iConfig) { return SpiCfg(_spi, 0, BITM_SPI_CTL_MASEN, iConfig); }

int SPI_BasicMaster::baudrate(int clk_div) { return SpiBaud(_spi, clk_div); }

int SPI_BasicMaster::wait_state_ready() {
    uint64_t startTime = sys_hrc.current();
    while (_state) {
        if(sys_hrc.gettime_diff(startTime) > SPI_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
#if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_SPI_TIMEOUT,1); //flag
#endif 
            return SPI_RETURN_ERROR;
        }
    }
    return SPI_RETURN_OK;
}
void SPI_BasicMaster::reset(){
    // if (pADI_SPI0 == _spi) {
    //     NVIC_DisableIRQ(SPI0_IRQn);
    // } else if(pADI_SPI2 == _spi) {
    //     NVIC_DisableIRQ(SPI2_IRQn);
    // }
    // SpiRxFifoFlush(_spi, 0);
    // SpiTxFifoFlush(_spi, 0);
    // SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    
    _spi->CTL &= ~BITM_SPI_CTL_SPIEN;//disable spi
    sys_hrc.wait_us(1000);
    _spi->CTL |= BITM_SPI_CTL_SPIEN;//enable spi

    // if (pADI_SPI0 == _spi) {
    //     NVIC_EnableIRQ(SPI0_IRQn);
    // } else if(pADI_SPI2 == _spi) {
    //     NVIC_EnableIRQ(SPI2_IRQn);
    // }
}
// #if 0 //qdd
// int SPI_BasicMaster::tx(const uint8_t *data, size_t len) {
//     SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
//     SpiRxFifoFlush(_spi, BITM_SPI_CTL_RFLUSH);
//     _tx_ptr = data;
//     _tx_len = len;
//     _tx_idx = 0;
//     _state = 1;
//     uint64_t startTime = sys_hrc.current();
//     uint64_t curTime = 0;
//     SpiCount(_spi, len, 1, 0);
//     SpiTx(_spi, _tx_ptr[_tx_idx++]);
//     while (_state){
//         if(sys_hrc.gettime_diff(startTime) > SPI_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){//5 200ns*5*1000*1000
//             if (_state){
//                 _tx_ptr = nullptr;
//                 _tx_len = 0;
//                 _tx_idx = 0;
//                 SpiRxFifoFlush(_spi, 0);
//                 SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
                
//                 _spi->CTL &= ~BITM_SPI_CTL_SPIEN;//disable spi
//                 sys_hrc.wait_us(1000);
//                 _spi->CTL |= BITM_SPI_CTL_SPIEN;//enable spi
                
                
//                 return SPI_RETURN_ERROR;
//             } 
//         }
//     }
//     while(_spi->FIFOSTAT & BITM_SPI_FIFOSTAT_TX)
//         ;

//     _tx_ptr = nullptr;
//     _tx_len = 0;
//     _tx_idx = 0;
//     SpiRxFifoFlush(_spi, 0);
//     SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
//     sys_hrc.wait_us(1); // wait 1us to make sure the last byte send out. suppose 10MHz, 0.8us for one byte
//     return SPI_RETURN_OK;
// }
// #else //cfp2

int SPI_BasicMaster::tx(const uint8_t *data, size_t len) {
    uint8_t count = 0;
loop:
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH); //flush tx/rx fifo
    SpiRxFifoFlush(_spi, BITM_SPI_CTL_RFLUSH); //flush rx fifo
    _tx_ptr = data;
    _tx_len = len;
    _tx_idx = 0;
    _state = 1;
    SpiCount(_spi, len, 1, 0);
    SpiTx(_spi, _tx_ptr[_tx_idx++]);
    #if 0
    if (SPI_RETURN_OK != wait_state_ready()) {

        if (count++ < SPI_TRY_COUNT) {
            // utils::rtos::delay(2);
            sys_hrc.wait_us(2000);
            goto loop;
        }
#if defined(MCU_MAIN)
        sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_SPI_TIMEOUT,1); //flag
#endif
        SpiRxFifoFlush(_spi, 0);
        SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
        reset();
        return SPI_RETURN_ERROR;
    }
    #else
    uint64_t startTime = sys_hrc.current();

    while (_state){
        if(sys_hrc.gettime_diff(startTime) > SPI_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
            // if (count++ < SPI_TRY_COUNT) {
            //     utils::rtos::delay(2);
            //     goto loop;
            // }
#if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_SPI_TIMEOUT,1); //flag
#endif
            // _tx_ptr = nullptr;
            // _tx_len = 0;
            // _tx_idx = 0;
            SpiRxFifoFlush(_spi, 0);
            SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
            reset();
            return SPI_RETURN_ERROR;
        }
    }
    #endif
    while(_spi->FIFOSTAT & BITM_SPI_FIFOSTAT_TX)
    ;
    _tx_ptr = nullptr;
    _tx_len = 0;
    _tx_idx = 0;
    SpiRxFifoFlush(_spi, 0);
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    sys_hrc.wait_us(1); // wait 1us to make sure the last byte send out. suppose 10MHz, 0.8us for one byte
    return SPI_RETURN_OK;
}
// #endif

// #if 0 //qdd
// int SPI_BasicMaster::rx(uint8_t *data, size_t len) {
//     SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
//     SpiTxFifoFlush(_spi, BITM_SPI_CTL_TFLUSH);
//     _rx_ptr = data;
//     _rx_len = len;
//     _rx_idx = 0;
//     _state = 2;
//     uint64_t startTime = sys_hrc.current();
//     //    SpiTx(_spi, 0);
//     SpiCount(_spi, len, 1, 0);
//     _spi->CTL &= ~BITM_SPI_CTL_TIM;//disable read trig transfer
//     // rxTrig = true;
//     // SpiTx(_spi, 0);
//     SpiRx(_spi);
//     // while (_state){
//     while (_rx_idx < _rx_len){
//        if(sys_hrc.gettime_diff(startTime) > SPI_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){//5 200ns*5*1000*1000
//            if (_rx_idx < _rx_len){
//                 _rx_ptr = nullptr;
//                 _rx_len = 0;
//                 _rx_idx = 0;
//                 SpiTxFifoFlush(_spi, 0);
//                 SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
           
//                 _spi->CTL &= ~BITM_SPI_CTL_SPIEN;//disable spi
//                 sys_hrc.wait_us(1000);
//                 _spi->CTL |= BITM_SPI_CTL_SPIEN;//enable spi

//                 return SPI_RETURN_ERROR;
//            }        
//        }
//     }
//     _rx_ptr = nullptr;
//     _rx_len = 0;
//     _rx_idx = 0;
//     SpiTxFifoFlush(_spi, 0);
//     SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
//     return SPI_RETURN_OK;
// }
// #else //cfp2
int SPI_BasicMaster::rx(uint8_t *data, size_t len) {
    uint8_t count = 0;
loop:
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    SpiTxFifoFlush(_spi, BITM_SPI_CTL_TFLUSH);
    _rx_ptr = data;
    _rx_len = len;
    _rx_idx = 0;
    _state = 2;
    
    SpiCount(_spi, len, 1, 0);
    _spi->CTL &= ~BITM_SPI_CTL_TIM;//disable read trig transfer
    SpiRx(_spi);
    uint64_t startTime = sys_hrc.current();

    while (_rx_idx < _rx_len){
        if(sys_hrc.gettime_diff(startTime) > sys_hrc.SEC_TICKS*1){//5 200ns*5*1000*1000
            if (_rx_idx < _rx_len){
                #if defined(MCU_MAIN)
                sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_SPI_TIMEOUT,1); //flag
                #endif
                // _rx_ptr = nullptr;
                // _rx_len = 0;
                // _rx_idx = 0;
                SpiTxFifoFlush(_spi, 0);
                SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);          
                reset();
                return SPI_RETURN_ERROR;
            }        
        }
    }
    _rx_ptr = nullptr;
    _rx_len = 0;
    _rx_idx = 0;
    SpiTxFifoFlush(_spi, 0);
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    return SPI_RETURN_OK;
}
// #endif

int SPI_BasicMaster::xic(const uint8_t *tx_data, uint8_t *rx_data, size_t len) {
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    SpiTxFifoFlush(_spi,0);//dis flush
    SpiRxFifoFlush(_spi,0);//dis flush
    _tx_ptr = tx_data;
    _tx_len = len;
    _tx_idx = 0;
    _rx_ptr = rx_data;
    _rx_len = len;
    _rx_idx = 0;
    _state = 3;
    SpiCount(_spi, len, 1, 0);
    SpiTx(_spi, _tx_ptr[_tx_idx++]);
    uint64_t startTime = sys_hrc.current();
    while (_state) {    
        if(sys_hrc.gettime_diff(startTime) > SPI_TIMEOUT_IN_SECONDS*sys_hrc.SEC_TICKS){
    #if defined(MCU_MAIN)
            sys_msa.internal_write_bit(app::msa::COM_FLAG_ADDR,app::msa::COM_FLAG_SPI_TIMEOUT,1); //flag
    #endif
            // _tx_ptr = nullptr;
            // _tx_len = 0;
            // _tx_idx = 0;
            // _rx_ptr = nullptr;
            // _rx_len = 0;
            // _rx_idx = 0;
            SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
            SpiTxFifoFlush(_spi,0);//dis flush
            SpiRxFifoFlush(_spi,0);//dis flush
            reset();
            return SPI_RETURN_ERROR;
        }
    }
    _tx_ptr = nullptr;
    _tx_len = 0;
    _tx_idx = 0;
    _rx_ptr = nullptr;
    _rx_len = 0;
    _rx_idx = 0;
    SpiFifoFlush(_spi, BITM_SPI_CTL_TFLUSH, BITM_SPI_CTL_RFLUSH);
    SpiTxFifoFlush(_spi,0);//dis flush
    SpiRxFifoFlush(_spi,0);//dis flush
    return SPI_RETURN_OK;
}


} // namespace spi
} // namespace mcu

extern "C" {

void SPI0_Int_Handler() {
    spim0.isr();
}

// void SPI1_Int_Handler() {
// //    spim1.isr();
// }

void SPI2_Int_Handler() {
    spim2.isr();
}

}
