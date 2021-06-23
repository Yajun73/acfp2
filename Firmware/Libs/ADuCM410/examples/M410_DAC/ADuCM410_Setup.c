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

#include "DacLib.h"
#include "ClkLib.h"

/*
   User can change following cofiguraion according to application
*/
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

DAC_SETUP_t gDACSetup = 
{
    // DAC0
    .dacChan[0] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000,
    },

    // DAC1
    .dacChan[1] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC2
    .dacChan[2] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC3
    .dacChan[3] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },
    
    // DAC4
    .dacChan[4] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC5
    .dacChan[5] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC6
    .dacChan[6] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC7
    .dacChan[7] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC8
    .dacChan[8] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1,
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC9
    .dacChan[9] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC10
    .dacChan[10] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC11
    .dacChan[11] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },
};

