
#include "util_abc_dma.h"
#include <arm_math.h>

#if ABC_GPT
uint16_t vga_debug_gain = VGA_DEBUG_GAIN_VAL;
#else

ABC_DATA_BUF_t gAbcDataBuf __attribute__((section(".state_hitless"))) = {0};
ABC_CTRL_PARA_t gAbcCtrlPara __attribute__((section(".state_hitless"))) = {0};
ABC_DMA_CTRL_PARA_t gAbcDmaCtrlPara __attribute__((section(".state_hitless"))) = {0};
uint16_t vga_debug_gain = VGA_DEBUG_GAIN_VAL;


#if IRQ_TIME_MEASURE
uint64_t time_ticks_in_isr = 0;
uint64_t ticks_used_DMA_TRIG0_Int_Handler = 0;
uint64_t ticks_used_DMA_ADC_Int_Handler = 0;
uint64_t ticks_used_GP_Tmr1_Int_Handler = 0;
#endif

DMA_SETUP_t gDmaSetup =
{
    .chanEn = TIMERPLA0_B|ADC_B,   //enable timer trigger and ADC
    .chanMask = 0, //no mask
    .useAlt = 0,   //use primary structure
    .priority = 0, //use defualt priority based on channel number
    .byteSwap = 0, //no byte swap
    .srcAddrDec = 0,  //no decreament
    .dstAddrDec = 0,  //no decreament
            //pointer to DMA channel description
    .pDmaChxDesc = NULL, //if NULL, it will be initialized in setup function
};

ADC_SETUP_t gDmaAdcSetup = 
{
   .adcPwrDown = 0,  //power up ADC
   .dmaEnForNonSeq = 1, //DMA for non-sequence mode
   .dmaEnForSeq = 0, //no DMA for sequnce mode  
   .pinMode = ENUM_ADC_ADCCON_PINMOD_PIN_EDGE,  
   .timerTrigConv = 1,  //ADC conversion triggered by timer event 
   .osr = ENUM_ADC_ADCCON_OSR_OSR_NS1, //no oversample
   .cnvFreqHighDiv = 64,   //conversion frequency = ADC clock(32M)
   .cnvFreqLowDiv = 400,     //conversion frequency = ADC clock(32M)
   .bypassPChanPreBuf = 0, //P channel precharge buffer
   .bypassNChanPreBuf = 0, //N channel precharge buffer
//------------ sequnce ---------
   .seqInterval = 255,  //run sequence once
   .seqEn = 0,       //enable sequence
//---------- Interrupt setup -------
   .CnvIntEn = 0, //disable ADC conversion interrupt
   .seqIntEn = 0, //disable sequence interrupt
   .refBufPwrDown = 0,  //reference buffer power up
};

#if IIR_ORDER
ABC_FILTER_COEFF_t gParentDemodFilterCoeff = 
{
    {1,0,-1,0,0},	
    {1,-1.92383563,0.97699557,0,0},
    0.01150221,
};
ABC_FILTER_COEFF_t gChildDemodFilterCoeff = 
{
    // {1,0,-1},	
    // {1,-1.76682737,0.97699557},
    // 0.01150221,
    {1,0,-2,0,1},
    {1.0, -3.79293508,  5.55582752, -3.71570323,  0.95969474},
    0.00020728,
};

#else

#if FS_100K_P10K_C7K

//7.143kHz, 2.857kHz, 10kHz
ABC_FILTER_COEFF_t gChildDemodFilterCoeff = 
{
    {1,0,-1},
    {1, -1.77043355,  0.96472485},
    0.01763758,

};

ABC_FILTER_COEFF_t gParentDemodFilterCoeff = 
{
    {1,0,-1},	
    {1, -1.58837772, 0.96299405},
    0.01850297,

};

#elif FS_22K_P1p8K_C1p1K
//fs: 22.32k, Freq_P = 22.32k/12= 1.86k, Freq_I =22.32k/20=1.116k, Freq_Q = 22.32k/30=0.744k
ABC_FILTER_COEFF_t gChildDemodFilterCoeff = 
{
    {1,0,-1},
    {1, -1.87866787,  0.97517945},
    0.01241028,

};

ABC_FILTER_COEFF_t gParentDemodFilterCoeff = 
{
    {1,0,-1},	
    {1, -1.70550746,  0.96906937},
    0.01546532,

};

#else
ABC_FILTER_COEFF_t gChildDemodFilterCoeff = 
{
    {1,0,-1},
    {1,-1.89406924,0.97699557},
    0.01150221,
};

ABC_FILTER_COEFF_t gParentDemodFilterCoeff = 
{
    // {1,0,-1},	
    // {1,-1.92383563,0.97699557},
    // 0.01150221,
    {1,0,-1},	
    {1, -1.7668205,  0.97699521}, 
    0.01150239,
};
#endif
#endif

ADI_DACx_TypeDef *PHASE_VDACs[6] = {
    pADI_DAC9,  // PH_XP_AC_DAC,   //DAC9/P5.1
    pADI_DAC5,  // PH_XI_AC_DAC,   //DAC5/P4.4
    pADI_DAC6,  // PH_XQ_AC_DAC,   //DAC6/P4.1
    pADI_DAC10, // PH_YP_AC_DAC,   //DAC10/P5.2
    pADI_DAC7,  // PH_YI_AC_DAC,   //DAC7/P4.2
    pADI_DAC8   // PH_YQ_AC_DAC,   //DAC8/P5.0
};

void AbcDma_ParamsInit(void)
{
    uint8_t ucChan = 0;
    uint16_t usAmp = 0;
    uint16_t usTheta = 0;

    for(ucChan = 0; ucChan < 6; ucChan++)
    {
        DacWr(PHASE_VDACs[ucChan],ABC_DITHER_OFFSET);
        // if ((PH_XP == ucChan) || (PH_YP == ucChan))
        // {
        //     usAmp = 10;
        //     usTheta = 0;
        // }
        // else
        // {
        //     usAmp = 10;
        //     usTheta = 195;
        // }

        // gAbcCtrlPara.usDitherAmp_aval[ucChan] = usAmp;
        // gAbcCtrlPara.usDemodTheta[ucChan] = usTheta;
        // gAbcCtrlPara.usDitherAmp_dval[ucChan] = ABC_DITHER_AMP_TO_CODE(usAmp);
    }

    gAbcCtrlPara.ucDemodFilterDiscardIndex[0] = 3;
    gAbcCtrlPara.ucDemodFilterDiscardIndex[1] = 1; 

    #if ADC_ITER
    gAbcDmaCtrlPara.usDmaTxPingpongCnts = (uint16_t)(ABC_DATA_TOTAL_LEN/ABC_LCM_LEN);         //dma abc ping-pong counts, count for DMA_TRIG0_Int_Handler()
    gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_TOTAL_LEN;                                    //count for DMA_ADC_Int_Handler()
    #else
    gAbcDmaCtrlPara.usDmaTxPingpongCnts = (uint16_t)(ABC_DATA_LEN/ABC_LCM_LEN);         //dma abc ping-pong counts, count for DMA_TRIG0_Int_Handler()
    gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_LEN;                                    //count for DMA_ADC_Int_Handler()
    #endif
    gAbcDmaCtrlPara.ucDmaAdcChan = 2;                                                   //AC-IN: AIN2
    gAbcDmaCtrlPara.ucDmaAdcDone = 0;    
    dmadone_set(false);
}

// void AbcDma_Start(uint8_t ucAdcChl)
// {
//     AdcSetup(&gDmaAdcSetup);    //sequence -> dma
//     AdcPinSingleExt(ucAdcChl);	
//     AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);
//     GptGo(pADI_GPT0);
// }

// prepare the next arm dither data(gAbcDataBuf.uDitherSineTa[2])
void AbcDma_DitherConfig(uint8_t ucAbcChan)
{
    uint16_t usDataCnt = 0;  

    gAbcCtrlPara.ucCtrlChan = ucAbcChan;
    switch(ucAbcChan)
    {        
        case PH_XP:
        case PH_YP:                
            AbcDma_SinWaveData(gAbcDataBuf.ssISineTab,ABC_LCM_LEN,ABC_I_DIV,gAbcCtrlPara.usDitherAmp_dval[ucAbcChan],0);
            AbcDma_SinWaveData(gAbcDataBuf.ssQSineTab,ABC_LCM_LEN,ABC_Q_DIV,gAbcCtrlPara.usDitherAmp_dval[ucAbcChan],0);
            for(usDataCnt = 0; usDataCnt < ABC_LCM_LEN; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssISineTab[usDataCnt] + ABC_DITHER_OFFSET) <<16);
                gAbcDataBuf.uDitherSineTab[1][usDataCnt] = (uint32_t)((gAbcDataBuf.ssQSineTab[usDataCnt] + ABC_DITHER_OFFSET) <<16);
            } 
            break;

        case PH_XI:
        case PH_XQ:
        case PH_YI:
        case PH_YQ:             
            AbcDma_SinWaveData(gAbcDataBuf.ssISineTab,ABC_LCM_LEN,ABC_I_DIV,gAbcCtrlPara.usDitherAmp_dval[ucAbcChan],0);
            for(usDataCnt = 0; usDataCnt < ABC_LCM_LEN; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssISineTab[usDataCnt] + ABC_DITHER_OFFSET) << 16);
            }
            break;
    } 
}

//config dma-dac data source and dma-adc data destination, then start output
void AbcDma_Trigger(uint8_t ucAbcChan)
{
    AbcDma_DitherConfig(ucAbcChan);
    
    if (PH_XP == ucAbcChan)
    {
        AbcDma_DacDualInit(PHASE_VDACs[PH_XI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_XQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);     
    }
    else if (PH_YP == ucAbcChan)
    {
        AbcDma_DacDualInit(PHASE_VDACs[PH_YI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_YQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);   
    }
    else
    {
        AbcDma_DacSingleInit(PHASE_VDACs[ucAbcChan],gAbcDataBuf.uDitherSineTab[0],ABC_LCM_LEN);    
    }
    #if ADC_ITER
    AbcDma_AdcInit(gAbcDmaCtrlPara.ucDmaAdcChan,gAbcDataBuf.uAdcDataTab,ABC_DATA_TOTAL_LEN);  
    #else
    AbcDma_AdcInit(gAbcDmaCtrlPara.ucDmaAdcChan,gAbcDataBuf.uAdcDataTab,ABC_DATA_LEN);  
    #endif
    gAbcDmaCtrlPara.ucDmaAdcDone = 0;  
    // AbcDma_Start(gAbcDmaCtrlPara.ucDmaAdcChan); 
    AdcSetup(&gDmaAdcSetup);    //single -> dma
    // AdcPinSingleExt(gAbcDmaCtrlPara.ucDmaAdcChan);	// already config in AbcDma_AdcInit()
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);                //pla as source of DMA-ADC
    GptGo(pADI_GPT0);                                   //gpto as source of pla
      
    dmadone_set(false);
}

void AbcDma_DitherAmpSet(uint8_t ucChan, uint16_t usAmp_aval)
{
    gAbcCtrlPara.usDitherAmp_aval[ucChan] = usAmp_aval;
    gAbcCtrlPara.usDitherAmp_dval[ucChan] = ABC_DITHER_AMP_TO_CODE(usAmp_aval);
}

uint16_t  AbcDma_DitherAmpGet(uint8_t ucChan)
{
    return gAbcCtrlPara.usDitherAmp_aval[ucChan];
}

//genarator sine wave
void AbcDma_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(sin(2 * PI * i / fDivlen + PI * usTheta /180.0) * usDitherAmp_dval));
    }
}

//genarator cosine wave
void AbcDma_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(cos(2 * PI * i / fDivlen + PI * usTheta /180.0) * usDitherAmp_dval));
    }
}

void AbcDma_change_theta(float fDivlen, uint16_t usTheta, uint16_t usDatalen) {
    for(uint8_t j = 1; j < usDatalen + 1; j++)
    {
        float angel = 2 * PI * j / fDivlen + 1.0f * usTheta / 360 * 2 * PI;
        gAbcDataBuf.ssLoSineTab[j-1] = arm_sin_f32(angel);
        gAbcDataBuf.ssLoCosineTab[j-1] = arm_cos_f32(angel);
    }
}

float real_gain(float vga_with_gain, float gain) {
    return (0.392f*vga_with_gain + 1.0f)/(0.392f*vga_with_gain/gain + 1.0f);
}
float gain_ratio(float vga_with_gain, float gain) {
    if (VGA_DEBUG_GAIN_OLDVAL == gain) {
        return 1.0f;
    }
    float ratio = real_gain(vga_with_gain, gain)/ real_gain(vga_with_gain/gain * VGA_DEBUG_GAIN_OLDVAL, VGA_DEBUG_GAIN_OLDVAL);
    return ratio;
}
//calculate demod data
void AbcDma_DemodCalc(uint8_t ucAbcChan,float *pDemodBuff)
{
    #if IIR_ORDER
    uint8_t order = 5;
    #endif
    float fCalcTempSine = 0.0;
    float fCalcTempCosine = 0.0;    
    float fLoSignalDiv = 0.0;
    // uint16_t vga_gain = 1;  //except vga_base
    float vga_gain = 1.0f;
    float demodCalcFactor = DEMODCALCFACTOR_DEFAULT1;
    ABC_FILTER_COEFF_t *pAbcFilterCoeff_t;
    switch(ucAbcChan)
    {
        case PH_XP:
            pAbcFilterCoeff_t = &gParentDemodFilterCoeff;
            fLoSignalDiv = ABC_P_DIV;
            demodCalcFactor = demodCalcFactor_parent();
            // vga_gain = VGA_RATIO * vga_debug_gain;  //except vga_base
            vga_gain = VGA_RATIO * VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_parent(), vga_debug_gain); //compatible with VGA_DEBUG_GAIN_OLDVAL 8
            #if IIR_ORDER
            order =3;
            #endif
            break;           
        case PH_YP:
            pAbcFilterCoeff_t = &gParentDemodFilterCoeff;
            fLoSignalDiv = ABC_P_DIV;
            demodCalcFactor = demodCalcFactor_parent();
            // vga_gain = VGA_RATIO * vga_debug_gain;
            vga_gain = VGA_RATIO * VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_parent(), vga_debug_gain);
            #if IIR_ORDER
            order =3;
            #endif
            break;
        case PH_XI:
            fLoSignalDiv = ABC_I_DIV;
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;
            demodCalcFactor = demodCalcFactor_child();
            // vga_gain = vga_debug_gain;  
            vga_gain = VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_child(), vga_debug_gain);       
            #if IIR_ORDER
            order =5;
            #endif
            break;            
        case PH_XQ: 
            fLoSignalDiv = ABC_I_DIV; 
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;
            demodCalcFactor = demodCalcFactor_child(); 
            // vga_gain = vga_debug_gain;
            vga_gain = VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_child(), vga_debug_gain);     
            #if IIR_ORDER
            order =5;
            #endif       
            break;  
        case PH_YI: 
            fLoSignalDiv = ABC_I_DIV;
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;  
            demodCalcFactor = demodCalcFactor_child();
            // vga_gain = vga_debug_gain;
            vga_gain = VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_child(), vga_debug_gain);     
            #if IIR_ORDER
            order =5;
            #endif
            break;  
        case PH_YQ:
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;
            demodCalcFactor = demodCalcFactor_child();
            fLoSignalDiv = ABC_I_DIV;
            // vga_gain = vga_debug_gain;
            vga_gain = VGA_DEBUG_GAIN_OLDVAL * gain_ratio(vga_child(), vga_debug_gain);     
            #if IIR_ORDER
            order =5;
            #endif
            break;           
    }

    // AbcDma_SinWaveData(gAbcDataBuf.ssLoSineTab,ABC_LCM_LEN,fLoSignalDiv,1,gAbcCtrlPara.usDemodTheta[ucAbcChan]);
    // AbcDma_CosineWaveData(gAbcDataBuf.ssLoCosineTab,ABC_LCM_LEN,fLoSignalDiv,1,gAbcCtrlPara.usDemodTheta[ucAbcChan]);
    AbcDma_change_theta(fLoSignalDiv, gAbcCtrlPara.usDemodTheta[ucAbcChan], ABC_LCM_LEN);
    
    #if ADC_ITER
    static uint32_t adcdata[ABC_DATA_LEN];
    memset(adcdata, 0, sizeof(adcdata));
    for(uint16_t i = 0; i < ABC_DATA_TOTAL_LEN; i++)
    {		
        gAbcDataBuf.uAdcDataTab[i] = gAbcDataBuf.uAdcDataTab[i] >> 4;
        adcdata[i%ABC_DATA_LEN] +=gAbcDataBuf.uAdcDataTab[i];
    }
    for(uint16_t i = 0; i < ABC_DATA_LEN; i++)
    {		
        adcdata[i] = adcdata[i]/ABC_ADC_ITER_NUM;
    }
    memset(gAbcDataBuf.uAdcDataTab, 0, sizeof(gAbcDataBuf.uAdcDataTab));
    memcpy(gAbcDataBuf.uAdcDataTab, adcdata, sizeof(adcdata));

    #else

    for(uint16_t i = 0; i < ABC_DATA_LEN; i++)
    {		
        gAbcDataBuf.uAdcDataTab[i] = gAbcDataBuf.uAdcDataTab[i] >> 4;
    }
    #endif
    //calc demod average tab
    memset(gAbcDataBuf.usDemodTab, 0, sizeof(gAbcDataBuf.usDemodTab));
    for (uint16_t j =0; j< ABC_DATA_LEN; j++) {
        gAbcDataBuf.usDemodTab[j % ABC_LCM_LEN] += gAbcDataBuf.uAdcDataTab[j];
    }
    
    float adc_mean;
    int length = ABC_LCM_LEN;
    int _demod_iter = ABC_DATA_LEN/ABC_LCM_LEN;
    arm_mean_f32(gAbcDataBuf.usDemodTab, length, &adc_mean);

    for (uint16_t j = 0; j < length; j++) {
        gAbcDataBuf.usDemodTab[j] -= adc_mean;
        gAbcDataBuf.usDemodTab[j] /= _demod_iter;
    }

    #if IIR_ORDER
    AbcDma_Filter_order(pAbcFilterCoeff_t,gAbcDataBuf.uAdcDataTab,gAbcDataBuf.fAdcCalcTab,ABC_DATA_LEN, order);
    #else
    AbcDma_Filter(pAbcFilterCoeff_t,gAbcDataBuf.uAdcDataTab,gAbcDataBuf.fAdcCalcTab,ABC_DATA_LEN);
    #endif

    #if ABC_DEBUG //tab 1080 points
    for (uint16_t j =0; j< ABC_DATA_LEN; j++) {
        
        if(demod_copy_get() && ucAbcChan == demod_tab_ph_get()) {
            uint16_t temp = gAbcDataBuf.uAdcDataTab[j];
            memcpy(demod_copy_adc_buff() + 2*j, &temp, 2);
            memcpy(demod_copy_filter_buff() + 4*j, &gAbcDataBuf.fAdcCalcTab[j], 4);
        }
        
    }
    #endif

    #if PARENT_NON_IIR

    if(0 == ucAbcChan || 3 == ucAbcChan) {
        //calc demod sine cosine
        static float results[ABC_LCM_LEN];
        arm_mult_f32(gAbcDataBuf.usDemodTab, gAbcDataBuf.ssLoSineTab, results, length);
        for (int i = 0; i < length; i++) {
            fCalcTempSine += results[i];
        }
        arm_mult_f32(gAbcDataBuf.usDemodTab, gAbcDataBuf.ssLoCosineTab, results, length);
        for (int i = 0; i < length; i++) {
            fCalcTempCosine += results[i];
        }
        pDemodBuff[TYPE_SINE] = fCalcTempSine * demodCalcFactor / (vga_gain * ABC_LCM_LEN);
        pDemodBuff[TYPE_COSINE] = fCalcTempCosine * demodCalcFactor / (vga_gain * ABC_LCM_LEN);

    } else {
    
    #endif
        for(uint16_t i = gAbcCtrlPara.ucDemodFilterDiscardIndex[0] * ABC_LCM_LEN; i < (ABC_DATA_LEN - gAbcCtrlPara.ucDemodFilterDiscardIndex[1] * ABC_LCM_LEN); i++)
        {
            fCalcTempSine = fCalcTempSine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoSineTab[i % ABC_LCM_LEN];
            fCalcTempCosine = fCalcTempCosine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoCosineTab[i % ABC_LCM_LEN];
        }
        // static float fbuf[ABC_LCM_LEN];
        // int start_pos = gAbcCtrlPara.ucDemodFilterDiscardIndex[0] * ABC_LCM_LEN;
        // int block_siz = ABC_LCM_LEN;
        // int block_num = (int)(ABC_DATA_LEN/ABC_LCM_LEN) - gAbcCtrlPara.ucDemodFilterDiscardIndex[0]- gAbcCtrlPara.ucDemodFilterDiscardIndex[1];
        // for (int block = 0; block < block_num; block++) {
        //     for (int i = 0; i < block_siz; i++) fbuf[i] = gAbcDataBuf.fAdcCalcTab[start_pos + block*block_siz + i];
        //     arm_mult_f32(fbuf, gAbcDataBuf.ssLoSineTab, results, block_siz);
        //     for (int i = 0; i < block_siz; i++) fCalcTempSine += results[i];
        //     arm_mult_f32(fbuf, gAbcDataBuf.ssLoCosineTab, results, block_siz);
        //     for (int i = 0; i < block_siz; i++) fCalcTempCosine += results[i];
        // }
        pDemodBuff[TYPE_SINE] = fCalcTempSine * demodCalcFactor / (vga_gain*(ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1]) * ABC_LCM_LEN));
        pDemodBuff[TYPE_COSINE] = fCalcTempCosine * demodCalcFactor / (vga_gain*(ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1]) * ABC_LCM_LEN));
    
    #if PARENT_NON_IIR
    }
    #endif
    
    #if ABC_DEBUG

    #if GRAB_ABNORMAL_DEMOD
    bool abnomal_demod = abs(pDemodBuff[TYPE_SINE])>500 || abs(pDemodBuff[TYPE_COSINE])>500;

    if(demod_copy_get() && ucAbcChan == demod_tab_ph_get() && abnomal_demod) {
    #else
    if(demod_copy_get() && ucAbcChan == demod_tab_ph_get()) {
    #endif
        memcpy(demod_copy_filter_buff(), &pDemodBuff[TYPE_SINE], 4);
        memcpy(demod_copy_filter_buff()+4, &pDemodBuff[TYPE_COSINE], 4);
        demod_copy_set(false);
    }
    #endif
}

#if IIR_ORDER
void AbcDma_Filter_order(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen, uint8_t order)
{
    uint16_t i = 0;

    if( order ==3 ) {
        pDst[0] = 0;
        pDst[1] = 0;

    } else {
        pDst[0] = 0;
        pDst[1] = 0;
        pDst[2] = 0;
        pDst[3] = 0;

    }


    float *pfNum = pAbcFilterCoeff_t->fNum;
    float *pfDen = pAbcFilterCoeff_t->fDen;
    float *pfGain = &pAbcFilterCoeff_t->fGain;
    if( order ==3 ) {
        for(i = 2; i < usLen; i++)
        {
            pDst[i] = ((*pfGain) * (pfNum[0] * pSrc[i] + pfNum[1] * pSrc[i-1] + pfNum[2] * pSrc[i-2])
                        - pfDen[1]*pDst[i-1] - pfDen[2] * pDst[i-2])/pfDen[0];
        }
    } else {
        for(i=4 ; i < usLen; i++)
        {
            pDst[i] = ((*pfGain) * (pfNum[0] * pSrc[i] + pfNum[1] * pSrc[i-1] + pfNum[2] * pSrc[i-2]+ pfNum[3] * pSrc[i-3]+ pfNum[4] * pSrc[i-4])
                        - pfDen[1]*pDst[i-1] - pfDen[2] * pDst[i-2]- pfDen[3] * pDst[i-3]- pfDen[4] * pDst[i-4])/pfDen[0];
        }
    }
}
#else
//2nd order IIR bandpass filter
void AbcDma_Filter(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen)
{
    uint16_t i = 0;
    
    pDst[0] = 0;
    pDst[1] = 0;

    float *pfNum = pAbcFilterCoeff_t->fNum;
    float *pfDen = pAbcFilterCoeff_t->fDen;
    float *pfGain = &pAbcFilterCoeff_t->fGain;

    for(i = 2; i < usLen; i++)
    {
        pDst[i] = ((*pfGain) * (pfNum[0] * pSrc[i] + pfNum[1] * pSrc[i-1] + pfNum[2] * pSrc[i-2])
                    - pfDen[1]*pDst[i-1] - pfDen[2] * pDst[i-2])/pfDen[0];
    }
}
#endif


void AbcDma_DacSingleInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,uint16_t usDacDataLen)
{   
    gDmaSetup.chanEn = TIMERPLA0_B|ADC_B;
    DmaSetup(&gDmaSetup);

    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].srcEndPtr = (uint32_t)(&pDac1DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].destEndPtr = (uint32_t)(&pDacPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen - 1;  //<1024
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].srcEndPtr = (uint32_t)(&pDac1DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].destEndPtr = (uint32_t)(&pDacPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen - 1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    
    NVIC_EnableIRQ(DMA_TRIG0_IRQn);
    // NVIC_SetPriority(DMA_TRIG0_IRQn,3);

    // DioCfgPin(pADI_GPIO0,PIN5,P0_5_PLA3_OUT);
    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;//GPT and PLA DMA Request 0 enabled

    //element 3 setup, e3 = not e1 & PLA_CLK(Flip Flop)
    pADI_PLA->PLA_ELEM3 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1<<BITP_PLA_PLA_ELEM_N__MUX1) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX4_FF<<BITP_PLA_PLA_ELEM_N__MUX4)  \  
                                                    |(ENUM_PLA_PLA_ELEM_N__TBL_NOTB<<BITP_PLA_PLA_ELEM_N__TBL);
    pADI_PLA->PLA_CLK |= ENUM_PLA_PLA_CLK_BLOCK0_T0<<BITP_PLA_PLA_CLK_BLOCK0;  //PLA_CLK Select Timer0 for block0
    //element 1 setup, assign element 1 output = element 3 output
    pADI_PLA->PLA_ELEM1 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM3<<BITP_PLA_PLA_ELEM_N__MUX1) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                                                    |(ENUM_PLA_PLA_ELEM_N__TBL_B<<BITP_PLA_PLA_ELEM_N__TBL);

    pADI_PLA->PLA_IRQ0 = (BITM_PLA_PLA_IRQ0_IRQ0_EN|3);   //PLA IRQ0 Enabled, PLA IRQ0 Source Select = E3
    pADI_DMAREQ->REQ0SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//PLA DMA Request 0 Select, request from PLA_IRQ0(which PLA source to trigger a DMA via the TRIG0 channel)
    pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ0_EN; //PLA DMA Request 0 enabled
}

void AbcDma_DacDualInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,ADI_DACx_TypeDef *pDacPort2, uint32_t *pDac2DataBuff,uint16_t usDacDataLen)
{   
    gDmaSetup.chanEn = TIMERPLA0_B|TIMERPLA1_B|ADC_B;
    DmaSetup(&gDmaSetup);

    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].srcEndPtr = (uint32_t)(&pDac1DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].destEndPtr = (uint32_t)(&pDacPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen-1;
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].srcEndPtr = (uint32_t)(&pDac1DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].destEndPtr = (uint32_t)(&pDacPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen-1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].srcEndPtr = (uint32_t)(&pDac2DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].destEndPtr = (uint32_t)(&pDacPort2->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen-1;
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].srcEndPtr = (uint32_t)(&pDac2DataBuff[usDacDataLen-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].destEndPtr = (uint32_t)(&pDacPort2->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.n_minus_1 = usDacDataLen-1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    
    NVIC_EnableIRQ(DMA_TRIG0_IRQn);
    // NVIC_SetPriority(DMA_TRIG0_IRQn,3);

    //DioCfgPin(pADI_GPIO0,PIN5,P0_5_PLA3_OUT);
    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;//GPT and PLA DMA Request 0 enabled

    //element 3 setup, E3 = !E1 && PLA_CLK(Flip Flop)
    pADI_PLA->PLA_ELEM3 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1<<BITP_PLA_PLA_ELEM_N__MUX1) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX4_FF<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                            |(ENUM_PLA_PLA_ELEM_N__TBL_NOTB<<BITP_PLA_PLA_ELEM_N__TBL);
    pADI_PLA->PLA_CLK |= ENUM_PLA_PLA_CLK_BLOCK0_T0<<BITP_PLA_PLA_CLK_BLOCK0; //PLA_CLK Select Timer0 for block0
    //element 1 setup, assign element 1 output = element 3 output, E1 = E3
    pADI_PLA->PLA_ELEM1 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM3<<BITP_PLA_PLA_ELEM_N__MUX1) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                            |(ENUM_PLA_PLA_ELEM_N__TBL_B<<BITP_PLA_PLA_ELEM_N__TBL);

    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;    //GPT and PLA DMA Request 0 enabled
    pADI_PLA->PLA_IRQ0 = (BITM_PLA_PLA_IRQ0_IRQ0_EN|3);   //IRQ0 of PLA_IRQ0 Enabled, IRQ0 Source Select = E3, IRQ1 of PLA_IRQ0 disabled
    pADI_DMAREQ->REQ0SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 0, request from IRQ0 of PLA_IRQ0(which PLA source to trigger a DMA via the TRIG0 channel),
    //PLA_REQ0(means IRQ0 of PLA_IRQ0), PLA_REQ1(means IRQ1 of PLA_IRQ0), PLA_REQ2(means IRQ2 of PLA_IRQ1), PLA_REQ3(means IRQ3 of PLA_IRQ1)
    pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ0_EN; //PLA request 0 enabled

    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN1;    //GPT and PLA DMA Request 1 enabled
    // pADI_PLA->PLA_IRQ1 = (BITP_PLA_PLA_IRQ0_IRQ1_EN|3);   //request from PLA3, PLA_IRQ1 no used
    pADI_DMAREQ->REQ1SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 1, request from IRQ0 of PLA_IRQ0
// pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ1_EN; 
}

//adc sample from ucAdcChl to pAdcDataBuff
void AbcDma_AdcInit(uint8_t ucAdcChl, uint32_t *pAdcDataBuff, uint16_t usAdcDataLen)
{
    uint32_t uAdcRemainNum = 0;
    AdcPinSingleExt(ucAdcChl);    

    //PLA for ADC init, ADC conversion source from element3 output	
    pADI_PLA->PLA_ADC = BITM_PLA_PLA_ADC_CONVST_EN|(3<<BITP_PLA_PLA_ADC_CONVST_SRC);

    NVIC_EnableIRQ(DMA_ADC_IRQn);														//enable interrupt
    // NVIC_SetPriority(DMA_ADC_IRQn,1);

    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ADC_C].srcEndPtr = (uint32_t)(&(pADC_DATA->ADCDAT[ucAdcChl]));
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.r_power = 0;   //2^2, 4 byte each request

    if (usAdcDataLen <= 1024)
    {
        gDmaSetup.pDmaChxDesc[ADC_C].destEndPtr = (uint32_t)(&pAdcDataBuff[usAdcDataLen-1]);
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = usAdcDataLen -1;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_BASIC;
    }
    else    
    {
        uAdcRemainNum = usAdcDataLen - 1024;
        gDmaSetup.pDmaChxDesc[ADC_C].destEndPtr = (uint32_t)(&pAdcDataBuff[1023]);
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = 1023;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_WORD;   
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_NO;   
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].srcEndPtr = (uint32_t)(&(pADC_DATA->ADCDAT[ucAdcChl]));
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.r_power = 0;   //2^2, 4 byte each request	
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].destEndPtr = (uint32_t)(&pAdcDataBuff[usAdcDataLen-1]);
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.n_minus_1 = uAdcRemainNum - 1;	
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    }
    // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);					//ADC conversion triggered by Timer
}

// dma done for a cycle(ABC_LCM_LEN points output completed)
void DMA_TRIG0_Int_Handler(void)
{   
    #if IRQ_TIME_MEASURE
    uint64_t ticks_start= current_hrc_ticks();
    #endif
    if ((gAbcCtrlPara.ucCtrlChan == PH_XP) || (gAbcCtrlPara.ucCtrlChan == PH_YP))
    {
        DmaDesc *Desc0;
        DmaDesc *Desc1;
        if((gAbcDmaCtrlPara.ucDmaTxCnts%2) ==  0) //config alternate structure
        {
            Desc0 = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C]);
            Desc1 = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C]);
        }
        else
        {
            Desc0 = &(gDmaSetup.pDmaChxDesc[TIMERPLA0_C]);
            Desc1 = &(gDmaSetup.pDmaChxDesc[TIMERPLA1_C]);
        }    
        Desc0->ctrlCfg.Bits.n_minus_1 = ABC_LCM_LEN -1;   
        Desc0->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
        
        Desc1->ctrlCfg.Bits.n_minus_1 = ABC_LCM_LEN -1;   
        Desc1->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    }
    else
    {
        DmaDesc *Desc;
        if((gAbcDmaCtrlPara.ucDmaTxCnts % 2) ==  0) //config alternate structure
        {
            Desc = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C]);		
        }
        else
        {
            Desc = &(gDmaSetup.pDmaChxDesc[TIMERPLA0_C]);			
        }

        Desc->ctrlCfg.Bits.n_minus_1 = ABC_LCM_LEN-1;
        Desc->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    }

    gAbcDmaCtrlPara.ucDmaTxCnts++;
    if (gAbcDmaCtrlPara.ucDmaTxCnts == gAbcDmaCtrlPara.usDmaTxPingpongCnts)
    {
        GptStop(pADI_GPT0);
        gAbcDmaCtrlPara.ucDmaTxCnts = 0;
    }	
    #if IRQ_TIME_MEASURE
    uint64_t ticks_used = current_hrc_ticks() - ticks_start;
    ticks_used_DMA_TRIG0_Int_Handler += ticks_used;   //count=10,child_period = 73/5=15us, parent_period = 93/5=19us
    time_ticks_in_isr +=ticks_used_DMA_TRIG0_Int_Handler;
    #endif
}

//dma adc complete
void DMA_ADC_Int_Handler() {	
    #if IRQ_TIME_MEASURE
    uint64_t ticks_start= current_hrc_ticks();
    #endif
    gAbcDmaCtrlPara.ssDmaAdcLeftCnts -= 1024;

    if(gAbcDmaCtrlPara.ssDmaAdcLeftCnts <= 0) {
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);		
        #if ADC_ITER
        gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_TOTAL_LEN; 
        #else
        gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_LEN;
        #endif
        gAbcDmaCtrlPara.ucDmaAdcDone = 1;
        dmadone_set(true);
    }
    #if IRQ_TIME_MEASURE
    uint64_t ticks_used = current_hrc_ticks() - ticks_start;
    ticks_used_DMA_ADC_Int_Handler += ticks_used;  //count=2, period = 14/5= 3us
    time_ticks_in_isr +=ticks_used_DMA_ADC_Int_Handler;
    #endif
}
#endif