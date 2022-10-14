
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

#define ABC_DITHER_AMP_TO_CODE(x)   (uint16_t)(49.385 * x)
#define ABC_DEBUG               1
#define IIR_ORDER               0
#define GRAB_ABNORMAL_DEMOD     0
#define NEW_DITHER_FREQ         0
#define Grab_Abnomal_Bias       0
#define Demod_Polar_Count       0
#define VGA_RATIO               5
#define DEBUG_VGA_GAIN          1
#define PARENT_NON_IIR          0
#define ABC_GPT                 0

#if !ABC_GPT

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


#if NEW_DITHER_FREQ
// #define ABC_I_DIV           9    //period I, Freq_I =160M/4/283/2/9 = 7.852k
// #define ABC_Q_DIV           18      //period Q, Freq_Q = 160M/4/283/2/18=3.926k
// #define ABC_P_DIV           6    //period P, Freq_P = Freq_I+Freq_Q0=160M/4/283/2/6= 11.778k

#define ABC_I_DIV           18    //period I, Freq_I =160M/4/283/2/18=3.926kHz
#define ABC_Q_DIV           36      //period Q, Freq_Q = 160M/4/283/2/36 = 1.963kHz
#define ABC_P_DIV           12    //period P, Freq_P = Freq_I+Freq_Q0=160M/4/283/2/12=5.889kHz

// #define ABC_I_DIV           100    //period I, Freq_I =160M/4/283/2/100 = 707
// #define ABC_Q_DIV           141      //period Q, Freq_Q = 160M/4/283/2/141 = 501
// #define ABC_P_DIV           58.5    //{100,141,58.5}, //Freq_P = Freq_I+Freq_Q0=160M/4/283/2/58.5=1208

// #define ABC_I_DIV           21.6    //period I, Freq_I =160M/4/283/2/21.6 = 3.272kHz
// #define ABC_Q_DIV           72      //period Q, Freq_Q = 160M/4/283/2/72 = 0.982kHz
// #define ABC_P_DIV           16.6    //{100,141,58.5}, //Freq_P = Freq_I+Freq_Q0=160M/4/283/2/16.6=4.257K
#else
#define ABC_I_DIV           21.6    //period I, Freq_I =160M/4/283/2/21.6 = 3.272kHz, 18=3.926K 
#define ABC_Q_DIV           36      //period Q, Freq_Q = 160M/4/283/2/36 = 1.963kHz, 21.6 = 3.272kHz
#define ABC_P_DIV           13.5    //period P, Freq_P = Freq_I+Freq_Q0=160M/4/283/2/13.5=5.235kHz, 9.82=7.197K
#endif
#define ABC_LCM_LEN         108
#define ABC_DATA_LEN        1080       

#define ABC_DITHER_OFFSET   0x800
#define ABC_DITHER_AMP_TO_CODE(x)   (uint16_t)(49.385 * x)

typedef struct
{
    int16_t     ssISineTab[ABC_LCM_LEN];        //SinWaveData for I dac output
    int16_t     ssQSineTab[ABC_LCM_LEN];        //SinWaveData for Q dac output
    float 	    ssLoSineTab[ABC_LCM_LEN];       //reference data for demod calc
    float 	    ssLoCosineTab[ABC_LCM_LEN];     //reference data for demod calc
    uint32_t 	uDitherSineTab[2][ABC_LCM_LEN]; //data buff for dac output(beating:Dual, fundamental:single), 0:ISineTab +OFFSET, 1:QSineTab +OFFSET 
    uint32_t    uAdcDataTab[ABC_DATA_LEN];      //data buff for sampling demod adc from ucDmaAdcChan
    float       usDemodTab[ABC_LCM_LEN];        //data buff for Dma_Demod_Table, part of uAdcDataTab
    float       fAdcCalcTab[ABC_DATA_LEN];      //data buff for demod signal filter result based on uAdcDataTab
     
}ABC_DATA_BUF_t;

typedef struct
{
    uint8_t     ucCtrlChan;                     //current mod/demod phase
    uint16_t    usDitherAmp_aval[6];            //unit mV, Amp of 6 phase
    uint16_t    usDitherAmp_dval[6];            //Amp of 6 phase
    uint16_t    usDemodTheta[6];                //theta of 6 phase
    uint8_t     ucDemodFilterDiscardIndex[2];   //fixed value, for filter calc
    float       fDemod[2];                      //reserved for store demod calc result, no used
}ABC_CTRL_PARA_t;

typedef struct
{
    uint16_t    usDmaTxPingpongCnts;            //dma-dac abc ping-pong counts, count for DMA_TRIG0_Int_Handler()
    uint8_t     ucDmaTxCnts;                    // count for dma-dac one cycle done, used to alternate pingpong channel
    uint8_t     ucDmaAdcChan;                   //demod Adc channel: AIN2
    int16_t     ssDmaAdcLeftCnts;               // count for DMA_ADC_Int_Handler(), 1024 points per cycle
    volatile uint8_t     ucDmaAdcDone;          // flag of demod adc sample done
    
}ABC_DMA_CTRL_PARA_t;
#if IIR_ORDER
typedef struct
{
	float fNum[5];
	float fDen[5];
	float fGain;
}ABC_FILTER_COEFF_t;
#else
typedef struct
{
	float fNum[3];
	float fDen[3];
	float fGain;
}ABC_FILTER_COEFF_t;
#endif

void AbcDma_ParamsInit(void);
// void AbcDma_Start(uint8_t ucAdcChl);
void AbcDma_DitherConfig(uint8_t ucAbcChan);
void AbcDma_Trigger(uint8_t ucAbcChan);
void dmadone_set(bool done);
bool dmadone_get();
uint16_t vga_base();
#if ABC_DEBUG
void demod_copy_set(bool en);
bool demod_copy_get();
uint8_t * demod_copy_adc_buff();
uint8_t * demod_copy_filter_buff();
void demod_tab_ph_set(uint16_t ph);
uint16_t demod_tab_ph_get();
#endif

void AbcDma_DitherAmpSet(uint8_t ucChan, uint16_t usAmp_aval);
uint16_t  AbcDma_DitherAmpGet(uint8_t ucChan);

void AbcDma_SinWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta);
void AbcDma_CosineWaveData(int16_t *pssDataTab, uint16_t usDatalen, float fDivlen, uint16_t usDitherAmp_dval,uint16_t usTheta);
void AbcDma_change_theta(float fDivlen, uint16_t usTheta, uint16_t usDatalen);
#if IIR_ORDER
void AbcDma_Filter_order(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen, uint8_t order);
#else
void AbcDma_Filter(ABC_FILTER_COEFF_t *pAbcFilterCoeff_t,uint32_t *pSrc,volatile float *pDst,uint16_t usLen);
#endif
void AbcDma_DemodCalc(uint8_t ucAbcChan,float *pDemodBuff);



void AbcDma_DacSingleInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,uint16_t usDacDataLen);
void AbcDma_DacDualInit(ADI_DACx_TypeDef *pDacPort1, uint32_t *pDac1DataBuff,ADI_DACx_TypeDef *pDacPort2, uint32_t *pDac2DataBuff,uint16_t usDacDataLen);
void AbcDma_AdcInit(uint8_t ucAdcChl, uint32_t *pAdcDataBuff, uint16_t usAdcDataLen);



extern ABC_DATA_BUF_t gAbcDataBuf;
extern ABC_CTRL_PARA_t gAbcCtrlPara;
extern ABC_FILTER_COEFF_t gChildDemodFilterCoeff;
extern ABC_FILTER_COEFF_t gParentDemodFilterCoeff;
extern ABC_DMA_CTRL_PARA_t gAbcDmaCtrlPara;
extern uint16_t vga_debug_gain;

#endif

#endif

#ifdef __cplusplus
}
#endif 