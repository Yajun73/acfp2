
#ifdef __cplusplus
extern "C" {
#endif 


#ifndef __ABC_COMMON_H__
#define __ABC_COMMON_H__

#include <math.h>
#include "DmaLib.h"
#include "GptLib.h"
#include "DacLib.h"
#include "AdcLib.h"
#include "SpiLib.h"
#include "DioLib.h"


#define ABC_TYPE_GPT_OLD   0
#define ABC_TYPE_GPT_NEW   1
#define ABC_TYPE_DMA       2




#ifndef PI
#define PI                  3.1415926
#endif

typedef struct{	
	volatile const uint32_t ADCDAT[29];
}ADI_ADC_DEF;
#define pADC_DATA   ((ADI_ADC_DEF *) ADI_ADC_BASE)    


enum
{
    PH_XP = 0,
    PH_XI,
    PH_XQ,
    PH_YP,
    PH_YI,
    PH_YQ
};

enum
{
    TYPE_SINE = 0,
    TYPE_COSINE   
};



#define ABC_I_DIV           18
#define ABC_Q_DIV           42
#define ABC_P_DIV           12.6
#define ABC_LCM_LEN         126
#define ABC_DATA_LEN        1260       

#define ABC_DITHER_OFFSET   0x800
#define ABC_DITHER_AMP_TO_CODE(x)   (uint16_t)(49.385 * x)

typedef struct
{
    int16_t     ssISineTab[ABC_I_DIV];
    int16_t     ssQSineTab[ABC_Q_DIV];
    int16_t 	ssLoSineTab[ABC_LCM_LEN];
    int16_t 	ssLoCosineTab[ABC_LCM_LEN];
    uint32_t 	uDitherSineTab[2][ABC_LCM_LEN];
    uint32_t    uAdcDataTab[ABC_DATA_LEN];
    float       fAdcCalcTab[ABC_DATA_LEN];
     
}ABC_DATA_BUF_t;

typedef struct
{
    uint8_t     ucAbcFunctionType;
    uint8_t     ucCtrlChan;
    uint8_t     ucDemodCalcChan;
    uint8_t     ucAbcBusyFlag;
    uint8_t     ucAbcCtrlEnable;
    uint16_t    usDitherAmp_aval[6];    //unit mV
    uint16_t    usDitherAmp_dval[6];
    uint16_t    usDemodTheta[6];
    uint8_t     ucDemodFilterDiscardIndex[2];  
    float       fDemod[2];    
}ABC_CTRL_PARA_t;

typedef struct
{
	float fNum[3];
	float fDen[3];
	float fGain;
}ABC_FILTER_COEFF_t;


void AbcCommon_Gpt0Ini(void);
void AbcTriggerGpt_Init(void);

void AbcCommnon_ParamsInit(void);
void AbcCommon_DitherConfig(void);
void AbcCommon_GptTrigger(void);
void AbcCommon_DmaTrigger(void);
void AbcCommon_AbcTrigger(void);

void AbcCommon_AbcCtrlEnable(bool Enable);
uint8_t AbcCommon_AbcCtrlEnableGet(void);

void AbcCommon_AbcDoneFlagClr(void);
uint8_t AbcCommon_AbcDoneFlagGet(void);

void AbcCommon_AbcTypeSet(uint8_t ucType);
uint8_t AbcCommon_AbcTypeGet(void);

void AbcCommon_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_aval,uint16_t usTheta);
void AbcCommon_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_aval,uint16_t usTheta);
void AbcCommon_Filter(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen);
void AbcCommon_DemodCalc(void);


extern volatile uint8_t gAbcBusyFlag;
extern GPT_SETUP_t gGpt0Setup;
extern ABC_DATA_BUF_t gAbcDataBuf;
extern ABC_CTRL_PARA_t gAbcCtrlPara;
extern ABC_FILTER_COEFF_t gChildDemodFilterCoeff;
extern ABC_FILTER_COEFF_t gPairentDemodFilterCoeff;
extern ADI_DACx_TypeDef *PHASE_VDACs[6];



/***********ABC_DMA***********/
typedef struct
{
    uint16_t    usDmaTxPingpongCnts;
    uint8_t     ucDmaTxCnts;
    uint8_t     ucDmaAdcChan;   
    int16_t     ssDmaAdcLeftCnts;
    volatile uint8_t     ucDmaAdcDone;
    
}ABC_DMA_CTRL_PARA_t;

void AbcDmaDitherGpt_Init();
void AbcDma_Start(uint8_t ucAdcChl);
void AbcDma_DacSingleInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,uint16_t usDacDataLen);
void AbcDma_DacDualInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,ADI_DACx_TypeDef *pDacPort2, uint32_t *pDac2DataBuff,uint16_t usDacDataLen);
void AbcDma_AdcInit(uint8_t ucAdcChl, uint32_t *pAdcDataBuff, uint16_t usAdcDataLen);

extern ABC_DMA_CTRL_PARA_t gAbcDmaCtrlPara;

/***********ABC_GPT***********/
typedef struct
{
    uint16_t usCtrlCounts;
    volatile uint8_t     ucGptAdcDone;
}ABC_GPT_CTRL_PARA_t;

void AbcDitherGpt_Init(void);
void AbcGpt_Mod(void);
void AbcGpt_Demod(uint16_t usDemodVal);


extern ABC_GPT_CTRL_PARA_t gAbcGptCtrlPara;



#ifdef __cplusplus
}
#endif 

#endif