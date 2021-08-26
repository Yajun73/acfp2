
#include "util_abc_common.h"


ABC_DMA_CTRL_PARA_t gAbcDmaCtrlPara = {0};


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

void AbcDmaDitherGpt_Init()
{
    gAbcDmaCtrlPara.usDmaTxPingpongCnts = (uint16_t)(ABC_DATA_LEN/ABC_LCM_LEN);         //dma abc ping-pong counts
    gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_LEN;                                    
    gAbcDmaCtrlPara.ucDmaAdcChan = 2;                                                   //AIN2

    gGpt0Setup.loadValue = 283;
    GptSetup(pADI_GPT0,&gGpt0Setup);
    NVIC_EnableIRQ(GPT0_IRQn);  
    GptStop(pADI_GPT0);
    NVIC_SetPriority(GPT0_IRQn, 2);
}

void AbcDma_Start(uint8_t ucAdcChl)
{
    AdcSetup(&gDmaAdcSetup);    //sequence -> dma
    AdcPinSingleExt(ucAdcChl);	
    AdcGo(ENUM_ADC_ADCCON_CONVTYPE_PLA);
    GptGo(pADI_GPT0);
}

void AbcDma_Trigger(uint8_t ucAbcCtrlChan)
{   
   switch(ucAbcCtrlChan)
   {
       case PH_XP:
           AbcDma_DacDualInit(PHASE_VDACs[PH_XI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_XQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);      
           break;
       case PH_YP: 
           AbcDma_DacDualInit(PHASE_VDACs[PH_YI],gAbcDataBuf.uDitherSineTab[0],PHASE_VDACs[PH_YQ],gAbcDataBuf.uDitherSineTab[1],ABC_LCM_LEN);                           
           break;
       case PH_XI:
       case PH_XQ:
       case PH_YI:
       case PH_YQ:     
           AbcDma_DacSingleInit(PHASE_VDACs[ucAbcCtrlChan],gAbcDataBuf.uDitherSineTab[0],ABC_LCM_LEN);                       
           break;
   }  
   AbcDma_AdcInit(gAbcDmaCtrlPara.ucDmaAdcChan,gAbcDataBuf.uAdcDataTab,ABC_DATA_LEN);
   AbcDma_Start(gAbcDmaCtrlPara.ucDmaAdcChan);
}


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
    NVIC_SetPriority(DMA_TRIG0_IRQn,4);

    // DioCfgPin(pADI_GPIO0,PIN5,P0_5_PLA3_OUT);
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

    pADI_PLA->PLA_IRQ0 = (BITM_PLA_PLA_IRQ0_IRQ0_EN|3);   //request from PLA3
    pADI_DMAREQ->REQ0SEL = ENUM_DMAREQ_REQ0SEL_DMA_REQ0_SEL_PLA_REQ0;//select PLA DMA request 0
    pADI_DMAREQ->PLAREQEN |= BITM_DMAREQ_PLAREQEN_PLA_DMA_REQ0_EN; 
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
    NVIC_SetPriority(DMA_TRIG0_IRQn,4);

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


void AbcDma_AdcInit(uint8_t ucAdcChl, uint32_t *pAdcDataBuff, uint16_t usAdcDataLen)
{
    uint32_t uAdcRemainNum = 0;
    AdcPinSingleExt(ucAdcChl);    

    //PLA for ADC init, ADC conversion source from element3 output	
    pADI_PLA->PLA_ADC = BITM_PLA_PLA_ADC_CONVST_EN|(3<<BITP_PLA_PLA_ADC_CONVST_SRC);

    NVIC_EnableIRQ(DMA_ADC_IRQn);														//enable interrupt
    NVIC_SetPriority(DMA_ADC_IRQn,4);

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

// dma done for a cycle
void DMA_TRIG0_Int_Handler(void)
{    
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
}

//dma adc complete
void DMA_ADC_Int_Handler()
{	
    gAbcDmaCtrlPara.ssDmaAdcLeftCnts -= 1024;

    if(gAbcDmaCtrlPara.ssDmaAdcLeftCnts <= 0)
    {
        AdcGo(ENUM_ADC_ADCCON_CONVTYPE_IDLE);		
        gAbcDmaCtrlPara.ssDmaAdcLeftCnts = ABC_DATA_LEN;
        gAbcDmaCtrlPara.ucDmaAdcDone = 1;
    }
}
