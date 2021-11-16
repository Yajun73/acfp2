
#ifdef __cplusplus
extern "C" {
#endif 


#ifndef __ABC_DMA_H__
#define __ABC_DMA_H__

#include <math.h>
#include "DmaLib.h"
#include "GptLib.h"
#include "DacLib.h"
#include "AdcLib.h"
#include "SpiLib.h"
#include "DioLib.h"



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



#define ABC_I_DIV           21.6
#define ABC_Q_DIV           36
#define ABC_P_DIV           13.5
#define ABC_LCM_LEN         108
#define ABC_DATA_LEN        1080       

#define ABC_DITHER_OFFSET   0x800
#define ABC_DITHER_AMP_TO_CODE(x)   (uint16_t)(49.385 * x)

typedef struct
{
    int16_t     ssISineTab[ABC_LCM_LEN];
    int16_t     ssQSineTab[ABC_LCM_LEN];
    int16_t 	ssLoSineTab[ABC_LCM_LEN];
    int16_t 	ssLoCosineTab[ABC_LCM_LEN];
    uint32_t 	uDitherSineTab[2][ABC_LCM_LEN];
    uint32_t    uAdcDataTab[ABC_DATA_LEN];
    uint16_t    usDemodTab[ABC_LCM_LEN];
    float       fAdcCalcTab[ABC_DATA_LEN];
     
}ABC_DATA_BUF_t;

typedef struct
{
    uint8_t     ucCtrlChan;
    uint16_t    usDitherAmp_aval[6];    //unit mV
    uint16_t    usDitherAmp_dval[6];
    uint16_t    usDemodTheta[6];
    uint8_t     ucDemodFilterDiscardIndex[2];  
    float       fDemod[2];    
}ABC_CTRL_PARA_t;

typedef struct
{
    uint16_t    usDmaTxPingpongCnts;
    uint8_t     ucDmaTxCnts;
    uint8_t     ucDmaAdcChan;   
    int16_t     ssDmaAdcLeftCnts;
    volatile uint8_t     ucDmaAdcDone;
    
}ABC_DMA_CTRL_PARA_t;

typedef struct
{
	float fNum[3];
	float fDen[3];
	float fGain;
}ABC_FILTER_COEFF_t;

void AbcDma_ParamsInit(void);
void AbcDma_Start(uint8_t ucAdcChl);
void AbcDma_DitherConfig(uint8_t ucAbcChan);
void AbcDma_Trigger(uint8_t ucAbcChan);
void dmadone_set(bool done);
bool dmadone_get();

void AbcDma_DitherAmpSet(uint8_t ucChan, uint16_t usAmp_aval);
uint16_t  AbcDma_DitherAmpGet(uint8_t ucChan);

void AbcDma_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta);
void AbcDma_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta);
void AbcDma_Filter(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen);
void AbcDma_DemodCalc(uint8_t ucAbcChan,float *pDemodBuff);



void AbcDma_DacSingleInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,uint16_t usDacDataLen);
void AbcDma_DacDualInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,ADI_DACx_TypeDef *pDacPort2, uint32_t *pDac2DataBuff,uint16_t usDacDataLen);
void AbcDma_AdcInit(uint8_t ucAdcChl, uint32_t *pAdcDataBuff, uint16_t usAdcDataLen);



extern ABC_DATA_BUF_t gAbcDataBuf;
extern ABC_CTRL_PARA_t gAbcCtrlPara;
extern ABC_FILTER_COEFF_t gChildDemodFilterCoeff;
extern ABC_FILTER_COEFF_t gPairentDemodFilterCoeff;
extern ABC_DMA_CTRL_PARA_t gAbcDmaCtrlPara;



#ifdef __cplusplus
}
#endif 

#endif