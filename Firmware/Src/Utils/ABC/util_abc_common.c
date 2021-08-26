
#include "util_abc_common.h"

ABC_DATA_BUF_t gAbcDataBuf __attribute__((section(".state_hitless"))) = {0};
ABC_CTRL_PARA_t gAbcCtrlPara __attribute__((section(".state_hitless"))) = {0};


volatile uint8_t gAbcBusyFlag = 0;

GPT_SETUP_t gGpt0Setup = 
{	
   .clockSource = ENUM_TMR_CON_CLK_HCLK,	//160MHz
   .prescaler=ENUM_TMR_CON_PRE_DIV1OR4,
   .countUp = 0,  //counting down
   .periodicMode = 1,
   .loadValue = 281,				// 160M/prescaler/loadValue
   .reload = 1,

   //Event/Capture configuration -----
   .eventSource = 0,
   .eventEn = 0,
};

GPT_SETUP_t gGpt1Setup = 
{	
   .clockSource = ENUM_TMR_CON_CLK_HCLK,	//160MHz
   .prescaler = ENUM_TMR_CON_PRE_DIV32768, //ENUM_TMR_CON_PRE_DIV32768
   .countUp = 0,  //counting down
   .periodicMode = 1,
   .loadValue = 250,				// 160M/prescaler/loadValue
   .reload = 1,

   //Event/Capture configuration -----
   .eventSource = 0,
   .eventEn = 0,
};

ABC_FILTER_COEFF_t gChildDemodFilterCoeff = 
{
    {1,0,-1},
    {1,-1.86640089,0.98613394},
    0.00693303,
};

ABC_FILTER_COEFF_t gParentDemodFilterCoeff = 
{
    {1,0,-1},	
    {1,-1.7391845,0.9802497},
    0.00987515,
};

ADI_DACx_TypeDef *PHASE_VDACs[6] = {
    pADI_DAC9,  // PH_XP_AC_DAC,   //DAC9/P5.1
    pADI_DAC5,  // PH_XI_AC_DAC,   //DAC5/P4.4
    pADI_DAC6,  // PH_XQ_AC_DAC,   //DAC6/P4.1
    pADI_DAC10, // PH_YP_AC_DAC,   //DAC10/P5.2
    pADI_DAC7,  // PH_YI_AC_DAC,   //DAC7/P4.2
    pADI_DAC8   // PH_YQ_AC_DAC,   //DAC8/P5.0
};


// void AbcCommon_Gpt0Ini(void)  //16bit timer
// {
//     GptSetup(pADI_GPT0,&gGpt0Setup);
//     NVIC_EnableIRQ(GPT0_IRQn);
// }

// void AbcCommon_Gpt1Ini(void)  //16bit timer
// {
//     GptSetup(pADI_GPT1,&gGpt1Setup);
//     NVIC_EnableIRQ(GPT1_IRQn);
// }
void AbcTriggerGpt_Init(){
    gGpt1Setup.loadValue = 250;
    gGpt1Setup.prescaler = ENUM_TMR_CON_PRE_DIV32768;
    GptSetup(pADI_GPT1,&gGpt1Setup);
    NVIC_EnableIRQ(GPT1_IRQn);
    GptStop(pADI_GPT1);    
}
void AbcCommnon_ParamsInit(void)
{
    uint8_t ucChan = 0;
    uint16_t usAmp = 0;
    uint16_t usTheta = 0;

    for(ucChan = 0; ucChan < 6; ucChan++)
    {
        DacWr(PHASE_VDACs[ucChan],ABC_DITHER_OFFSET);
        if ((PH_XP == ucChan) || (PH_YP == ucChan))
        {
            usAmp = 20;
            usTheta = 0;
        }
        else
        {
            usAmp = 20;
            usTheta = 0;
        }

        gAbcCtrlPara.usDitherAmp_aval[ucChan] = usAmp;
        gAbcCtrlPara.usDemodTheta[ucChan] = usTheta;
        gAbcCtrlPara.usDitherAmp_dval[ucChan] = ABC_DITHER_AMP_TO_CODE(usAmp);
    }
    gAbcCtrlPara.ucCtrlChan = PH_YQ;   
    // gAbcCtrlPara.ucAbcCtrlEnable = 0; 
    AbcCommon_AbcCtrlEnable(false);
    gAbcCtrlPara.ucDemodFilterDiscardIndex[0] = 4;
    gAbcCtrlPara.ucDemodFilterDiscardIndex[1] = 1; 

    if (ABC_TYPE_GPT_NEW == gAbcCtrlPara.ucAbcFunctionType)
    {
        AbcDitherGpt_Init();
    }
    else if (ABC_TYPE_DMA == gAbcCtrlPara.ucAbcFunctionType)
    {
        AbcDmaDitherGpt_Init();
    }
    AbcCommon_AbcCtrlEnable(false);
    AbcCommon_AbcDoneFlagClr();

    AbcTriggerGpt_Init();
    //GPT0 for ABC sampling frequency, GPT1 trigger ABC task start for one arm
}


// compare the next arm dither data and calculate current arm ABC demod data
void AbcCommon_DitherConfig(void)
{
    uint16_t usDataCnt = 0;

    gAbcCtrlPara.ucCtrlChan++;

    if (gAbcCtrlPara.ucCtrlChan > PH_YQ)
    {
        gAbcCtrlPara.ucCtrlChan = PH_XP;
    }    

    switch(gAbcCtrlPara.ucCtrlChan)
    {        
        case PH_XP:
        case PH_YP:                
            AbcCommon_SinWaveData(gAbcDataBuf.ssISineTab,ABC_I_DIV,ABC_I_DIV,gAbcCtrlPara.usDitherAmp_dval[gAbcCtrlPara.ucCtrlChan],0);
            AbcCommon_SinWaveData(gAbcDataBuf.ssQSineTab,ABC_Q_DIV,ABC_Q_DIV,gAbcCtrlPara.usDitherAmp_dval[gAbcCtrlPara.ucCtrlChan],0);
            for(usDataCnt = 0; usDataCnt < ABC_LCM_LEN; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssISineTab[usDataCnt % ABC_I_DIV] + ABC_DITHER_OFFSET) <<16);
                gAbcDataBuf.uDitherSineTab[1][usDataCnt] = (uint32_t)((gAbcDataBuf.ssQSineTab[usDataCnt % ABC_Q_DIV] + ABC_DITHER_OFFSET) <<16);
            } 
            break;

        case PH_XI:
        case PH_XQ:
        case PH_YI:
        case PH_YQ:             
            AbcCommon_SinWaveData(gAbcDataBuf.ssISineTab,ABC_I_DIV,ABC_I_DIV,gAbcCtrlPara.usDitherAmp_dval[gAbcCtrlPara.ucCtrlChan],0);
            for(usDataCnt = 0; usDataCnt < ABC_LCM_LEN; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssISineTab[usDataCnt % ABC_I_DIV] + ABC_DITHER_OFFSET) << 16);
            }
            break;
    } 
    AbcCommon_DemodCalc();
}

void AbcCommon_GptTrigger(void)
{    
    AbcCommon_DitherConfig();
    AbcCommon_AbcDoneFlagClr();
}

void AbcCommon_DmaTrigger(void)
{
    AbcCommon_DitherConfig();    

    if (PH_XP == gAbcCtrlPara.ucCtrlChan)
    {
        AbcDma_DacDualInit(PHASE_VDACs[PH_XI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_XQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);     
    }
    else if (PH_YP == gAbcCtrlPara.ucCtrlChan)
    {
        AbcDma_DacDualInit(PHASE_VDACs[PH_YI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_YQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);   
    }
    else
    {
        AbcDma_DacSingleInit(PHASE_VDACs[gAbcCtrlPara.ucCtrlChan],gAbcDataBuf.uDitherSineTab[0],ABC_LCM_LEN);    
    }
    AbcDma_AdcInit(gAbcDmaCtrlPara.ucDmaAdcChan,gAbcDataBuf.uAdcDataTab,ABC_DATA_LEN);   
    AbcDma_Start(gAbcDmaCtrlPara.ucDmaAdcChan);     
    AbcCommon_AbcDoneFlagClr();
}

void AbcCommon_AbcTrigger(void)
{
    if(AbcCommon_AbcCtrlEnableGet())
    {
        AbcCommon_AbcCtrlEnable(false);        
        if (ABC_TYPE_DMA == AbcCommon_AbcTypeGet())
        {
            AbcCommon_DmaTrigger();
        }
        else if (ABC_TYPE_GPT_NEW == AbcCommon_AbcTypeGet())
        {
            AbcCommon_GptTrigger();            
        }
    }
}


void AbcCommon_AbcCtrlEnable(bool Enable)
{
    if(Enable)
    {
        gAbcCtrlPara.ucAbcCtrlEnable = 1;
    }
    else
    {
        gAbcCtrlPara.ucAbcCtrlEnable = 0;
    }
}

uint8_t AbcCommon_AbcCtrlEnableGet(void)
{
    return gAbcCtrlPara.ucAbcCtrlEnable;
}

void AbcCommon_AbcDoneFlagClr(void)
{
    gAbcGptCtrlPara.ucGptAdcDone = 0;
    gAbcDmaCtrlPara.ucDmaAdcDone = 0;
}

uint8_t AbcCommon_AbcDoneFlagGet(void)
{
    return (gAbcGptCtrlPara.ucGptAdcDone||gAbcDmaCtrlPara.ucDmaAdcDone);
}

void AbcCommon_AbcTypeSet(uint8_t ucType)
{
    gAbcCtrlPara.ucAbcFunctionType = ucType;
}

uint8_t AbcCommon_AbcTypeGet(void)
{
    return gAbcCtrlPara.ucAbcFunctionType;
}

//genarator sine wave
void AbcCommon_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_aval,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(sin(2 * PI * i / fDivlen + PI * usTheta /180.0) * usDitherAmp_aval));
    }
}

//genarator cosine wave
void AbcCommon_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_aval,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(cos(2 * PI * i / fDivlen + PI * usTheta /180.0) * usDitherAmp_aval));
    }
}

//calculate demod data
void AbcCommon_DemodCalc(void)
{
    uint32_t i = 0;
    float fCalcTempSine = 0.0;
    float fCalcTempCosine = 0.0;    
    float fLoSignalDiv = 0.0;    

    ABC_FILTER_COEFF_t *pAbcFilterCoeff_t;

    if (gAbcCtrlPara.ucCtrlChan == PH_XP)
    {
        gAbcCtrlPara.ucDemodCalcChan = PH_YQ;
    }
    else
    {
        gAbcCtrlPara.ucDemodCalcChan = gAbcCtrlPara.ucCtrlChan - 1;
    }

    switch(gAbcCtrlPara.ucDemodCalcChan)
    {
        case PH_XP:
            pAbcFilterCoeff_t = &gParentDemodFilterCoeff;
            break;           
        case PH_YP:
            pAbcFilterCoeff_t = &gParentDemodFilterCoeff;
            fLoSignalDiv = ABC_P_DIV;
            break;
        case PH_XI:
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;
            break;            
        case PH_XQ:   
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;         
            break;  
        case PH_YI: 
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;           
            break;  
        case PH_YQ:
            pAbcFilterCoeff_t = &gChildDemodFilterCoeff;
            fLoSignalDiv = ABC_I_DIV;
            break;           
    }

    AbcCommon_SinWaveData(gAbcDataBuf.ssLoSineTab,ABC_LCM_LEN,fLoSignalDiv,0x7FF,gAbcCtrlPara.usDemodTheta[gAbcCtrlPara.ucCtrlChan]);
    AbcCommon_CosineWaveData(gAbcDataBuf.ssLoCosineTab,ABC_LCM_LEN,fLoSignalDiv,0x7FF,gAbcCtrlPara.usDemodTheta[gAbcCtrlPara.ucCtrlChan]);

    for(i = 0; i < ABC_DATA_LEN; i++)
    {		
        gAbcDataBuf.uAdcDataTab[i] = gAbcDataBuf.uAdcDataTab[i] >> 4;
    }
    AbcCommon_Filter(pAbcFilterCoeff_t,gAbcDataBuf.uAdcDataTab,gAbcDataBuf.fAdcCalcTab,ABC_DATA_LEN);

    for(i = gAbcCtrlPara.ucDemodFilterDiscardIndex[0] * ABC_LCM_LEN; i < (ABC_DATA_LEN - gAbcCtrlPara.ucDemodFilterDiscardIndex[1] * ABC_LCM_LEN); i++)
    {
        fCalcTempSine = fCalcTempSine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoSineTab[i % ABC_LCM_LEN];
        fCalcTempCosine = fCalcTempCosine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoCosineTab[i % ABC_LCM_LEN];
    }
    gAbcCtrlPara.fDemod[TYPE_SINE] = fCalcTempSine / (ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1]) * ABC_LCM_LEN);
    gAbcCtrlPara.fDemod[TYPE_COSINE] = fCalcTempCosine / (ABC_DATA_LEN - (gAbcCtrlPara.ucDemodFilterDiscardIndex[0] + gAbcCtrlPara.ucDemodFilterDiscardIndex[1]) * ABC_LCM_LEN);
}


//2nd order IIR bandpass filter
void AbcCommon_Filter(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen)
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

// void GP_Tmr1_Int_Handler(void)
// {
//     AbcCommon_AbcCtrlEnable(true); 
// }