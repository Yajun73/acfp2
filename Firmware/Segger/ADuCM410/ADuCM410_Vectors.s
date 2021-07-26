/*****************************************************************************
 * Copyright (c) 2015 Rowley Associates Limited.                             *
 *                                                                           *
 * This file may be distributed under the terms of the License Agreement     *
 * provided with this software.                                              *
 *                                                                           *
 * THIS FILE IS PROVIDED AS IS WITH NO WARRANTY OF ANY KIND, INCLUDING THE   *
 * WARRANTY OF DESIGN, MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE. *
 *                                                                           *
 *****************************************************************************/

/*****************************************************************************
 *                         Preprocessor Definitions                          *
 *                         ------------------------                          *
 * STARTUP_FROM_RESET                                                        *
 *                                                                           *
 *   If defined, the program will startup from power-on/reset. If not        *
 *   defined the program will just loop endlessly from power-on/reset.       *
 *                                                                           *
 * VECTORS_IN_RAM                                                            *
 *                                                                           *
 *   If defined, an area of RAM will large enough to store the vector table  *
 *   will be reserved.                                                       *
 *                                                                           *
 *****************************************************************************/

  .syntax unified
  .code 16

  .section .init, "ax"
  .align 0

/*****************************************************************************
 * Default Exception Handlers                                                *
 *****************************************************************************/

#ifndef STARTUP_FROM_RESET

  .thumb_func
  .weak Reset_Wait
Reset_Wait:
  b .

#endif

  .thumb_func
  .weak NMI_Handler
NMI_Handler:
  b .

  .thumb_func
  .weak HardFault_Handler
HardFault_Handler:
  b .

  .thumb_func
  .weak SVC_Handler
SVC_Handler:
  b .

  .thumb_func
  .weak PendSV_Handler
PendSV_Handler:
  b .

  .thumb_func
  .weak SysTick_Handler
SysTick_Handler:
  b .

  .thumb_func
Dummy_Handler:
  b .

#if defined(__OPTIMIZATION_SMALL)

  .weak WakeUp_Int_Handler
  .thumb_set WakeUp_Int_Handler,Dummy_Handler

  .weak Ext_Int0_Handler
  .thumb_set Ext_Int0_Handler,Dummy_Handler

  .weak Ext_Int1_Handler
  .thumb_set Ext_Int1_Handler,Dummy_Handler

  .weak Ext_Int2_Handler
  .thumb_set Ext_Int2_Handler,Dummy_Handler

  .weak Ext_Int3_Handler
  .thumb_set Ext_Int3_Handler,Dummy_Handler

  .weak Ext_Int4_Handler
  .thumb_set Ext_Int4_Handler,Dummy_Handler

  .weak Ext_Int5_Handler
  .thumb_set Ext_Int5_Handler,Dummy_Handler

  .weak Ext_Int6_Handler
  .thumb_set Ext_Int6_Handler,Dummy_Handler

  .weak Ext_Int7_Handler
  .thumb_set Ext_Int7_Handler,Dummy_Handler

  .weak Ext_Int8_Handler
  .thumb_set Ext_Int8_Handler,Dummy_Handler

  .weak Ext_Int9_Handler
  .thumb_set Ext_Int9_Handler,Dummy_Handler

  .weak WDog_Tmr_Int_Handler
  .thumb_set WDog_Tmr_Int_Handler,Dummy_Handler

  .weak LV0_Int_Handler
  .thumb_set LV0_Int_Handler,Dummy_Handler

  .weak MDIO_Int_Handler
  .thumb_set MDIO_Int_Handler,Dummy_Handler

  .weak DMA_MDIO_TX_Int_Handler
  .thumb_set DMA_MDIO_TX_Int_Handler,Dummy_Handler

  .weak DMA_MDIO_RX_Int_Handler
  .thumb_set DMA_MDIO_RX_Int_Handler,Dummy_Handler

  .weak GP_Tmr0_Int_Handler
  .thumb_set GP_Tmr0_Int_Handler,Dummy_Handler

  .weak GP_Tmr1_Int_Handler
  .thumb_set GP_Tmr1_Int_Handler,Dummy_Handler

  .weak GP_Tmr3_Int_Handler
  .thumb_set GP_Tmr3_Int_Handler,Dummy_Handler

  .weak GP_Tmr4_Int_Handler
  .thumb_set GP_Tmr4_Int_Handler,Dummy_Handler

  .weak Flash_Int_Handler
  .thumb_set Flash_Int_Handler,Dummy_Handler

  .weak UART0_Int_Handler
  .thumb_set UART0_Int_Handler,Dummy_Handler

  .weak UART1_Int_Handler
  .thumb_set UART1_Int_Handler,Dummy_Handler

  .weak SPI0_Int_Handler
  .thumb_set SPI0_Int_Handler,Dummy_Handler

  .weak SPI1_Int_Handler
  .thumb_set SPI1_Int_Handler,Dummy_Handler

  .weak SPI2_Int_Handler
  .thumb_set SPI2_Int_Handler,Dummy_Handler

  .weak I2C0_Slave_Int_Handler
  .thumb_set I2C0_Slave_Int_Handler,Dummy_Handler

  .weak I2C0_Master_Int_Handler
  .thumb_set I2C0_Master_Int_Handler,Dummy_Handler

  .weak PLA0_Int_Handler
  .thumb_set PLA0_Int_Handler,Dummy_Handler

  .weak PLA1_Int_Handler
  .thumb_set PLA1_Int_Handler,Dummy_Handler

  .weak DMA_Err_Int_Handler
  .thumb_set DMA_Err_Int_Handler,Dummy_Handler

  .weak SRAM_Err_Int_Handler
  .thumb_set SRAM_Err_Int_Handler,Dummy_Handler

  .weak DMA_SPI0_TX_Int_Handler
  .thumb_set DMA_SPI0_TX_Int_Handler,Dummy_Handler

  .weak DMA_SPI0_RX_Int_Handler
  .thumb_set DMA_SPI0_RX_Int_Handler,Dummy_Handler

  .weak DMA_SPI1_TX_Int_Handler
  .thumb_set DMA_SPI1_TX_Int_Handler,Dummy_Handler

  .weak DMA_SPI1_RX_Int_Handler
  .thumb_set DMA_SPI1_RX_Int_Handler,Dummy_Handler

  .weak DMA_SPI2_TX_Int_Handler
  .thumb_set DMA_SPI2_TX_Int_Handler,Dummy_Handler

  .weak DMA_SPI2_RX_Int_Handler
  .thumb_set DMA_SPI2_RX_Int_Handler,Dummy_Handler

  .weak DMA_UART0_TX_Int_Handler
  .thumb_set DMA_UART0_TX_Int_Handler,Dummy_Handler

  .weak DMA_UART0_RX_Int_Handler
  .thumb_set DMA_UART0_RX_Int_Handler,Dummy_Handler

  .weak DMA_UART1_TX_Int_Handler
  .thumb_set DMA_UART1_TX_Int_Handler,Dummy_Handler

  .weak DMA_UART1_RX_Int_Handler
  .thumb_set DMA_UART1_RX_Int_Handler,Dummy_Handler

  .weak DMA_I2C0_STX_Int_Handler
  .thumb_set DMA_I2C0_STX_Int_Handler,Dummy_Handler

  .weak DMA_I2C0_SRX_Int_Handler
  .thumb_set DMA_I2C0_SRX_Int_Handler,Dummy_Handler

  .weak DMA_I2C0_M_Int_Handler
  .thumb_set DMA_I2C0_M_Int_Handler,Dummy_Handler

  .weak DMA_I2C1_STX_Int_Handler
  .thumb_set DMA_I2C1_STX_Int_Handler,Dummy_Handler

  .weak DMA_I2C1_SRX_Int_Handler
  .thumb_set DMA_I2C1_SRX_Int_Handler,Dummy_Handler

  .weak DMA_I2C1_M_Int_Handler
  .thumb_set DMA_I2C1_M_Int_Handler,Dummy_Handler

  .weak DMA_I2C2_STX_Int_Handler
  .thumb_set DMA_I2C2_STX_Int_Handler,Dummy_Handler

  .weak DMA_I2C2_SRX_Int_Handler
  .thumb_set DMA_I2C2_SRX_Int_Handler,Dummy_Handler

  .weak DMA_I2C2_M_Int_Handler
  .thumb_set DMA_I2C2_M_Int_Handler,Dummy_Handler

  .weak DMA_ADC_Int_Handler
  .thumb_set DMA_ADC_Int_Handler,Dummy_Handler

  .weak ADC_Int_Handler
  .thumb_set ADC_Int_Handler,Dummy_Handler

  .weak DMA_Flash_Int_Handler
  .thumb_set DMA_Flash_Int_Handler,Dummy_Handler

  .weak I2C1_Slave_Int_Handler
  .thumb_set I2C1_Slave_Int_Handler,Dummy_Handler

  .weak I2C1_Master_Int_Handler
  .thumb_set I2C1_Master_Int_Handler,Dummy_Handler

  .weak I2C2_Slave_Int_Handler
  .thumb_set I2C2_Slave_Int_Handler,Dummy_Handler

  .weak I2C2_Master_Int_Handler
  .thumb_set I2C2_Master_Int_Handler,Dummy_Handler

  .weak PLA2_Int_Handler
  .thumb_set PLA2_Int_Handler,Dummy_Handler

  .weak PLA3_Int_Handler
  .thumb_set PLA3_Int_Handler,Dummy_Handler

  .weak GP_Tmr2_Int_Handler
  .thumb_set GP_Tmr2_Int_Handler,Dummy_Handler

  .weak LV1_Int_Handler
  .thumb_set LV1_Int_Handler,Dummy_Handler

  .weak PWMTrip_Int_Handler
  .thumb_set PWMTrip_Int_Handler,Dummy_Handler

  .weak PWM0_Int_Handler
  .thumb_set PWM0_Int_Handler,Dummy_Handler

  .weak PWM1_Int_Handler
  .thumb_set PWM1_Int_Handler,Dummy_Handler

  .weak PWM2_Int_Handler
  .thumb_set PWM2_Int_Handler,Dummy_Handler

  .weak PWM3_Int_Handler
  .thumb_set PWM3_Int_Handler,Dummy_Handler

  .weak PLL_Int_Handler
  .thumb_set PLL_Int_Handler,Dummy_Handler

  .weak HF_OSC_Int_Handler
  .thumb_set HF_OSC_Int_Handler,Dummy_Handler

  .weak Sequencer_Int_Handler
  .thumb_set Sequencer_Int_Handler,Dummy_Handler

  .weak Comparator0_Int_Handler
  .thumb_set Comparator0_Int_Handler,Dummy_Handler

  .weak Comparator1_Int_Handler
  .thumb_set Comparator1_Int_Handler,Dummy_Handler

  .weak Comparator2_Int_Handler
  .thumb_set Comparator2_Int_Handler,Dummy_Handler

  .weak Comparator3_Int_Handler
  .thumb_set Comparator3_Int_Handler,Dummy_Handler

  .weak VDAC_Int_Handler
  .thumb_set VDAC_Int_Handler,Dummy_Handler

#else

  .thumb_func
  .weak WakeUp_Int_Handler
WakeUp_Int_Handler:
  b .

  .thumb_func
  .weak Ext_Int0_Handler
Ext_Int0_Handler:
  b .

  .thumb_func
  .weak Ext_Int1_Handler
Ext_Int1_Handler:
  b .

  .thumb_func
  .weak Ext_Int2_Handler
Ext_Int2_Handler:
  b .

  .thumb_func
  .weak Ext_Int3_Handler
Ext_Int3_Handler:
  b .

  .thumb_func
  .weak Ext_Int4_Handler
Ext_Int4_Handler:
  b .

  .thumb_func
  .weak Ext_Int5_Handler
Ext_Int5_Handler:
  b .

  .thumb_func
  .weak Ext_Int6_Handler
Ext_Int6_Handler:
  b .

  .thumb_func
  .weak Ext_Int7_Handler
Ext_Int7_Handler:
  b .

  .thumb_func
  .weak Ext_Int8_Handler
Ext_Int8_Handler:
  b .

  .thumb_func
  .weak Ext_Int9_Handler
Ext_Int9_Handler:
  b .

  .thumb_func
  .weak WDog_Tmr_Int_Handler
WDog_Tmr_Int_Handler:
  b .

  .thumb_func
  .weak LV0_Int_Handler
LV0_Int_Handler:
  b .

  .thumb_func
  .weak MDIO_Int_Handler
MDIO_Int_Handler:
  b .

  .thumb_func
  .weak DMA_MDIO_TX_Int_Handler
DMA_MDIO_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_MDIO_RX_Int_Handler
DMA_MDIO_RX_Int_Handler:
  b .

  .thumb_func
  .weak GP_Tmr0_Int_Handler
GP_Tmr0_Int_Handler:
  b .

  .thumb_func
  .weak GP_Tmr1_Int_Handler
GP_Tmr1_Int_Handler:
  b .

  .thumb_func
  .weak GP_Tmr3_Int_Handler
GP_Tmr3_Int_Handler:
  b .

  .thumb_func
  .weak GP_Tmr4_Int_Handler
GP_Tmr4_Int_Handler:
  b .

  .thumb_func
  .weak Flash_Int_Handler
Flash_Int_Handler:
  b .

  .thumb_func
  .weak UART0_Int_Handler
UART0_Int_Handler:
  b .

  .thumb_func
  .weak UART1_Int_Handler
UART1_Int_Handler:
  b .

  .thumb_func
  .weak SPI0_Int_Handler
SPI0_Int_Handler:
  b .

  .thumb_func
  .weak SPI1_Int_Handler
SPI1_Int_Handler:
  b .

  .thumb_func
  .weak SPI2_Int_Handler
SPI2_Int_Handler:
  b .

  .thumb_func
  .weak I2C0_Slave_Int_Handler
I2C0_Slave_Int_Handler:
  b .

  .thumb_func
  .weak I2C0_Master_Int_Handler
I2C0_Master_Int_Handler:
  b .

  .thumb_func
  .weak PLA0_Int_Handler
PLA0_Int_Handler:
  b .

  .thumb_func
  .weak PLA1_Int_Handler
PLA1_Int_Handler:
  b .

  .thumb_func
  .weak DMA_Err_Int_Handler
DMA_Err_Int_Handler:
  b .

  .thumb_func
  .weak SRAM_Err_Int_Handler
SRAM_Err_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI0_TX_Int_Handler
DMA_SPI0_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI0_RX_Int_Handler
DMA_SPI0_RX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI1_TX_Int_Handler
DMA_SPI1_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI1_RX_Int_Handler
DMA_SPI1_RX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI2_TX_Int_Handler
DMA_SPI2_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_SPI2_RX_Int_Handler
DMA_SPI2_RX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_UART0_TX_Int_Handler
DMA_UART0_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_UART0_RX_Int_Handler
DMA_UART0_RX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_UART1_TX_Int_Handler
DMA_UART1_TX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_UART1_RX_Int_Handler
DMA_UART1_RX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C0_STX_Int_Handler
DMA_I2C0_STX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C0_SRX_Int_Handler
DMA_I2C0_SRX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C0_M_Int_Handler
DMA_I2C0_M_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C1_STX_Int_Handler
DMA_I2C1_STX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C1_SRX_Int_Handler
DMA_I2C1_SRX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C1_M_Int_Handler
DMA_I2C1_M_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C2_STX_Int_Handler
DMA_I2C2_STX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C2_SRX_Int_Handler
DMA_I2C2_SRX_Int_Handler:
  b .

  .thumb_func
  .weak DMA_I2C2_M_Int_Handler
DMA_I2C2_M_Int_Handler:
  b .

  .thumb_func
  .weak DMA_ADC_Int_Handler
DMA_ADC_Int_Handler:
  b .

  .thumb_func
  .weak ADC_Int_Handler
ADC_Int_Handler:
  b .

  .thumb_func
  .weak DMA_Flash_Int_Handler
DMA_Flash_Int_Handler:
  b .

  .thumb_func
  .weak I2C1_Slave_Int_Handler
I2C1_Slave_Int_Handler:
  b .

  .thumb_func
  .weak I2C1_Master_Int_Handler
I2C1_Master_Int_Handler:
  b .

  .thumb_func
  .weak I2C2_Slave_Int_Handler
I2C2_Slave_Int_Handler:
  b .

  .thumb_func
  .weak I2C2_Master_Int_Handler
I2C2_Master_Int_Handler:
  b .

  .thumb_func
  .weak PLA2_Int_Handler
PLA2_Int_Handler:
  b .

  .thumb_func
  .weak PLA3_Int_Handler
PLA3_Int_Handler:
  b .

  .thumb_func
  .weak GP_Tmr2_Int_Handler
GP_Tmr2_Int_Handler:
  b .

  .thumb_func
  .weak LV1_Int_Handler
LV1_Int_Handler:
  b .

  .thumb_func
  .weak PWMTrip_Int_Handler
PWMTrip_Int_Handler:
  b .

  .thumb_func
  .weak PWM0_Int_Handler
PWM0_Int_Handler:
  b .

  .thumb_func
  .weak PWM1_Int_Handler
PWM1_Int_Handler:
  b .

  .thumb_func
  .weak PWM2_Int_Handler
PWM2_Int_Handler:
  b .

  .thumb_func
  .weak PWM3_Int_Handler
PWM3_Int_Handler:
  b .

  .thumb_func
  .weak PLL_Int_Handler
PLL_Int_Handler:
  b .


  .weak HF_OSC_Int_Handler
  .thumb_set HF_OSC_Int_Handler,Dummy_Handler

  .weak Sequencer_Int_Handler
  .thumb_set Sequencer_Int_Handler,Dummy_Handler

  .weak Comparator0_Int_Handler
  .thumb_set Comparator0_Int_Handler,Dummy_Handler

  .weak Comparator1_Int_Handler
  .thumb_set Comparator1_Int_Handler,Dummy_Handler

  .weak Comparator2_Int_Handler
  .thumb_set Comparator2_Int_Handler,Dummy_Handler

  .weak Comparator3_Int_Handler
  .thumb_set Comparator3_Int_Handler,Dummy_Handler

  .weak VDAC_Int_Handler
  .thumb_set VDAC_Int_Handler,Dummy_Handler

  /* add in S2 */
  .weak LVDIE_Int_Handler
  .thumb_set LVDIE_Int_Handler,Dummy_Handler

  .weak HVDIE_Int_Handler
  .thumb_set HVDIE_Int_Handler,Dummy_Handler

  .weak SPI_LVD2D_Int_Handler
  .thumb_set SPI_LVD2D_Int_Handler,Dummy_Handler

  .weak SPI_HVD2D_Int_Handler
  .thumb_set SPI_HVD2D_Int_Handler,Dummy_Handler

  .weak SPI_LV_TX_Int_Handler
  .thumb_set SPI_LV_TX_Int_Handler,Dummy_Handler

  .weak SPI_LV_RX_Int_Handler
  .thumb_set SPI_LV_RX_Int_Handler,Dummy_Handler

  .weak SPI_HV_TX_Int_Handler
  .thumb_set SPI_HV_TX_Int_Handler,Dummy_Handler

  .weak SPI_HV_RX_Int_Handler
  .thumb_set SPI_HV_RX_Int_Handler,Dummy_Handler

  .weak DMA_TRIG0_Int_Handler
  .thumb_set DMA_TRIG0_Int_Handler,Dummy_Handler

  .weak DMA_TRIG1_Int_Handler
  .thumb_set DMA_TRIG1_Int_Handler,Dummy_Handler

  .weak DMA_SW0_Int_Handler
  .thumb_set DMA_SW0_Int_Handler,Dummy_Handler

  .weak DMA_SW1_Int_Handler
  .thumb_set DMA_SW1_Int_Handler,Dummy_Handler

  .weak DMA_CACHE_Int_Handler
  .thumb_set DMA_CACHE_Int_Handler,Dummy_Handler

  .weak DMA_DIGCOMP_Int_Handler
  .thumb_set DMA_DIGCOMP_Int_Handler,Dummy_Handler



  .weak UnUsed_Handler
  .thumb_set UnUsed_Handler,Dummy_Handler

  .thumb_func
  .weak GPIO_INTA_Int_Handler
GPIO_INTA_Int_Handler:
  b .

  .thumb_func
  .weak GPIO_INTB_Int_Handler
GPIO_INTB_Int_Handler:
  b .

  /* add in S2 end */

#endif

/*****************************************************************************
 * Vector Table                                                              *
 *****************************************************************************/

  .section .vectors, "ax"
  .align 0
  .global _vectors
  .extern __stack_end__
#ifdef STARTUP_FROM_RESET
  .extern Reset_Handler
#endif

_vectors:
  .word __stack_end__
#ifdef STARTUP_FROM_RESET
  .word Reset_Handler
#else
  .word Reset_Wait
#endif
  .word NMI_Handler
  .word HardFault_Handler
  .word Dummy_Handler /* Memory Management Fault */
  .word Dummy_Handler /* Bus Fault */
  .word Dummy_Handler /* Usage Fault */
  .word 0 /* Reserved */
  .word 0 /* Reserved */
  .word 0 /* Reserved */
  .word 0 /* Reserved */
  .word SVC_Handler
  .word Dummy_Handler /* Debug Monitor */
  .word 0 /* Reserved */
  .word PendSV_Handler
  .word SysTick_Handler
  .word WakeUp_Int_Handler
  .word Ext_Int0_Handler
  .word Ext_Int1_Handler
  .word Ext_Int2_Handler
  .word Ext_Int3_Handler
  .word Ext_Int4_Handler
  .word Ext_Int5_Handler
  .word Ext_Int6_Handler
  .word Ext_Int7_Handler
  .word Ext_Int8_Handler
  .word Ext_Int9_Handler
  .word WDog_Tmr_Int_Handler
  .word GP_Tmr0_Int_Handler
  .word GP_Tmr1_Int_Handler
  .word GP_Tmr2_Int_Handler
  .word GP_Tmr3_Int_Handler
  .word GP_Tmr4_Int_Handler
  .word MDIO_Int_Handler
  .word Flash_Int_Handler
  .word UART0_Int_Handler
  .word UART1_Int_Handler
  .word SPI0_Int_Handler
  .word SPI1_Int_Handler
  .word SPI2_Int_Handler
  .word I2C0_Slave_Int_Handler
  .word I2C0_Master_Int_Handler
  .word I2C1_Slave_Int_Handler
  .word I2C1_Master_Int_Handler
  .word I2C2_Slave_Int_Handler
  .word I2C2_Master_Int_Handler
  .word PLA0_Int_Handler
  .word PLA1_Int_Handler
  .word PLA2_Int_Handler
  .word PLA3_Int_Handler
  .word PWMTrip_Int_Handler
  .word PWM0_Int_Handler
  .word PWM1_Int_Handler
  .word PWM2_Int_Handler
  .word 0 /* Reserved */
  .word SRAM_Err_Int_Handler
  .word DMA_Err_Int_Handler
  .word DMA_SPI0_TX_Int_Handler
  .word DMA_SPI0_RX_Int_Handler
  .word DMA_SPI1_TX_Int_Handler
  .word DMA_SPI1_RX_Int_Handler
  .word DMA_SPI2_TX_Int_Handler
  .word DMA_SPI2_RX_Int_Handler
  .word DMA_UART0_TX_Int_Handler
  .word DMA_UART0_RX_Int_Handler
  .word DMA_UART1_TX_Int_Handler
  .word DMA_UART1_RX_Int_Handler
  .word DMA_I2C0_STX_Int_Handler
  .word DMA_I2C0_SRX_Int_Handler
  .word DMA_I2C0_M_Int_Handler
  .word DMA_I2C1_STX_Int_Handler
  .word DMA_I2C1_SRX_Int_Handler
  .word DMA_I2C1_M_Int_Handler
  .word DMA_I2C2_STX_Int_Handler
  .word DMA_I2C2_SRX_Int_Handler
  .word DMA_I2C2_M_Int_Handler
  .word DMA_MDIO_TX_Int_Handler
  .word DMA_MDIO_RX_Int_Handler
  .word DMA_Flash_Int_Handler
  .word DMA_ADC_Int_Handler
  .word PLL_Int_Handler
  .word HF_OSC_Int_Handler
  .word ADC_Int_Handler
  .word Sequencer_Int_Handler
  .word Comparator0_Int_Handler
  .word Comparator1_Int_Handler
  .word Comparator2_Int_Handler
  .word Comparator3_Int_Handler
  .word VDAC_Int_Handler 
  //.word LVDIE_Int_Handler/* add in S2 */
  //.word HVDIE_Int_Handler
  //.word SPI_LVD2D_Int_Handler
  //.word SPI_HVD2D_Int_Handler
  //.word SPI_LV_TX_Int_Handler
  //.word SPI_LV_RX_Int_Handler
  //.word SPI_HV_TX_Int_Handler
  //.word SPI_HV_RX_Int_Handler
  //.word DMA_TRIG0_Int_Handler
  //.word DMA_TRIG1_Int_Handler
  //.word DMA_SW0_Int_Handler
  //.word DMA_SW1_Int_Handler
  //.word DMA_CACHE_Int_Handler
  //.word DMA_DIGCOMP_Int_Handler
  //.word GPIO_INTA_Int_Handler 
  //.word GPIO_INTB_Int_Handler 
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  //.word UnUsed_Handler
  /* add in S2 end */

_vectors_end:
  .word 0x01020101 /*version Major/Minor/BuildNum*/
  .word 0x20171103
#ifdef VECTORS_IN_RAM
  .section .vectors_ram, "ax"
  .align 0
  .global _vectors_ram

_vectors_ram:
  .space _vectors_end - _vectors, 0
#endif
