
#include "util_abc_dma.h"


volatile int32_t    gsAdcNumCnt = DMA_ADC_BUF_LEN;

uint8_t   gucDmaAdcDone = 0;
uint8_t   gucDmaTxCnt = 0;

ABC_DATA_BUF_t gAbcDataBuf = {0};
ABC_CTRL_PARA_t gAbcCtrlPara = {0};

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
   .cnvFreqHighDiv = 160,   //conversion frequency = ADC clock(32M)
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

GPT_SETUP_t gGpt0Setup = 
{	
   .clockSource = ENUM_TMR_CON_CLK_HCLK,	//80MHz
   .prescaler=ENUM_TMR_CON_PRE_DIV1OR4,
   .countUp = 0,  //counting down
   .periodicMode = 1,
   .loadValue = 500,				// 80M/4/500/ = 40kHz
   .reload = 1,

   //Event/Capture configuration -----
   .eventSource = 0,
   .eventEn = 0,
};

ABC_FILTER_COEFF_t gAbcFlterCoeff = 
{
    {1,0,-1},	
    {1,-1.80570,0.9539},
    0.02303,
};


static ADI_DACx_TypeDef *PHASE_VDACs[6] = {//DITHER
    pADI_DAC4,  // XPN
    pADI_DAC0,  // XIN
    pADI_DAC1,  // XQN
    pADI_DAC5,  // YPN
    pADI_DAC2,  // YIN
    pADI_DAC3   // YQN
};

void Gpt0_Ini(void)
{
    GptSetup(pADI_GPT0,&gGpt0Setup);
    NVIC_EnableIRQ(GPT0_IRQn);
    GptStop(pADI_GPT0);
    NVIC_SetPriority(GPT0_IRQn, 1);
}


void ABCCtrl_ParaInit(void)
{
    uint8_t ucChan = 0;
    uint16_t usAmp = 0;
    uint16_t usTheta = 0;

    for(ucChan = 0; ucChan < 6; ucChan++)
    {
        if ((0 == ucChan) || (3 == ucChan))
        {
            usAmp = 20;
            usTheta = 0;
        }
        else
        {
            usAmp = 20;
            usTheta = 0;
        }
        gAbcCtrlPara.usDitherAmp[ucChan] = usAmp;
        gAbcCtrlPara.usDataTheta[ucChan] = usTheta;
    }
    gAbcCtrlPara.ucCtrlChan = 0;
    gAbcCtrlPara.usDmaTxPingpongCnts = (uint16_t)(DMA_ADC_BUF_LEN/ABC_SUM_DIV);    
    gAbcCtrlPara.ucDelCycleIndex[0] = 3;
    gAbcCtrlPara.ucDelCycleIndex[1] = 1;
}

void ABCCtrl_Trigger(void)						
{
    uint16_t usDitherAmpCode = 0;
    uint16_t usDataCnt = 0;
    uint8_t  usDacIndex[2] = {0,0};

    gAbcCtrlPara.ucCtrlChan++;

    if (gAbcCtrlPara.ucCtrlChan > PH_YQ)
    {
        gAbcCtrlPara.ucCtrlChan = PH_XP;
    }

    
    usDitherAmpCode = ABC_DITHER_AMP_TO_CODE(gAbcCtrlPara.usDitherAmp[gAbcCtrlPara.ucCtrlChan]);

    ABCCtrl_SinWaveData(gAbcDataBuf.ssLoSineTab,ABC_P_DIV,ABC_P_DIV,usDitherAmpCode,gAbcCtrlPara.usDataTheta[gAbcCtrlPara.ucCtrlChan]);
    ABCCtrl_CosineWaveData(gAbcDataBuf.ssLoCosineTab,ABC_P_DIV,ABC_P_DIV,usDitherAmpCode,gAbcCtrlPara.usDataTheta[gAbcCtrlPara.ucCtrlChan]);
    
    switch(gAbcCtrlPara.ucCtrlChan)
    {        
        case PH_XP:
        case PH_YP:
            ABCCtrl_SinWaveData(gAbcDataBuf.ssISineTab,ABC_I_DIV,ABC_I_DIV,usDitherAmpCode,0);
            ABCCtrl_SinWaveData(gAbcDataBuf.ssQSineTab,ABC_Q_DIV,ABC_Q_DIV,usDitherAmpCode,0);
            for(usDataCnt = 0; usDataCnt < ABC_SUM_DIV; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssISineTab[usDataCnt % ABC_I_DIV] + ABC_DITHER_OFFSET) <<16);
                gAbcDataBuf.uDitherSineTab[1][usDataCnt] = (uint32_t)((gAbcDataBuf.ssQSineTab[usDataCnt % ABC_Q_DIV] + ABC_DITHER_OFFSET) <<16);
            } 
            if (gAbcCtrlPara.ucCtrlChan == PH_XP)
            {
                usDacIndex[0] = 1;
                usDacIndex[1] = 2;
            }
            else
            {
                usDacIndex[0] = 4;
                usDacIndex[1] = 5;
            }
            Dma_DacDuleInit(PHASE_VDACs[usDacIndex[0]],PHASE_VDACs[usDacIndex[1]]);
            break;
        case PH_XI:
        case PH_XQ:
        case PH_YI:
        case PH_YQ:
            ABCCtrl_SinWaveData(gAbcDataBuf.ssPSineTab,ABC_P_DIV,ABC_P_DIV,usDitherAmpCode,0);
            for(usDataCnt = 0; usDataCnt < ABC_SUM_DIV; usDataCnt++)
            {
                gAbcDataBuf.uDitherSineTab[0][usDataCnt] = (uint32_t)((gAbcDataBuf.ssPSineTab[usDataCnt % ABC_P_DIV] + ABC_DITHER_OFFSET) << 16);
            }
            usDacIndex[0] = gAbcCtrlPara.ucCtrlChan;
            Dma_DacSingleInit(PHASE_VDACs[usDacIndex[0]]);
            break;
    }

    if (gAbcCtrlPara.ucCtrlChan == PH_XP)
    {
        gAbcCtrlPara.ucDemodCalcChan = PH_YQ;
    }
    else
    {
        gAbcCtrlPara.ucDemodCalcChan = gAbcCtrlPara.ucCtrlChan - 1;
    }

    gAbcCtrlPara.ucDmaAdcChan = 13; //AIN13
    ABCCtrl_DemodCalc();
    Dma_AdcInit(gAbcCtrlPara.ucDmaAdcChan);
    Dma_Start(gAbcCtrlPara.ucDmaAdcChan);
}


void ABCCtrl_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, uint16_t usDivlen, uint16_t usDitherAmp,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(sin(2 * PI * i / usDivlen + PI * usTheta /180.0) * usDitherAmp));
    }
}

void ABCCtrl_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, uint16_t usDivlen, uint16_t usDitherAmp,uint16_t usTheta)
{
    uint16_t i = 0;
	
    for(i = 1; i < usDatalen + 1; i++)
    {
        pssDataTab[i-1] = (int16_t)(round(cos(2 * PI * i / usDivlen + PI * usTheta /180.0) * usDitherAmp));
    }
}

void ABCCtrl_Filter(uint32_t *pSrc,volatile float *pDst,uint16_t usLen)
{
    uint16_t i = 0;
    uint16_t usAdcCode = 0;

    float *pfNum = gAbcFlterCoeff.fNum;
    float *pfDen = gAbcFlterCoeff.fDen;
    float *pfGain = &gAbcFlterCoeff.fGain;
    
    pDst[0] = 0;
    pDst[1] = 0;

    for(i = 2; i < usLen; i++)
    {
        pDst[i] = ((*pfGain)*(pfNum[0]*pSrc[i]+pfNum[1]*pSrc[i-1]+pfNum[2]*pSrc[i-2])
                    - pfDen[1]*pDst[i-1] - pfDen[2]*pDst[i-2])/pfDen[0];
    }
}

void ABCCtrl_DemodCalc(void)
{
    uint32_t i = 0;
    float fCalcTempSine = 0.0;
    float fCalcTempCosine = 0.0;
    
    uint8_t ucFlag = 0;
    switch(gAbcCtrlPara.ucDemodCalcChan)
    {
        case PH_XP:
            ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
        case PH_YP:
        ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
        case PH_XI:
        ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
        case PH_XQ:
        ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
        case PH_YI:
        ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
        case PH_YQ:
        ucFlag = gAbcCtrlPara.ucDemodCalcChan;
            break;
    }

    for(i = 0; i < DMA_ADC_BUF_LEN; i++)
    {		
        gAbcDataBuf.uAdcDataTab[i] = (gAbcDataBuf.uAdcDataTab[i]>>4);
    }
    ABCCtrl_Filter(gAbcDataBuf.uAdcDataTab,gAbcDataBuf.fAdcCalcTab,DMA_ADC_BUF_LEN);

    for(i = gAbcCtrlPara.ucDelCycleIndex[0] * ABC_SUM_DIV; i < (DMA_ADC_BUF_LEN - gAbcCtrlPara.ucDelCycleIndex[1] * ABC_SUM_DIV); i++)
    {
        fCalcTempSine = fCalcTempSine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoSineTab[i % ABC_P_DIV];
        fCalcTempCosine = fCalcTempCosine + gAbcDataBuf.fAdcCalcTab[i] * gAbcDataBuf.ssLoCosineTab[i % ABC_P_DIV];
    }
    gAbcCtrlPara.fDemod[TYPE_SINE] = fCalcTempSine / (DMA_ADC_BUF_LEN - (gAbcCtrlPara.ucDelCycleIndex[0] + gAbcCtrlPara.ucDelCycleIndex[1]) * ABC_SUM_DIV);
    gAbcCtrlPara.fDemod[TYPE_COSINE] = fCalcTempCosine / (DMA_ADC_BUF_LEN - (gAbcCtrlPara.ucDelCycleIndex[0] + gAbcCtrlPara.ucDelCycleIndex[1]) * ABC_SUM_DIV);
}


void Dma_DacSingleInit(ADI_DACx_TypeDef *pPort1)
{   
    gDmaSetup.chanEn = TIMERPLA0_B|ADC_B;
    DmaSetup(&gDmaSetup);

    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].destEndPtr = (uint32_t)(&pPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].destEndPtr = (uint32_t)(&pPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    
    NVIC_EnableIRQ(DMA_TRIG0_IRQn);
    NVIC_SetPriority(DMA_TRIG0_IRQn,0);

    //DioCfgPin(pADI_GPIO0,PIN5,P0_5_PLA3_OUT);
    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;//channel 0 eanbled

    //element 3 setup, E3 =(NOT E1) & PLA_CLK
    pADI_PLA->PLA_ELEM3 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1<<BITP_PLA_PLA_ELEM_N__MUX1) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX4_FF<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                                                    |(ENUM_PLA_PLA_ELEM_N__TBL_NOTB<<BITP_PLA_PLA_ELEM_N__TBL);
    pADI_PLA->PLA_CLK |= ENUM_PLA_PLA_CLK_BLOCK0_T0<<BITP_PLA_PLA_CLK_BLOCK0; //timer1 for block0
    //element 1 setup, assign element 1 output = element 3 output, E1 = E3
    pADI_PLA->PLA_ELEM1 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM3<<BITP_PLA_PLA_ELEM_N__MUX1) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                                                    |(ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                                                    |(ENUM_PLA_PLA_ELEM_N__TBL_B<<BITP_PLA_PLA_ELEM_N__TBL);

    pADI_PLA->PLA_IRQ0 = (BITM_PLA_PLA_IRQ0_IRQ0_EN|3);   //request from PLA3
    pADI_DMAREQ->REQ0SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 0
    pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ0_EN; 
}


void Dma_DacDuleInit(ADI_DACx_TypeDef *pPort1, ADI_DACx_TypeDef *pPort2)
{   
    gDmaSetup.chanEn = TIMERPLA0_B|TIMERPLA1_B|ADC_B;
    DmaSetup(&gDmaSetup);

    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].destEndPtr = (uint32_t)(&pPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].destEndPtr = (uint32_t)(&pPort1->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[1][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].destEndPtr = (uint32_t)(&pPort2->DACDAT);
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.r_power = 0;   			
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[TIMERPLA1_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[1][ABC_SUM_DIV-1]);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].destEndPtr = (uint32_t)(&pPort2->DACDAT);
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.r_power = 0;   		
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
    gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    
    NVIC_EnableIRQ(DMA_TRIG0_IRQn);
    NVIC_SetPriority(DMA_TRIG0_IRQn,0);

    //DioCfgPin(pADI_GPIO0,PIN5,P0_5_PLA3_OUT);
    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;//channel 0 eanbled

    //element 3 setup
    pADI_PLA->PLA_ELEM3 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM1<<BITP_PLA_PLA_ELEM_N__MUX1) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX4_FF<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                            |(ENUM_PLA_PLA_ELEM_N__TBL_NOTB<<BITP_PLA_PLA_ELEM_N__TBL);
    pADI_PLA->PLA_CLK |= ENUM_PLA_PLA_CLK_BLOCK0_T0<<BITP_PLA_PLA_CLK_BLOCK0;
    //element 1 setup, assign element 1 output = element 3 output
    pADI_PLA->PLA_ELEM1 = (ENUM_PLA_PLA_ELEM_N__MUX1_ELEM3<<BITP_PLA_PLA_ELEM_N__MUX1) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX3_ODD<<BITP_PLA_PLA_ELEM_N__MUX3) \
                            |(ENUM_PLA_PLA_ELEM_N__MUX4_BYPASS<<BITP_PLA_PLA_ELEM_N__MUX4)  \
                            |(ENUM_PLA_PLA_ELEM_N__TBL_B<<BITP_PLA_PLA_ELEM_N__TBL);

    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN0;//channel 0 eanbled
    pADI_PLA->PLA_IRQ0 = (BITM_PLA_PLA_IRQ0_IRQ0_EN|3);   //request from PLA3	
    pADI_DMAREQ->REQ0SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 0
    pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ0_EN; 

    pADI_DMAREQ->REQEN |=BITM_DMAREQ_REQEN_GPLA_DMA_EN1;//channel 1 eanbled
    pADI_PLA->PLA_IRQ1 = (BITP_PLA_PLA_IRQ0_IRQ1_EN|3);   //request from PLA3
    pADI_DMAREQ->REQ1SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 1
// pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ1_EN; 
}


void Dma_AdcInit(uint8_t ucAdcChl)
{
    uint32_t uAdcRemainNum = 0;
    AdcPinSingleExt(ucAdcChl);    

    //PLA for ADC init, ADC conversion source from element3 output	
    pADI_PLA->PLA_ADC = BITM_PLA_PLA_ADC_CONVST_EN|(3<<BITP_PLA_PLA_ADC_CONVST_SRC);

    NVIC_EnableIRQ(DMA_ADC_IRQn);														//enable interrupt
    NVIC_SetPriority(DMA_ADC_IRQn,0);

    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_WORD;   
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_NO;   
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
    gDmaSetup.pDmaChxDesc[ADC_C].srcEndPtr = (uint32_t)(&(pADC_DATA->ADCDAT[ucAdcChl]));
    gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.r_power = 0;   //2^2, 4 byte each request

    #if DMA_ADC_BUF_LEN <= 1024
    
        gDmaSetup.pDmaChxDesc[ADC_C].destEndPtr = (uint32_t)(&gAbcDataBuf.uAdcDataTab[DMA_ADC_BUF_LEN-1]);
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = DMA_ADC_BUF_LEN -1;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_BASIC;
    
    #else
    
        uAdcRemainNum = DMA_ADC_BUF_LEN - 1024;
        gDmaSetup.pDmaChxDesc[ADC_C].destEndPtr = (uint32_t)(&gAbcDataBuf.uAdcDataTab[1023]);
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = 1023;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.dst_inc = ENUM_DMA_INC_WORD;   
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.src_inc = ENUM_DMA_INC_NO;   
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.src_size = SIZE_WORD; 
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].srcEndPtr = (uint32_t)(&(pADC_DATA->ADCDAT[ucAdcChl]));
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.r_power = 0;   //2^2, 4 byte each request	
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].destEndPtr = (uint32_t)(&gAbcDataBuf.uAdcDataTab[DMA_ADC_BUF_LEN-1]);
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.n_minus_1 = uAdcRemainNum - 1;	
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    #endif
    // AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);					//ADC conversion triggered by Timer
}

void Dma_Start(uint8_t ucAdcChl)
{
    uint32_t uAdcRemainNum = 0;
    #if DMA_ADC_BUF_LEN <= 1024
    
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = DMA_ADC_BUF_LEN -1;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_BASIC;
    
    #else
    
        uAdcRemainNum = DMA_ADC_BUF_LEN - 1024;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.n_minus_1 = 1023;
        gDmaSetup.pDmaChxDesc[ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;

        gDmaSetup.pDmaChxDesc[ALT_ADC_C].destEndPtr = (uint32_t)(&gAbcDataBuf.uAdcDataTab[DMA_ADC_BUF_LEN-1]);
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.n_minus_1 = uAdcRemainNum - 1;       
        gDmaSetup.pDmaChxDesc[ALT_ADC_C].ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    
    #endif
    DmaSet(0,ADC_B,0,0);	
    AdcSetup(&gDmaAdcSetup);
    AdcPinSingleExt(ucAdcChl);	
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);
    GptGo(pADI_GPT0);
}


void DMA_TRIG0_Int_Handler(void)
{    
    if ((gAbcCtrlPara.ucCtrlChan == PH_XP) || (gAbcCtrlPara.ucCtrlChan == PH_YP))
    {
        DmaDesc *Desc;
        DmaDesc *Desc1;
        if((gucDmaTxCnt%2) ==  0) //config alternate structure
        {
            Desc = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C]);
            Desc1 = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA1_C]);
        }
        else
        {
            Desc = &(gDmaSetup.pDmaChxDesc[TIMERPLA0_C]);
            Desc1 = &(gDmaSetup.pDmaChxDesc[TIMERPLA1_C]);
        }

        Desc->srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV - 1]);
        Desc->ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV -1;   
        Desc->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
        
        Desc1->srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[1][ABC_SUM_DIV - 1]);
        Desc1->ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV -1;   
        Desc1->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    }
    else
    {
        DmaDesc *Desc;
        if((gucDmaTxCnt % 2) ==  0) //config alternate structure
        {
            Desc = &(gDmaSetup.pDmaChxDesc[ALT_TIMERPLA0_C]);		
        }
        else
        {
            Desc = &(gDmaSetup.pDmaChxDesc[TIMERPLA0_C]);			
        }

        Desc->srcEndPtr = (uint32_t)(&gAbcDataBuf.uDitherSineTab[0][ABC_SUM_DIV-1]);
        Desc->ctrlCfg.Bits.n_minus_1 = ABC_SUM_DIV-1;
        Desc->ctrlCfg.Bits.cycle_ctrl = DMA_PING;
    }

    gucDmaTxCnt++;
    if (gucDmaTxCnt == gAbcCtrlPara.usDmaTxPingpongCnts)
    {
        GptStop(pADI_GPT0);
        gucDmaTxCnt = 0;
    }	
}
	

void DMA_ADC_Int_Handler()
{	
    gsAdcNumCnt -= 1024;

    if(gsAdcNumCnt <= 0)
    {
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);		
        gsAdcNumCnt = DMA_ADC_BUF_LEN;
        gucDmaAdcDone = 1;
    }
}



void GP_Tmr0_Int_Handler()
{
    GptClrInt(pADI_GPT0,BITM_TMR_CLRI_TMOUT);                                        // Clear timer interrupt	
}
