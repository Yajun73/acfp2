/*!
 *****************************************************************************
 * @file:   ADuCM410_Setup.c
 * @brief:  setup for ADuCM410
 *-----------------------------------------------------------------------------
 *
Copyright (c) 2013-2018 Analog Devices, Inc. All Rights Reserved.

This software is proprietary to Analog Devices, Inc. and its licensors.
By using this software you agree to the terms of the associated
Analog Devices Software License Agreement.
 ******************************************************************************/
#include "ClkLib.h"
#include "IntLib.h"


CLK_SETUP_t gClkSetup = 
{
   //--------- configuration ---------
   .pllEn = 1,
   .rootClkMux = ENUM_CLOCK_CLKCON0_CLKMUX_SPLL,
   .analogClkMux = ENUM_CLOCK_CLKCON0_ANACLKMUX_HFOSC,
    

//-----------------Clock Divider -------------   
   .hclkDiv = ENUM_CLOCK_CLKCON1_CDHCLK_DIV1,
   .pclk0Div = ENUM_CLOCK_CLKCON1_CDPCLK0_DIV8,
   .pclk1Div = ENUM_CLOCK_CLKCON1_CDPCLK1_DIV8,
    
   .clockOff = 0x00000000,  //all clock on

   //---------Interrupt------------
   .pllIntEn = 0,    //0 - disalbe interrrupt related to PLL

   //-------TEST CLOCK -------
   .clkOutput = ENUM_CLOCK_CLKCON0_CLKOUT_B1_PCLK,
};

EXINT_SETUP_Type gExIntSetup = 
{
   .exIntChan[0] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq0
   .exIntChan[1] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq1
   .exIntChan[2] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_FALL, 
                    .irqEn = 1}, //Enable irq2
   .exIntChan[3] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq3 
   .exIntChan[4] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq4
   .exIntChan[5] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq5
   .exIntChan[6] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq6
   .exIntChan[7] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq7 
   .exIntChan[8] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq8
   .exIntChan[9] = {.irqMode = ENUM_ALWAYS_ON_EI0CFG_IRQ0MDE_RISE, 
                    .irqEn = 0}, //disable irq9 
};
