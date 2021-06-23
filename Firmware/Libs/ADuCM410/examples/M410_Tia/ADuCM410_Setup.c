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

#include "AdcLib.h"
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

/*
   User can change following cofiguraion according to application
*/
ADC_SETUP_t gAdcSetup = 
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 0, //no DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  //edge trigger if ADC conversion triggered by GPIO
   .timerTrigConv = 0,  //ADC conversion not triggered by timer event 
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
   .cnvFreqHighDiv = 160,   //conversion frequency = ADC clock/16
   .cnvFreqLowDiv = 1600,     //conversion frequency = ADC clock/160
   .bypassPChanPreBuf = 0, //bypass P channel precharge buffer
   .bypassNChanPreBuf = 0, //bypass N channel precharge buffer
//------------ sequnce ---------
   .seqInterval = 255,  //run sequence once
   .seqEn = 0,       //enable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 1, //enable ADC conversion interrupt
   .seqIntEn = 0, //disable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};

//PGA working as TIA
PGA_SETUP_t gPgaSetup = 
{
   .vcm200BufPwrDown0 = 1,//200 mV VCM buffer0 enabled
   .vcm200BufPwrDown1 = 1,//200 mV VCM buffer1 enabled
	.bypassExtCap0 = 1,	//bypass cap that used as LPF for PGA output
	.bypassExtCap1 = 1,	//bypass cap that used as LPF for PGA output
   .pgaChxSetup[0] = {.pgaPwrDown=0,		//power PGA		
							.workAsTia = 1,	
							.tiaGain = ENUM_PGA_PGA0CON_TIAGAIN_RES5K,
							.tiaBias = ENUM_PGA_PGA0CON_TIAVDACSEL_VDAC8SEL,
							//configuration below can be ignored because working in TIA
							.pgaMode=ENUM_PGA_PGA0CON_PGAMODE_DCCOUPLE, 	//DC couple mode
							.pgaGain=ENUM_PGA_PGA0CON_PGAGAIN_GAIN1,		//PGA gain = 2
							.vcm1_25VBufPwrDown=1,		//power up 1.2V buffer
							.sinkDriveImprove = 0,	//normal mode, sink current ability is under 1mA
							.chopDis = 0,	//Enable chop
							},
	.pgaChxSetup[1] = {.pgaPwrDown=0,		//power PGA		
							.workAsTia = 1,
							.tiaGain = ENUM_PGA_PGA0CON_TIAGAIN_RES5K,
							.tiaBias = ENUM_PGA_PGA0CON_TIAVDACSEL_VDAC8SEL,
							//configuration below can be ignored because working in TIA
							.pgaMode=ENUM_PGA_PGA0CON_PGAMODE_DCCOUPLE, 	//DC couple mode
							.pgaGain=ENUM_PGA_PGA0CON_PGAGAIN_GAIN2,		//PGA gain = 2
							.vcm1_25VBufPwrDown=1,		//power up 1.2V buffer
							.sinkDriveImprove = 0,	//normal mode, sink current ability is under 1mA
							.chopDis = 0,	//Enable chop
							},
	.pgaChxSetup[2] = {.pgaPwrDown=0,		//power PGA		
							.workAsTia = 1,	
							.tiaGain = ENUM_PGA_PGA0CON_TIAGAIN_RES5K,
							.tiaBias = ENUM_PGA_PGA0CON_TIAVDACSEL_VDAC8SEL,
							//configuration below can be ignored because working in TIA
							.pgaMode=ENUM_PGA_PGA0CON_PGAMODE_DCCOUPLE, 	//DC couple mode
							.pgaGain=ENUM_PGA_PGA0CON_PGAGAIN_GAIN2,		//PGA gain = 2
							.vcm1_25VBufPwrDown=1,		//power up 1.2V buffer
							.sinkDriveImprove = 0,	//normal mode, sink current ability is under 1mA
							.chopDis = 0,	//Enable chop
							},
	.pgaChxSetup[3] = {.pgaPwrDown=0,		//power PGA		
							.workAsTia = 1,	
							.tiaGain = ENUM_PGA_PGA0CON_TIAGAIN_RES5K,
							.tiaBias = ENUM_PGA_PGA0CON_TIAVDACSEL_VDAC8SEL,
							//configuration below can be ignored because working in TIA
							.pgaMode=ENUM_PGA_PGA0CON_PGAMODE_DCCOUPLE, 	//DC couple mode
							.pgaGain=ENUM_PGA_PGA0CON_PGAGAIN_GAIN2,		//PGA gain = 2
							.vcm1_25VBufPwrDown=1,		//power up 1.2V buffer
							.sinkDriveImprove = 0,	//normal mode, sink current ability is under 1mA
							.chopDis = 0,	//Enable chop
							},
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
        .data = 0x04000FFF,
    },

    // DAC1
    .dacChan[1] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x04000000, 
    },

    // DAC2
    .dacChan[2] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x04000000, 
    },

    // DAC3
    .dacChan[3] =
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1,
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },
    
    // DAC4
    .dacChan[4] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC5
    .dacChan[5] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1,
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC6
    .dacChan[6] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC7
    .dacChan[7] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x08000000, 
    },

    // DAC8
    .dacChan[8] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 0, // DAC Top enable
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x0FFF0FFF,
    },

    // DAC9
    .dacChan[9] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x04000000, 
    },

    // DAC10
    .dacChan[10] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x04000000, 
    },

    // DAC11
    .dacChan[11] = 
    {
        .driveAblityEn = ENUM_DAC_DACCON_N__DRV_NORMAL, // drive ability normal
        .powerDown = 1, 
        .fullScale = ENUM_DAC_DACCON_N__FSLVL_OUT2P5, // DAC fullscale is 2.5V
        .dataClear = ENUM_DAC_DACCON_N__EN_CLEAROFF, // DAC data normal input
        // data[27:16] -- 0x800(12-bit DAC data), data[15:12] -- 0x00(4-bit DAC data), 
        .data = 0x04000000, 
    },
};




