/**
 *****************************************************************************
   @file     SPI_PORT.h
   @brief    MACROS to use different SPI interface

   @internal   001 @endinternal
   @version  V0.1
   @author   ADI
   @date     Aug 2019
   @par Revision History:
   - V0.1, Aug 2019: initial version.


All files provided by ADI, including this file, are
provided as is without warranty of any kind, either expressed or implied.
The user assumes any and all risk from the use of this code.
It is the responsibility of the person integrating this code into an application
to ensure that the resulting application performs as required and is safe.

**/
#ifndef __SPI_PORT_H__
#define __SPI_PORT_H__


#ifdef __cplusplus
extern "C" {
#endif

#include "ADuCM410.h"

#define SPI_PORT_NUMBER 0  
//#define SPI_PORT_NUMBER 1
//#define SPI_PORT_NUMBER 2

//SPI1
#if SPI_PORT_NUMBER  == 1
#define SPI_PORT                               pADI_GPIO1 
#define SPI_PIN_SCLK                           PIN4
#define SPI_PIN_SCLK_PINFUNC                   P1_4_SPI1_SCLK
#define SPI_PIN_MISO                           PIN5
#define SPI_PIN_MISO_PINFUNC                   P1_5_SPI1_MISO
#define SPI_PIN_MOSI                           PIN6
#define SPI_PIN_MOSI_PINFUNC                   P1_6_SPI1_MOSI
#define SPI_PIN_CS                             PIN7
#define SPI_PIN_CS_PINFUNC                     P1_7_SPI1_CS
#define pSPI_INST                              pADI_SPI1
#define SPI_IRQn                               SPI1_IRQn
#define SPI_SLAVE_INT_HANDLER()                SPI1_Int_Handler()

#define DMA_SPI_RX_IRQn                        DMA_SPI1_RX_IRQn
#define DMA_SPI_TX_IRQn                        DMA_SPI1_TX_IRQn
#define DMA_SPI_RX_INT_HANDLER()               DMA_SPI1_RX_Int_Handler()
#define DMA_SPI_RX_CHANNEL                     SPI1RX_C
#define DMA_SPI_RX_CHANNEL_BIT                 SPI1RX_B
#define DMA_SPI_TX_INT_HANDLER()               DMA_SPI1_TX_Int_Handler()
#define DMA_SPI_TX_CHANNEL                     SPI1TX_C
#define DMA_SPI_TX_CHANNEL_BIT                 SPI1TX_B

//SPI2
#elif SPI_PORT_NUMBER  == 2   
#define SPI_PORT                               pADI_GPIO2 
#define SPI_PIN_SCLK                           PIN6
#define SPI_PIN_SCLK_PINFUNC                   P2_6_SPI2_SCLK
#define SPI_PIN_MISO                           PIN5
#define SPI_PIN_MISO_PINFUNC                   P2_5_SPI2_MISO
#define SPI_PIN_MOSI                           PIN4
#define SPI_PIN_MOSI_PINFUNC                   P2_4_SPI2_MOSI
#define SPI_PIN_CS                             PIN7
#define SPI_PIN_CS_PINFUNC                     P2_7_SPI2_CS
#define pSPI_INST                              pADI_SPI2
#define SPI_IRQn                               SPI2_IRQn
#define SPI_SLAVE_INT_HANDLER()                SPI2_Int_Handler()

#define DMA_SPI_RX_IRQn                        DMA_SPI2_RX_IRQn
#define DMA_SPI_TX_IRQn                        DMA_SPI2_TX_IRQn
#define DMA_SPI_RX_INT_HANDLER()               DMA_SPI2_RX_Int_Handler()
#define DMA_SPI_RX_CHANNEL                     SPI2RX_C
#define DMA_SPI_RX_CHANNEL_BIT                 SPI2RX_B
#define DMA_SPI_TX_INT_HANDLER()               DMA_SPI2_TX_Int_Handler()
#define DMA_SPI_TX_CHANNEL                     SPI2TX_C
#define DMA_SPI_TX_CHANNEL_BIT                 SPI2TX_B

//spi0
#else 
#define SPI_PORT                               pADI_GPIO0 
#define SPI_PIN_SCLK                           PIN0
#define SPI_PIN_SCLK_PINFUNC                   P0_0_SPI0_SCLK
#define SPI_PIN_MISO                           PIN1
#define SPI_PIN_MISO_PINFUNC                   P0_1_SPI0_MISO
#define SPI_PIN_MOSI                           PIN2
#define SPI_PIN_MOSI_PINFUNC                   P0_2_SPI0_MOSI
#define SPI_PIN_CS                             PIN3
#define SPI_PIN_CS_PINFUNC                     P0_3_SPI0_CS
#define pSPI_INST                              pADI_SPI0
#define SPI_IRQn                               SPI0_IRQn
#define SPI_SLAVE_INT_HANDLER()                SPI0_Int_Handler()

#define DMA_SPI_RX_IRQn                        DMA_SPI0_RX_IRQn
#define DMA_SPI_TX_IRQn                        DMA_SPI0_TX_IRQn
#define DMA_SPI_RX_INT_HANDLER()               DMA_SPI0_RX_Int_Handler()
#define DMA_SPI_RX_CHANNEL                     SPI0RX_C
#define DMA_SPI_RX_CHANNEL_BIT                 SPI0RX_B
#define DMA_SPI_TX_INT_HANDLER()               DMA_SPI0_TX_Int_Handler()
#define DMA_SPI_TX_CHANNEL                     SPI0TX_C
#define DMA_SPI_TX_CHANNEL_BIT                 SPI0TX_B

#endif



#ifdef __cplusplus
}
#endif

#endif   //#ifndef __SPI_PORT_H__


