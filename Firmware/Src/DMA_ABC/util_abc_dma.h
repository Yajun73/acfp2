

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
#define PI            3.1415926
#endif



#define	ADC_DATA_ADDR	(0x40068000U)

typedef struct{	
	volatile const uint32_t ADCDAT[29];
	
}ADI_ADC_DEF;
#define pADC_DATA   ((ADI_ADC_DEF *) ADC_DATA_ADDR)    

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


#define ABC_I_DIV           28
#define ABC_Q_DIV           70
#define ABC_P_DIV           20
#define ABC_SUM_DIV         140
#define DMA_ADC_BUF_LEN     1400       

#define ABC_DITHER_OFFSET   0x800
#define ABC_DITHER_AMP_TO_CODE(x)   (uint16_t)(49.620 * x)

typedef struct
{
    int16_t     ssISineTab[ABC_I_DIV];
    int16_t     ssQSineTab[ABC_Q_DIV];
    int16_t     ssPSineTab[ABC_P_DIV];
    int16_t 	ssLoSineTab[ABC_P_DIV];
    int16_t 	ssLoCosineTab[ABC_P_DIV];
    uint32_t 	uDitherSineTab[2][ABC_SUM_DIV];
    uint32_t    uAdcDataTab[DMA_ADC_BUF_LEN];
    float       fAdcCalcTab[DMA_ADC_BUF_LEN];
     
}ABC_DATA_BUF_t;

typedef struct
{
    uint16_t    usDitherAmp[6];  //unit mV
    uint16_t    usDataTheta[6];
    uint8_t     ucDelCycleIndex[2];  
    uint16_t    usDmaTxPingpongCnts;
    uint8_t     ucDmaAdcChan;
    uint8_t     ucDemodCalcChan;
    uint8_t     ucCtrlChan;
    float       fDemod[2];
    
}ABC_CTRL_PARA_t;

typedef struct
{
	float fNum[3];
	float fDen[3];
	float fGain;
}ABC_FILTER_COEFF_t;


void Gpt0_Ini(void);


void ABCCtrl_ParaInit(void);
void ABCCtrl_Trigger(void);

void ABCCtrl_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, uint16_t usDivlen, uint16_t usDitherAmp,uint16_t usTheta);
void ABCCtrl_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, uint16_t usDivlen, uint16_t usDitherAmp,uint16_t usTheta);
void ABCCtrl_Filter(uint32_t *pSrc,volatile float *pDst,uint16_t usLen);
void ABCCtrl_DemodCalc(void);

void Dma_DacSingleInit(ADI_DACx_TypeDef *pPort1);
void Dma_DacDuleInit(ADI_DACx_TypeDef *pPort1, ADI_DACx_TypeDef *pPort2);


void Dma_AdcInit(uint8_t ucAdcChl);
void Dma_Start(uint8_t ucAdcChl);




#endif

#ifdef __cplusplus
}
#endif 
