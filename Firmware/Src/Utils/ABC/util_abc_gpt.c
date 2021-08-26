
#include "util_abc_common.h"


ABC_GPT_CTRL_PARA_t gAbcGptCtrlPara = {0};

void AbcDitherGpt_Init(void)
{
    gGpt0Setup.loadValue = 566;
    GptSetup(pADI_GPT0,&gGpt0Setup);
    // GptGo(pADI_GPT0);
    GptStop(pADI_GPT0);
    NVIC_SetPriority(GPT0_IRQn, 2);
}

void AbcGpt_Mod(void)
{
    if (!gAbcGptCtrlPara.ucGptAdcDone)
    {
        switch(gAbcCtrlPara.ucCtrlChan)
        {
            case PH_XP:                
                PHASE_VDACs[PH_XI]->DACDAT = gAbcDataBuf.uDitherSineTab[0][gAbcGptCtrlPara.usCtrlCounts % ABC_LCM_LEN];
                PHASE_VDACs[PH_XQ]->DACDAT = gAbcDataBuf.uDitherSineTab[1][gAbcGptCtrlPara.usCtrlCounts % ABC_LCM_LEN];                
                break;
            case PH_YP:                
                PHASE_VDACs[PH_YI]->DACDAT = gAbcDataBuf.uDitherSineTab[0][gAbcGptCtrlPara.usCtrlCounts % ABC_LCM_LEN];
                PHASE_VDACs[PH_YQ]->DACDAT = gAbcDataBuf.uDitherSineTab[1][gAbcGptCtrlPara.usCtrlCounts % ABC_LCM_LEN];                
                break;
            case PH_XI:
            case PH_XQ:
            case PH_YI:
            case PH_YQ:                
                PHASE_VDACs[gAbcCtrlPara.ucCtrlChan]->DACDAT = gAbcDataBuf.uDitherSineTab[0][gAbcGptCtrlPara.usCtrlCounts % ABC_LCM_LEN];                
                break;
        }   
    }
}

void AbcGpt_Demod(uint16_t usDemodVal)
{   
    if (!gAbcGptCtrlPara.ucGptAdcDone)
    {
        gAbcDataBuf.uAdcDataTab[gAbcGptCtrlPara.usCtrlCounts] = usDemodVal<<4;     
        gAbcGptCtrlPara.usCtrlCounts++;
        if (ABC_DATA_LEN == gAbcGptCtrlPara.usCtrlCounts)
        {
            gAbcGptCtrlPara.usCtrlCounts = 0;
            gAbcGptCtrlPara.ucGptAdcDone = 1;
        }
    }
    
}