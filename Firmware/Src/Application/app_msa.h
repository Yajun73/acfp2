#pragma once

#include "prj_common.h"
#include "app_vio.h"
#include "mcu_gpio.h"
#include "mcu_flash.h"
#include "util_ao.h"
#include "util_debug.h"

#include <stdint.h>

namespace app {
namespace msa {

static constexpr uint16_t USER_NVR_LEN = 118; //INFN defined

// static constexpr uint16_t COMMON_API_ADDR = 0xBD00;
// static constexpr uint16_t RW_BLOCK_START_ADDR = 0xBC00;

typedef struct
{
	// uint64_t	accum_bit_count;
	// uint64_t	accum_corrected_error_count;
	// uint64_t	accum_uncorrected_codeword_count;
    uint64_t	accum_uncorrected_codeword_count_accum;
} PM_STAT;

typedef struct
{
	uint64_t	accum_corrected_error_count;
    uint64_t	accum_bit_count;
    float       accum_prefec_ber;

	uint64_t	accum_uncorrected_codeword_count;
    uint64_t	accum_codeword_count;
    float       accum_postfec_ber;

    uint64_t	max_corrected_error_count;
    uint64_t	max_corrected_bit_count;
    float       max_prefec_ber;

	uint64_t	max_uncorrected_codeword_count;
	uint64_t	max_codeword_count;
    float       max_postfec_ber;

    uint64_t	min_corrected_error_count;
	uint64_t	min_corrected_bit_count;
    float       min_prefec_ber;

	uint64_t	min_uncorrected_codeword_count;
	uint64_t	min_codeword_count;
    float       min_postfec_ber;
} PM_STAT_ALL;

typedef struct
{
	uint64_t	accum_prbs_bit_count;
	uint64_t	accum_prbs_error_count;
} PM_PRBS;

typedef struct __attribute__((__packed__)) 
{
    uint16_t startAddr; 
    uint16_t endAddr; 
} MULTI_WORD_REGS;

//Module Tx Turn Up State, 0x9008
static constexpr uint8_t Bit_9008_RSVD0 = 0;            //RSVD
static constexpr uint8_t Bit_9008_DspFwLoad = 1;        //DSP frimware load Procedure
static constexpr uint8_t Bit_9008_DspBringUp = 2;       //DSP bring up Procedure
static constexpr uint8_t Bit_9008_ItlaRdy = 3;          //Tx Laser Tuning Procedure
static constexpr uint8_t Bit_9008_AbcLock = 4;          //Tx Modulator Automatic Bias Control (ABC)
static constexpr uint8_t Bit_9008_ApcLock = 5;          //Tx Automatic Power Control (APC) Procedure
//0xD801, old is 0x9016
static constexpr uint8_t Bit_D801_DisDmaAbc = 0;        //DISABLE_ABC_DMA_MODE, disabled, reserved
static constexpr uint8_t Bit_D801_DisSiopCtrl = 1;      //DISABLE_SIOP_CTRL_LOOP
static constexpr uint8_t Bit_D801_DisMonSlave = 2;      //DISABLE_MONITOR_COMPONENTS
static constexpr uint8_t Bit_D801_EnHitlessDowngrade = 3;        //Enable DSP hitless Downgrade, 
static constexpr uint8_t Bit_D801_DisSoaPWCtrl = 4;     //DISABLE_SOA_PW_CTRL
static constexpr uint8_t Bit_D801_DisEthAlrm = 5;       //DISABLE_ETHERNET_ALARMS
static constexpr uint8_t Bit_D801_DisIcrLoop = 6;       //DISABLE_DDM_ICR_PI_LOOP
static constexpr uint8_t Bit_D801_DisOtnAlrm = 7;       //DISABLE_OTN_ALARMS
static constexpr uint8_t Bit_D801_DisOtnPm = 8;         //DISABLE_OTN_PM, not used, reserved
static constexpr uint8_t Bit_D801_DisDspTemp = 9;       //DISABLE_DSP_TEMP
static constexpr uint8_t Bit_D801_DisPm = 10;           //DISABLE_PM
static constexpr uint8_t Bit_D801_DisAvs = 11;          //DISABLE_AVS
static constexpr uint8_t Bit_D801_DisPoll = 12;         //DISABLE_POLLING
static constexpr uint8_t Bit_D801_DisCdReport = 13;     //DISABLE_CD_REPORT, disabled, reserved
static constexpr uint8_t Bit_D801_DisCrcEn = 14;        //DISABLE_CRC_EN
static constexpr uint8_t Bit_D801_Siop_B018_Alrm = 15;  //ENABLE_SIOP_B018_ALRM

//0x9302, Internal Switch status
static constexpr uint8_t Bit_9302_EnCdmGainAdjust = 1;  //ENABLE_CDM_DRV_GAIN_ADJUST
static constexpr uint8_t Bit_9302_EnABCPoll = 0;       //ENABLE_ABC_POLLING

//0xB01E
static constexpr uint8_t FAULT_CRC_CHECKSUM = 1;
static constexpr uint8_t FAULT_POWER_SUPPLY = 5;
static constexpr uint8_t FAULT_FLASH_INIT = 6;
static constexpr uint8_t FAULT_DSP_JUN_TEMP = 7;
static constexpr uint8_t FAULT_LASER_TEMP = 8;
static constexpr uint8_t FAULT_CASE_TEMP = 9;
static constexpr uint8_t FAULT_DSP_VCC = 10;
static constexpr uint8_t FAULT_CDM_TEC = 11;
// static constexpr uint8_t FAULT_CDM_REGW = 12;
// static constexpr uint8_t FAULT_UART_ITLA = 13;
// static constexpr uint8_t FAULT_SPI = 14;
static constexpr uint8_t FAULT_OTHER = 15;

//0xD808
static constexpr uint16_t FAULT_OTHER_CODE_ADDR = 0xD808; // 0xD808, Copy is 0x90df
static constexpr uint8_t FAULT_OTHER_I2C = 1;
static constexpr uint8_t FAULT_OTHER_SPI = 2;
static constexpr uint8_t FAULT_OTHER_UART = 3;
static constexpr uint8_t FAULT_OTHER_LTC_RW = 4;
static constexpr uint8_t FAULT_OTHER_RSVD5 = 5;
static constexpr uint8_t FAULT_OTHER_RSVD6 = 6;
static constexpr uint8_t FAULT_OTHER_RSVD7 = 7;
static constexpr uint8_t FAULT_OTHER_UART_ITLA = 8;
static constexpr uint8_t FAULT_OTHER_CDM_REGW = 9;
static constexpr uint8_t FAULT_OTHER_RSVD10 = 10;
static constexpr uint8_t FAULT_OTHER_IMC = 11;
static constexpr uint8_t FAULT_OTHER_INVALID_DSP_FW = 12;
//COM_FLAG_ADDR 0xD809
static constexpr uint16_t COM_FLAG_ADDR = 0xD809; // communication flag reg addr, 0xD809, copy is is 0x90e0
static constexpr uint8_t COM_FLAG_I2C_TIMEOUT_RST = 0;
static constexpr uint8_t COM_FLAG_LTC_RETRY = 1;
static constexpr uint8_t COM_FLAG_SPI_TIMEOUT = 2;
static constexpr uint8_t COM_FLAG_IMC_TIMEOUT = 3;
static constexpr uint8_t COM_FLAG_UART_RETRY = 4;
static constexpr uint8_t COM_FLAG_IMC_RWTXIP = 6; //Regw_Tx in Process
static constexpr uint8_t COM_FLAG_IMC_RRTXIP = 7; //Regr_Tx in Process
static constexpr uint8_t COM_FLAG_IMC_RRRXIP = 8; //Regr_Rx in Process
static constexpr uint8_t COM_FLAG_DSP_WHLIP = 9;   //DSP Wait high-level in Process
static constexpr uint8_t COM_FLAG_ITLA_RST = 10;   //itla reset in current write/read process

//DSP_STATE_ADDR
static constexpr uint16_t DSP_STATE_ADDR = 0xD80A;  // 0xD80A, copy is 0x90e1;
//FSM_POINT_ADDR
static constexpr uint16_t FSM_POINT_ADDR = 0xD80B;  //0xD80B, copy is 0x90e2;
//MODULE_MAGIC_WORD: Acfp2=2, g1-cfp2=0
static constexpr uint16_t MODULE_MAGIC_WORD_ADDR = 0x926f;
static constexpr uint16_t MODULE_MAGIC_WORD_wACDM = 0x2;
static constexpr uint16_t MODULE_MAGIC_WORD_wCDM = 0x1;

//Regs MASK, Default value
extern const uint16_t MODULE_VR1_MASK[];
extern const uint16_t VENDOR_PRIVATE_MASK[];
extern const uint16_t NETWORK_VR1_MASK[];
extern const uint16_t NETWORK_VR2_MASK[];
extern const uint16_t HOST_VR1_MASK[];
extern const uint8_t CFP_NVR1_VAL[];
extern const uint8_t CFP_NVR2_VAL[];
extern const uint8_t CFP_NVR3_VAL[];
extern const uint8_t CFP_NVR4_VAL[];

// extern const MULTI_WORD_REGS USER_NVR_MULTI_WORD_ADDR[]; // start addr of multi-word
// extern const MULTI_WORD_REGS VENDOR_NVR_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS MODULE_VR1_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS NETWORK_VR1_MULTI_WORD_ADDR[]; // start addr of multi-word 
extern const MULTI_WORD_REGS NETWORK_VR2_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS HOST_VR1_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS NETWORK_PM_VR2_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS BULK_DATA_VR_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS BULK1_DATA_VR_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_PRIVATE_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS EXT_VENDOR_PRIVATE_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS ODCC_PRIVATE_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_0x9600_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_0x9700_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_0x9800_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_0x9E00_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS CFG_COMMON_PRIVATE_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS CFG_OTHER_PRIVATE_MULTI_WORD_ADDR[]; // start addr of multi-word
extern const MULTI_WORD_REGS VENDOR_0xD800_MULTI_WORD_ADDR[]; // start addr of multi-word

/*Call Back function*/
/*0xB000 - 0xB100*/
bool cb_B001(uint16_t val, uint16_t oldVal);
bool cb_B004(uint16_t val, uint16_t oldVal);
bool cb_B008(uint16_t val, uint16_t oldVal);
bool cb_B009(uint16_t val, uint16_t oldVal);
bool cb_B00A(uint16_t val, uint16_t oldVal);
bool cb_B00B(uint16_t val, uint16_t oldVal);
bool cb_B010(uint16_t val, uint16_t oldVal);
bool cb_B011(uint16_t val, uint16_t oldVal);
bool cb_B012(uint16_t val, uint16_t oldVal);
bool cb_B013(uint16_t val, uint16_t oldVal);
bool cb_B014(uint16_t val, uint16_t oldVal);
bool cb_B04A(uint16_t val, uint16_t oldVal);
bool cb_B04B(uint16_t val, uint16_t oldVal);
bool cb_B04C(uint16_t val, uint16_t oldVal);
bool cb_B04D(uint16_t val, uint16_t oldVal);
/*0xB400 - 0xB500*/
bool cb_B400(uint16_t val, uint16_t oldVal);
bool cb_B400_sub(uint16_t val, uint16_t oldVal);
bool cb_B410(uint16_t val, uint16_t oldVal);
bool cb_B420(uint16_t val, uint16_t oldVal);
bool cb_B430(uint16_t val, uint16_t oldVal);
bool cb_B440(uint16_t val, uint16_t oldVal);
bool cb_B64x(uint16_t regAddr, uint16_t regVal, uint16_t oldVal);
/*0x9000 - 0x9100*/
bool cb_9000(uint16_t val, uint16_t oldVal);
bool cb_9002(uint16_t val, uint16_t oldVal);
bool cb_9003(uint16_t val, uint16_t oldVal);
// bool cb_9004(uint16_t val, uint16_t oldVal);
bool cb_9005(uint16_t val, uint16_t oldVal);
// bool cb_9006(uint16_t val, uint16_t oldVal);
bool cb_900A(uint16_t val, uint16_t oldVal);
bool cb_900B(uint16_t val, uint16_t oldVal);
bool cb_9010(uint16_t val, uint16_t oldVal);
bool cb_9011(uint16_t val, uint16_t oldVal);
bool cb_9012(uint16_t val, uint16_t oldVal);
bool cb_9013(uint16_t val, uint16_t oldVal);
bool cb_9013_func(uint16_t val, uint16_t oldVal);
bool cb_9014(uint16_t val, uint16_t oldVal);
bool cb_9014_func(uint16_t val, uint16_t oldVal);
bool cb_9015(uint16_t val, uint16_t oldVal);
bool cb_9015_func(uint16_t val, uint16_t oldVal);
bool cb_9016(uint16_t val, uint16_t oldVal);
bool cb_9016_func(uint16_t val, uint16_t oldVal);
bool cb_9018(uint16_t val, uint16_t oldVal);
bool cb_901A(uint16_t val, uint16_t oldVal);
bool cb_901B(uint16_t val, uint16_t oldVal);
bool cb_901C(uint16_t val, uint16_t oldVal);
bool cb_9024(uint16_t val, uint16_t oldVal);
bool cb_9025(uint16_t val, uint16_t oldVal);
bool cb_9026(uint16_t val, uint16_t oldVal);
bool cb_902B(uint16_t val, uint16_t oldVal);
bool cb_902C(uint16_t val, uint16_t oldVal);

bool cb_902E(uint16_t val, uint16_t oldVal);
bool cb_9037(uint16_t val, uint16_t oldVal);
bool cb_9039(uint16_t val, uint16_t oldVal);
bool cb_903B(uint16_t val, uint16_t oldVal);
bool cb_903D(uint16_t val, uint16_t oldVal);
bool cb_903E(uint16_t val, uint16_t oldVal);
bool cb_903F(uint16_t val, uint16_t oldVal);
bool cb_9043(uint16_t val, uint16_t oldVal);
bool cb_9045(uint16_t val, uint16_t oldVal);

bool cb_904F(uint16_t val, uint16_t oldVal);
bool cb_90A7(uint16_t val, uint16_t oldVal);
bool cb_90AC(uint16_t val, uint16_t oldVal);
bool cb_90B3(uint16_t val, uint16_t oldVal);
bool cb_90DB(uint16_t val, uint16_t oldVal);
bool cb_90E6(uint16_t val, uint16_t oldVal);
bool cb_90E7(uint16_t val, uint16_t oldVal);
bool cb_90EB(uint16_t val, uint16_t oldVal);
bool cb_90EF(uint16_t val, uint16_t oldVal);
// bool cb_9074(uint16_t val, uint16_t oldVal);
/*0x9200 - 0x9400*/

bool imc_write(uint16_t addr, uint16_t val, uint16_t oldVal);
bool cb_9302(uint16_t val, uint16_t oldVal);
bool cb_9303(uint16_t val, uint16_t oldVal);
bool cb_9304(uint16_t val, uint16_t oldVal);
/*0x9600 - 0x9700 */
bool cb_9600(uint16_t val, uint16_t oldVal);
bool cb_9601(uint16_t val, uint16_t oldVal);
bool cb_9602(uint16_t val, uint16_t oldVal);
bool cb_9603(uint16_t val, uint16_t oldVal);
bool cb_9604(uint16_t val, uint16_t oldVal);
bool cb_9607(uint16_t val, uint16_t oldVal);
bool cb_9608(uint16_t val, uint16_t oldVal);
bool cb_9609(uint16_t val, uint16_t oldVal);
bool cb_960A(uint16_t val, uint16_t oldVal);
bool cb_9610(uint16_t val, uint16_t oldVal);
bool cb_9611(uint16_t val, uint16_t oldVal);
bool cb_9612(uint16_t val, uint16_t oldVal);
bool cb_9613(uint16_t val, uint16_t oldVal);
bool cb_9614(uint16_t val, uint16_t oldVal);
bool cb_9615(uint16_t val, uint16_t oldVal);
/*0x9700 - 0x9800 */

/*0x9800 - 0x9C00 */

/*0xD000 - 0xD400  */

/*0xD400 - 0xD800  */
bool cb_D44B(uint16_t val, uint16_t oldVal);
bool cb_D52D(uint16_t val, uint16_t oldVal);
bool cb_D52F(uint16_t val, uint16_t oldVal);
bool cb_D531(uint16_t val, uint16_t oldVal);

/*0xD800 - 0xDA00  */
bool cb_D800(uint16_t val, uint16_t oldVal);
bool cb_D801(uint16_t val, uint16_t oldVal);
bool cb_D802(uint16_t val, uint16_t oldVal);
bool cb_D803(uint16_t val, uint16_t oldVal);
bool cb_D813(uint16_t val, uint16_t oldVal);
bool cb_D814(uint16_t val, uint16_t oldVal);
bool cb_D816(uint16_t val, uint16_t oldVal);
bool cb_D822(uint16_t val, uint16_t oldVal);

bool lookup_regCb(uint16_t addr, uint16_t val, uint16_t oldVal);
bool lookup_regCb_only(uint16_t addr, uint16_t val, uint16_t oldVal);
int BinarySearch_regcb(uint16_t addr);
int BinarySearch_multi_regs(const MULTI_WORD_REGS * multi_regs, int arr_len, uint16_t addr, int type); //type 0:startaddr, 1:endaddr

// void init_9000();
void init_9001();
void init_9002();
void init_9003();
void init_9004();
void init_9005();
void init_9006();
void init_900B();
void init_900C_900D();
void init_9012();
void init_9013();
// void init_9014();
void init_9015();
void init_9015_via_dsp();
void init_9016();
void init_9017_901A();
void init_9017_901A_via_dsp();
void init_9024();
void init_9027_902A();
void init_902B();
void init_90E6_90E7();

void init_960B_960F(void);
void init_D814();
void init_D817();
void reinit_all_dspAPI_regs();

uint32_t get_mask(uint8_t bit_end, uint8_t bit_start);
#define BIT(val, index) (((val) >> (index)) & 1)
#define BITS(val, end, start) (((val) >> (start)) & (app::msa::get_mask(end, start) >> (start)))
#define RAND16 (sys_hrc.current() & 0xffff)

// void restore_from_b410(int16_t);

float get_itla_grid(uint8_t msa_grid_spacing, uint16_t *value);
bool all_framer_PrbsChecker_disabled();
bool all_framer_PcsChecker_disabled();

void clear_update_status();
void upload_send_block();
void upload_GetDiagnosticUnitCaptureData();
void cb_B011_func(uint16_t regval, uint16_t oldVal);
void cb_B012_func(uint16_t regval, uint16_t oldVal);
void cb_B014_func(uint16_t regval, uint16_t oldVal);
void cb_9F02_func(uint16_t regval, uint16_t oldVal);

uint16_t bit_rotate(uint16_t);
typedef struct
{
    uint16_t regAddr; //sub command
    bool (*reg_callback)(uint16_t, uint16_t);
} REG_CALLBACK;

typedef struct __attribute__((__packed__)) 
{
    uint16_t regAddr; //sub command
    uint8_t multi_type; //multi_word_start:1(SET FLAG) multi_word_end:2(CLEAR FLAG), multi_word:0
    uint8_t flag_id;
} REG_MULTI;

typedef union {
    uint16_t word;
    struct {
        uint16_t state_Running_A : 1;  // 1-Assert
        uint16_t state_Commited_A : 1; // 1-Assert
        uint16_t state_Valid_A : 1;    // 1-Assert
        uint16_t state_Running_B : 1;    // 1-Assert
        uint16_t state_Commited_B : 1;    // 1-Assert
        uint16_t state_Valid_B : 1;       // 1-Assert
        uint16_t state_Version: 1;        // 1: ver_A=ver_B, 0:ver_A!=ver_B
        uint16_t rsvd : 9; // 
    } bit;
} STATEVAL;

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 1;         //
        uint16_t prgCtrl1State_RO : 1; // 1-Assert
        uint16_t prgCtrl2State_RO : 1; // 1-Assert
        uint16_t prgCtrl3State_RO : 1; // 1-Assert
        uint16_t lpwrPinState_RO : 1;  // 1-Assert
        uint16_t txDisPinState_RO : 1; // 1-Assert
        uint16_t reserved2 : 2;        //

        uint16_t processorRst_RWSC : 1;  // 1-Assert
        uint16_t softGlbAlrmTest_RW : 1; // 1-Assert
        uint16_t softPrgCtrl1_RW : 1;    // 1-Assert
        uint16_t softPrgCtrl2_RW : 1;    // 1-Assert
        uint16_t softPrgCtrl3_RW : 1;    // 1-Assert
        uint16_t softTxDis_RW : 1;       // 1-Assert
        uint16_t softLpwr_RW : 1;        // 1-Assert
        uint16_t softModuleRst_RWSC : 1; // 1-Assert
    } bit;
} B010VAL;

#if 0
typedef union {
    uint16_t word;
    struct {
        uint16_t txRefClkRate_RW : 1;             // 0-1/16, 1-1/64, not support
        uint16_t txRate_RW : 3;                   // 000b: GbE=10.31,001b: SDH=9.95,010b: OTU3=10.7,011b: OTU4=11.2,100b: OTU3e1=11.14,101b: OTU3e2=11.15,110b~111b: Reserved.
        uint16_t autoTxSquelchCtrlRW : 1;         // 0-off, 1-on
        uint16_t txMonClkCtrl_RW : 3;             //
        uint16_t txRst_RW : 1;                    // 0-normal, 1-reset
        uint16_t txFifoAutoRst_RW : 1;            // 0-not auto reset, 1-auto reset
        uint16_t txFifoRst_RW : 1;                // 0: Normal operation, 1: Reset
        uint16_t txDeskewEn_RW : 1;               // 0-normal, 1-Disable
        uint16_t txPrbsPattern_RW : 2;            // 00b:2^7,01b:2^15,10b:2^23,11b:2^31.
        uint16_t txPrbsGenEn_RW : 1;              // 0: Normal operation, 1: PRBS mode.
        uint16_t auotNetworkLaneTxSquelch_RW : 1; //
    } bit;
} B011VAL;

typedef union {
    uint16_t word;
    struct {
        uint16_t rxRefClkRate_RW : 1;               // 0-1/16, 1-1/64
        uint16_t rxRate_RW : 3;                     // 000b: GbE=10.31,001b: SDH=9.95,010b: OTU3=10.7,011b: OTU4=11.2,100b: OTU3e1=11.14,101b: OTU3e2=11.15,110b~111b: Reserved.
        uint16_t rxFifoRst_RW : 1;                  // 0: Normal, 1: Reset
        uint16_t rxMonClkCtrl_RW : 3;               //
        uint16_t rxRst_RW : 1;                      // 0-normal, 1-reset
        uint16_t rxFifoAutoRst_RW : 1;              // 0-not auto reset, 1-auto reset
        uint16_t networkLaneLoopback_RW : 1;        // 0: Normal operation, 1: Network lane loop-back.
        uint16_t lockRxMclktoRefClk_RW : 1;         //0: Normal operation, 1: Lock RX_MCLK to REFCLK.
        uint16_t rxPrbsPattern_RW : 2;              // 00b:2^7,01b:2^15,10b:2^23,11b:2^31.
        uint16_t rxPrbsCheckerEn_RW : 1;            // 0: Normal operation, 1: PRBS mode.
        uint16_t activeDecisionVoltagePhase_RW : 1; //0: not active, 1: active.
    } bit;
} B012VAL;

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 5; //
        uint16_t rxPrbsPattern1_RW : 2;                 // 00b: 2^7, 01b: 2^15, 10b: 2^23, 11b: 2^31.
        uint16_t rxPrbsGenEn_RW : 1;                    //0: Normal operation, 1: PRBS mode.
        uint16_t autoHostLaneOutputSquelchOnLOL_RW : 1; // 0: Host Lane shall not squelch on RX_LOL. 1: Host Lane shall squelch on RX_LOL
        uint16_t autoHostLaneOutputSquelchOnLOS_RW : 1; // 0: Host Lane shall not squelch on RX_LOs. 1: Host Lane shall squelch on RX_LOs
        uint16_t hostLaneLoopbackEn_RW : 1;             // 0: Normal operation, 1: Host lane loop-back.
        uint16_t reserved2 : 1;                         //
        uint16_t txPrbsPattern1_RW : 2; // 00b: 2^7, 01b: 2^15, 10b: 2^23, 11b: 2^31.
        uint16_t txPrbsChekerEn_RW : 1; //0: Normal operation, 1: PRBS mode.
        uint16_t reserved3 : 1;         //
    } bit;
} B014VAL;
#endif

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 10;                 //
        uint16_t networkTxAlignStatusSum_RO : 1; // Logical OR of all the enabled bits of Network TX AlignmentStatus Latch register
        uint16_t networkRxAlignStatusSum_RO : 1; //
        uint16_t networkRxOtnStatusSum_RO : 1;   //
        uint16_t hostRxAlignStatusSum_RO : 1;    //
        uint16_t hostTxAlignStatusSum_RO : 1;    //
        uint16_t hostTxOtnStatusSum_RO : 1;      //
    } bit;
} B017VAL; //Network/Host Alarm Status Summary

typedef union {
    uint16_t word;
    struct {
        uint16_t softGlbAlrmTestSta_RO : 1;         //
        uint16_t reserved : 2;                      //
        uint16_t vendorSpecificFaws_RO : 1;         // Logical OR of all the enabled bits of Vendor Specific FAWS Latch register
        uint16_t modExtendFuncStatusSum_RO : 1;     //
        uint16_t networkHostAlrmSum_RO : 1;         //
        uint16_t networkLaneAlrmWarning2Sum_RO : 1; //
        uint16_t moduleStateSum_RO : 1;             //
        uint16_t moduleGeneralStaSum_RO : 1;        //

        uint16_t moduleFaultSum_RO : 1;             //
        uint16_t moduleAlrmWarning1Sum_RO : 1;      //
        uint16_t moduleAlrmWarning2Sum_RO : 1;      //
        uint16_t networkLaneAlrmWarning1Sum_RO : 1; //
        uint16_t networkLaneFaultStatusSum_RO : 1;  //
        uint16_t hostLaneFaultStatusSum_RO : 1;     //Logical OR of all the enabled bits of Host Lane Fault andStatus Summary register.
        uint16_t glbAlrmAssertStatusSum_RO : 1;     //Internal status of global alarm output. 1: Asserted.
    } bit;
} B018VAL; //Global Alarm Summary

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 1;              //
        uint16_t hiPwrOn_RO : 1;            //
        uint16_t pmIntervalComplete_RO : 1; // 0: Not Done 1:Done.
        uint16_t outOfAlignment_RO : 1;     //
        uint16_t rxNetworkLOL_RO : 1;       //
        uint16_t rxLOS_RO : 1;              //
        uint16_t txHostLOL_RO : 1;          //
        uint16_t txLOSF_RO : 1;             //
        uint16_t txCmuLOL_RO : 1;           //
        uint16_t txJitterPllLOL_RO : 1;     //
        uint16_t losRefClkInput_RO : 1;     //
        uint16_t reserved2 : 2;             //
        uint16_t hwInterlock_RO : 1;        //0: If module power <= Host cooling capacity or if hardwareInterlock is not used,1: If module power > Host cooling capacity.
        uint16_t reserved3 : 2;             //
    } bit;
} B01DVAL; //Module General Status

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 2;                   //
        uint16_t pmIntervalCompleteLatch_RO : 1; // 0: Not Done 1:Done.
        uint16_t outOfAlignmentLatch_RO : 1;     //
        uint16_t rxNetworkLOLLatch_RO : 1;       //
        uint16_t rxLOSLatch_RO : 1;              //
        uint16_t txHostLOLLatch_RO : 1;          //
        uint16_t txLOSFLatch_RO : 1;             //
        uint16_t txCmuLOLLatch_RO : 1;           //
        uint16_t txJitterPllLOLLatch_RO : 1;     //
        uint16_t losRefClkInputLatch_RO : 1;     //
        uint16_t reserved2 : 2;                  //
        uint16_t hwInterlockLatch_RO : 1;        //0: If module power <= Host cooling capacity or if hardwareInterlock is not used,1: If module power > Host cooling capacity.
        uint16_t reserved3 : 2;                  //
    } bit;
} B023VAL; //Module General Status Latch

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 2;                //
        uint16_t pmIntervalCompleteEn_RW : 1; // 0: Not Done 1:Done.
        uint16_t outOfAlignmentEn_RW : 1;     //
        uint16_t rxNetworkLOLEn_RW : 1;       //
        uint16_t rxLOSEn_RW : 1;              //
        uint16_t txHostLOLEn_RW : 1;          //
        uint16_t txLOSFEn_RW : 1;             //
        uint16_t txCmuLOLEn_RW : 1;           //
        uint16_t txJitterPllLOLEn_RW : 1;     //
        uint16_t losRefClkInputEn_RW : 1;     //
        uint16_t reserved2 : 2;               //
        uint16_t hwInterlockEn_RW : 1;        //0: If module power <= Host cooling capacity or if hardwareInterlock is not used,1: If module power > Host cooling capacity.
        uint16_t reserved3 : 1;               //
        uint16_t glbAlrmMatsterEn_RW : 1;
    } bit;
} B029VAL; //Module General Status Enable

typedef union {
    uint16_t word;
    struct {
        uint16_t maxUpgradeDataBlock_RO : 15; //
        uint16_t upgradeBlockReady_RWSC : 1;   //
    } bit;
} B04CVAL; //Module Upgrade Data

typedef union {
    uint16_t word;
    struct {
        uint16_t upgradeFailReason_RO : 7;    //0: No Error1: CRC Image Error2: Length Image Error3: Flash Write Error4: Bad Image Error
        uint16_t imgCommitted_RO : 1;          //0: Image A 1: Image B
        uint16_t imgBStatus_RO : 2;            //00: No Image 01: Valid Image Present 10: Image Present is Bad
        uint16_t imgAStatus_RO : 2;            //00: No Image 01: Valid Image Present 10: Image Present is Bad
        uint16_t imgRunning_RO : 1;            //0: Image A 1: Image B
        uint16_t dldImgSerAffectStatus_RO : 1; //0: Upgrade will Not beService Affecting 1: Upgrade will be Service Affecting
        uint16_t upgradeCmdStatus_RO : 2;      //00: Idle.01: Command completed successfully.10: Command in progress.11: Command failed.
    } bit;
} B051VAL; //Module Upgrade Status

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved_RO : 8;      //
        uint16_t mdioUpgRdyTime_RO : 4; //
        uint16_t upgradeCmd_RW : 4;     //
    } bit;
} B04DVAL; //Module Upgrade Control

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 7;              //
        uint16_t uploadComplete_RO : 1;      //
        uint16_t uploadAvailable_RO : 1;     //
        uint16_t aux2RxDataOverflow_RO : 1;  //
        uint16_t aux1RxDataOverflow_RO : 1;  //
        uint16_t aux2RxDataAvailable_RO : 1; //
        uint16_t aux1RxDataAvailable_RO : 1; //
        uint16_t reserved2 : 1;              //
        uint16_t cmdErr_RO : 1;              //
        uint16_t modRdyMdioWrite_RO : 1;     //
    } bit;
} B050VAL; //Module Extended Functions Status

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 7;                   //
        uint16_t uploadCompleteLatch_RO : 1;      //
        uint16_t uploadAvailableLatch_RO : 1;     //
        uint16_t aux2RxDataOverfloLatchw_RO : 1;  //
        uint16_t aux1RxDataOverflowLatch_RO : 1;  //
        uint16_t aux2RxDataAvailableLatch_RO : 1; //
        uint16_t aux1RxDataAvailableLatch_RO : 1; //
        uint16_t reserved2 : 1;                   //
        uint16_t cmdErrLatch_RO : 1;              //
        uint16_t modRdyMdioWriteLatch_RO : 1;     //
    } bit;
} B054VAL; //Module Extended Functions Latch

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 7;                //
        uint16_t uploadCompleteEn_RO : 1;      //
        uint16_t uploadAvailableEn_RO : 1;     //
        uint16_t aux2RxDataOverflowEn_RO : 1;  //
        uint16_t aux1RxDataOverflowEn_RO : 1;  //
        uint16_t aux2RxDataAvailableEn_RO : 1; //
        uint16_t aux1RxDataAvailableEn_RO : 1; //
        uint16_t reserved2 : 1;                //
        uint16_t cmdErrEn_RO : 1;              //
        uint16_t modRdyMdioWriteEn_RO : 1;     //
    } bit;
} B057VAL; //Module Extended Functions Enable

typedef union {
    uint16_t word;
    struct {
        uint16_t reserved : 10;                //
        uint16_t transactionBlockErrCode : 2;   //0: No Error\1: CRC Error
        uint16_t transactionAbort : 1;          //
        uint16_t transactionBlockProcessed : 1; //1: DONE 0: NOT DONE.
        uint16_t transactionLastBlock : 1;      //1: Last Block in the current transaction.0: More blocks in the current transaction.
        uint16_t transactionBlockReady : 1;     //
    } bit;
} AUX_INTERFACE_VAL; //B05A, B05B, B05C, B05D

typedef union {
    uint16_t word;
    struct {
        uint16_t channelNo_RW : 10;
        uint16_t enArbitrayTxMinFreq : 1; //0: Disabled.1: Enabled, With this bit set to Enabled thehigh resolution registers detailed in Section12.6 of Addendum A shall be used
        uint16_t reserved : 2;
        uint16_t gridSpacing : 3; //000b: 100 GHz grid spacing
                                 //001b: 50 GHz grid spacing
                                 //010b: 33 GHz grid spacing
                                 //011b: 25 GHz grid spacing
                                 //100b: 12.5 GHz grid spacing
                                 //101b: 6.25 GHz grid spacing
    } bit;
} NETWORK_TX_RX_CH_CTRL; //B400-B40F Network Lane n TX Channel Control

//Host Lane VR1
typedef union {
    uint16_t word;
    struct {
        uint16_t txHostLOL : 1;     //TX IC Lock Indicator, (FAWS_TYPE_B) 0: Locked,1: Loss of lock.
        uint16_t laneTxFifoErr : 1; //Lane specific TX FIFO error. (FAWS_TYPE_B) 0: Normal, 1: Error
        uint16_t txHostLOS : 1;     // MSA extension: 0 = signal okay; 1 = loss of signal
        uint16_t reserved : 13;
    } bit;
} HOST_FAULT_STATUS; //B600-B60F Host Lane m Fault and Status
//B610-B61F Host Lane m Fault and Status Latch
//B620-B62F Host Lane m Fault and Status Enable

typedef union {
    uint16_t word;
    struct {
        uint16_t signalEmphasis : 4; //Pre/De-emphasis = N * 0.5 dB, N = 0, �5
        uint16_t reserved : 4;
        uint16_t signalEqualizeGain : 5; //
        uint16_t reserved2 : 2;
        uint16_t signalEqualizeMode : 1; //0: Auto, 1: Manual
    } bit;
} HOST_LANE_CTRL; //B640-B64F Host Lane m Control

typedef union _AD_HOC_TYPE_U_ {
    uint16_t data_word;
    struct
    {
        uint16_t Mantissa : 10; // bit9~0
        uint16_t Exponent : 6;  // bit15~10
    } data_bit;
} AD_HOC_TYPE_u;

typedef union {
    uint16_t word;
    struct {
        uint16_t deskew_error : 1;      //Lanes deskew error
        uint16_t pcs_bip : 1;           //Ingress PCS BIP Error Blocks detected
        uint16_t pcs_hi_ber : 1;        //High BER Detected
        uint16_t remote_degraded : 1;   //Remote Fault Detected
        uint16_t local_degraded : 1;    //Local Fault Detected
        uint16_t fec_align_changed : 1; //FEC alignment changed event
        uint16_t pcs_error : 1;         //Ingress PCS Error Blocks detected
        uint16_t pcs_invalid : 1;       //PCS Invalid block detected
        uint16_t blk_lol : 1;           //Loss of Block Lock
        uint16_t am_lol : 1;     //Loss of Alignment Marker Lock
        uint16_t rf : 1;     //Remote Fault
        uint16_t lf : 1;     //Local Fault
        uint16_t los_sync : 1;     //Loss of Synchronization
        uint16_t loa : 1;           //Loss of Alignment
        uint16_t rsvd : 2;     //
    } bit;
} VAL97DD; //Ethernet Alarm

typedef union {
    uint16_t word;
    struct {
        uint16_t sm_bip : 1;    //SM BIP8 Indication
        uint16_t ais : 1;       //Alarm Indication Signal 
        uint16_t bersd : 1;     //Bit Error Rate Signal Degrade
        uint16_t bdi : 1;       //BackWard Defect Indication
        uint16_t tim : 1;       //Trace Identifier Mismatch
        uint16_t fed : 1;       //FEC Excessive Degrade (for line only)
        uint16_t fdd : 1;       //FEC Detected Degrade (for line only)
        uint16_t lom_e : 1;     //Loss of MultiFrame(egress)
        uint16_t lom_i : 1;     //Loss of MultiFrame(ingress)
        uint16_t lof_e : 1;     //Loss Of Frame(egress) 
        uint16_t lof_i : 1;       //Loss Of Frame(ingress) 
        uint16_t los : 1;       //Loss Of Signal (for client only)
        uint16_t rsvd : 4;      //
    } bit;
} VAL97E0; //OTUCn/OTU4 Alarm

#define SUPPORT_COMPONENTS_COUNT 5 // main, slave, dsp, ITLA, config, ITLA_download
#define COMPONENT_IDX_MAIN 0
#define COMPONENT_IDX_SLAVE 1
#define COMPONENT_IDX_DSP 4
#define COMPONENT_IDX_ITLA 5
#define COMPONENT_IDX_CONFIG 6
#define COMPONENT_IDX_NVR 7


#define REGS_MEMORY_ADDR(x) (sys_ddbg._regs + BULK_DATA_REDEFINE_OFFSET + (x) - 0xBC00)

enum npsbf_component { 
                IDX_MAIN = 0,
                IDX_SLAVE,
                IDX_DSP = 4,
                IDX_ITLA,
                IDX_CONFIG,
                IDX_NVR, 
                IDX_MAX,
                IDX_ENCRYPT_FLAG = 15, //add bit15 for dspfw_encryption_flag
                };

typedef struct {
    uint8_t is_valid;
    uint32_t revision;
    uint32_t len;
    uint32_t crc32;
    uint32_t blocks_start;
    uint32_t blocks_end; 
    // uint32_t stored_addr;
    // bool (*erase_stored_image)(void);
} NPSBF_COMPONENT;

typedef struct {
    uint8_t format_is_valid;
    uint32_t block_nr;
    uint32_t max_block_size;

    uint32_t header_identifier;
    uint16_t header_revision;
    uint16_t header_component_valid_flags;

    NPSBF_COMPONENT components[npsbf_component::IDX_MAX];
} NPSBF;


class MSA {
  public:
    enum class REG_TYPE : uint8_t {
        CFP_NVR = 1,
        USER_NVR,
        VENDOR_NVR,
        MODULE_VR1,
        NETWORK_VR1,
        NETWORK_VR2,
        HOST_VR1,
        NETWORK_PM_VR2,
        BULK_DATA_VR,
        BULK1_DATA_VR,
        VENDOR_PRIVATE,
        EXT_VENDOR_PRIVATE,
#if HAS_ODCC        
        ODCC_PRIVATE,
        // CDB_0xAC00,
#endif        
        VENDOR_0x9600,      //Test Function
        VENDOR_0x9700,      //Alarms&OpticalMons
        VENDOR_0x9800,      //PerformanceMons_PMCycle
        VENDOR_0x9E00,      //PerformanceMons_PMCycle
        CFG_COMMON_PRIVATE,
        CFG_OTHER_PRIVATE,
        VENDOR_0xD800,
        INVALID_REG
    };

    enum class IMAGE_STATE : uint8_t {
        INIT =0,
        SA1,     //running at A, A valid, B preValue
        SA2,     //running at A, A valid, B invalid
        SA3,     //running at A, A B both valid
        SA4,     //trial running at B, A B both valid
        SA5,     //running at A, valid, A B same
        SB1,     //running at B, B valid, A preValue
        SB2,     //running at B, B valid, A invalid
        SB3,     //running at B, A B both valid
        SB4,     //trial running at A, A B both valid
        SB5,      //running at B, valid, A B same
    };
#ifdef DEBUG
    static constexpr char state_str[][5] = {"INIT","SA1","SA2","SA3","SA4","SA5","SB1","SB2","SB3","SB4","SB5"};
#endif
    enum class UPGRADE_COMMAND_STATUS : uint8_t {
        IDLE = 0,
        COMPLETED,
        IN_PROGRESS,
        FAILED
    };

    enum class UPGRADE_FAILURE_REASON : uint8_t {
        NO_ERROR = 0,
        CRC_IMAGE_ERROR,
        LENGTH_IMAGE_ERROR,
        FLASH_WRITE_ERROR,
        BAD_IMAGE_ERROR,
        OTHER_ERROR    // ext
    };



    static constexpr int CFP_NVR_BASEADDR = 0x8000;
    static constexpr int CFP_NVR_SIZE = 0x200;

    static constexpr int CFP_VENDOR_NVR_BASEADDR = 0x8400;
    static constexpr int CFP_VEDNOR_NVR_SIZE = 0x100;

    static constexpr int CFP_USER_NVR_BASEADDR = 0x8800;
    static constexpr int CFP_USER_NVR_SIZE = 0x100;

    static constexpr int VENDOR_PRIVATE_BASEADDR = 0x9000;
    static constexpr int VENDOR_PRIVATE_SIZE = 0x200;

    static constexpr int EXT_VENDOR_PRIVATE_BASEADDR = 0x9200;
    static constexpr int EXT_VENDOR_PRIVATE_SIZE = 0x200; // 0x9200 - 0x9400

    static constexpr int ODCC_PRIVATE_BASEADDR = 0x9400;
    static constexpr int ODCC_PRIVATE_SIZE = 0x200;

    // static constexpr int VENDOR_0xAC00_BASEADDR = 0xAC00;
    // static constexpr int VENDOR_0xAC00_SIZE = 0x400; // 0xAC00 - 0xB000

    static constexpr int VENDOR_0x9600_BASEADDR = 0x9600;  //Test Function
    static constexpr int VENDOR_0x9600_BUFF_ADDR = 0x9630;  //0x9630,Test Function BUFFER, before RW, after RO
    static constexpr int VENDOR_0x9600_SIZE = 0x100; // 0x9600 - 0x9700     

    static constexpr int VENDOR_0x9700_BASEADDR = 0x9700;   //Alarms&OpticalMons
    static constexpr int VENDOR_0x9700_SIZE = 0x100; // 0x9700 - 0x9800  

    static constexpr int VENDOR_0x9800_BASEADDR = 0x9800;   //PerformanceMons_PMCycle
    static constexpr int VENDOR_0x9800_SIZE = 0x400; // 0x9800 - 0x9C00  

    static constexpr int VENDOR_0x9E00_BASEADDR = 0x9E00;   //PerformanceMons
    static constexpr int VENDOR_0x9E00_SIZE = 0x200; // 0x9E00 - 0x9FFF

    // static constexpr int CDB_REGS_BASEADDR = 0xAC00;   //Common Data Block Registers
    // static constexpr int CDB_REGS_SIZE = 0x400;       // 0xAC00 - 0xB000 

    static constexpr int MODULE_VR1_BASEADDR = 0xB000; //Command/Setup/Control/FAWS
    static constexpr int MODULE_VR1_SIZE = 0x80;       // 0xB000-B07F (Actually to B05D), total 128 address space, 34(b05e-b08d) free address

    static constexpr int NETWORK_VR1_BASEADDR = 0xB180; //Network Lane FAWS/Status
    static constexpr int NETWORK_VR1_SIZE = 0xB290 - 0xB180; // 0x110;      // 0xB180-B290

    static constexpr int NETWORK_VR2_BASEADDR = 0xB300; //Network Lane Control/Data, OTN/FEC-related
    static constexpr int NETWORK_VR2_SIZE = 0xB5D8 - 0xB300; 

    static constexpr int HOST_VR1_BASEADDR = 0xB600; //Host Lane FAWS/Contrl/Status, OTN/FEC-related
    static constexpr int HOST_VR1_SIZE = 0xB744 - 0xB600; // 0x150;  // 0xB600-B750 (Actually to B743) 

    static constexpr int NETWORK_PM_VR2_BASEADDR = 0xB800; //NETWORK Lane Modulation Format Dependent
    static constexpr int NETWORK_PM_VR2_SIZE = 0xBA40 - 0xB800; // 0x240;      // 0xB800-BA40

    static constexpr int BULK_DATA_VR_BASEADDR = 0xBC00; //0xbc00
    static constexpr int BULK_DATA_SIZE = 0x200; //used for download, memeory located at sys_ddbg._regs +1, 0xBC00-BDFF, total 256*2 address space

    static constexpr int BULK1_DATA_VR_BASEADDR = 0xBE00;   //0xbe00
    static constexpr int BULK1_DATA_SIZE = 0x200; //used for upload, memeory located at sys_ddbg._regs +1, 0xBE00-BFFF, total 256*2 address space

    static constexpr int CFG_COMMON_BASEADDR = 0xD000;
    static constexpr int CFG_COMMON_SIZE = 0x400; // 0xD000 - 0xD400 

    static constexpr int CFG_OTHER_BASEADDR = 0xD400;
    static constexpr int CFG_OTHER_SIZE = 0x400; // 0xD400 - 0xD800 

    static constexpr int VENDOR_0xD800_BASEADDR = 0xD800;
    static constexpr int VENDOR_0xD800_SIZE = 0x200; // 0xD800 - 0xDA00 

    static constexpr int BULK_DATA_REDEFINE_OFFSET = 0x1;  //map BULK_DATA_VR buff to sys_ddb._regs[1]
    //PRG_ALRM1-3 Source Select: Alarm Source Code(0xB008,0xB009,0xB00A)
    static constexpr uint8_t PRGALRM_NOT_ACTIVE = 0;
    static constexpr uint8_t PRGALRM_HIPWRON = 1;
    static constexpr uint8_t PRGALRM_READY = 2;
    static constexpr uint8_t PRGALRM_FAULT = 3;
    static constexpr uint8_t PRGALRM_RX_ALRM = 4; // RX_LOS + RX_NETWORK_LOL
    static constexpr uint8_t PRGALRM_TX_ALRM = 5; // TX_LOSF + TX_HOST_LOL + TX_CMU_LOL
    static constexpr uint8_t PRGALRM_RX_NETWORK_LOL = 6;
    static constexpr uint8_t PRGALRM_TX_LOSF = 7;
    static constexpr uint8_t PRGALRM_TX_HOST_LOL = 8;
    static constexpr uint8_t PRGALRM_OOA = 9;
    static constexpr uint8_t PRGALRM_MODULE_WRITE_READY = 10;
    static constexpr uint8_t PRGALRM_RX_LOF = 11;      

    static constexpr uint8_t DIRECTION_INGRESS = 1;
    static constexpr uint8_t DIRECTION_EGRESS = 2;

    // void rxlos_config();
    // void rxlos_dis();

    MSA();
    static constexpr uint32_t NPSBF_MAGIC_WORD = 0xACF22021;
    void image_state(IMAGE_STATE);
    IMAGE_STATE image_state();
    bool image_state_is_SA();
    bool image_state_is_SB();
    void image_state_init();

    uint8_t fw_download_start();
    void fw_block_done();
    uint8_t fw_download_complete();
    uint8_t fw_download_abort();
    uint8_t run_image_A();
    uint8_t run_image_B();
    uint8_t copy_image_AB();
    uint8_t copy_image_BA();
    uint8_t commit_image_A();
    uint8_t commit_image_B();
    
    //reg write
    static MSA::REG_TYPE within(uint16_t addr);
    static void write_command_error(uint16_t addr, uint16_t val, uint16_t status, bool needAlarm);
    //external_write
    static void external_write(uint16_t addr, uint16_t val);
    static void external_write_sub(uint16_t addr, uint16_t val, REG_TYPE regType);
    //internal_write
    static void internal_write(uint16_t addr, uint16_t val);
    static void internal_write_latch(uint16_t addr, uint16_t val);
    static void internal_bits_write(uint16_t addr, uint16_t bits, uint16_t val);
    static void internal_bits_write_latch(uint16_t addr, uint16_t bits, uint16_t val);
    static inline void internal_write_bits(uint16_t addr, uint16_t bits, uint16_t val) { internal_bits_write(addr, bits, val); }
    static inline void internal_write_bits_latch(uint16_t addr, uint16_t bits, uint16_t val) { internal_bits_write_latch(addr, bits, val); }
    static void internal_write_bit(uint16_t addr, uint8_t idx, uint8_t val);
    static void internal_write_bit_latch(uint16_t addr, uint8_t idx, uint8_t val);
    static void internal_write_bitx(uint16_t addr, uint8_t bit_end, uint8_t bit_start, uint16_t data);
    static void internal_write_bitx_latch(uint16_t addr, uint8_t bit_end, uint8_t bit_start, uint16_t data);
    // static void internal_write_multiword(uint16_t start_addr, uint8_t* data, uint8_t datasize);
    static void internal_write_multiword(uint16_t start_addr, uint8_t* data, uint8_t datasize, uint16_t step=1);
    static void internal_write_multiword_sub(uint16_t start_addr, uint8_t* data, uint8_t datasize, REG_TYPE regType);

    static void internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian, uint16_t step=1);
    static void internal_write_uint48(uint16_t start_addr, uint64_t data, uint8_t endian, uint16_t step=1);
    static void internal_write_string(uint16_t start_addr, uint8_t *data, uint16_t data_len, uint8_t endian);
    
    static void internal_write_uint32(uint16_t start_addr, uint32_t data, uint8_t endian, uint16_t step=1); 
    static void internal_write_uint32_latch(uint16_t start_addr, uint32_t data, uint8_t endian, uint16_t step=1);   
    static void internal_write_float(uint16_t start_addr, float data, uint8_t endian, uint16_t step=1);
    static bool set_status_latch_bit(uint16_t status_addr, uint8_t status_bit_idx, uint16_t latch_addr, uint8_t latch_bit_idx, uint8_t status_bit_value, bool is_two_way);
    void clear_all_9600_test_buffer();
    void clear_all_9700_alarm_opmon_buf();

    //reg read
    // internal read
    static uint16_t internal_read(uint16_t addr); //internal read, no cor
    static uint16_t internal_read_sub(uint16_t addr, REG_TYPE regType); // internal read, no cor
    static inline bool internal_read_bit(uint16_t addr, uint8_t bit_idx) { return (bool)(internal_read(addr) >> bit_idx & 1); }                
    static uint32_t internal_read_uint32(uint16_t start_addr, uint8_t endian);
    static uint64_t internal_read_uint48(uint16_t start_addr, uint8_t endian);
    static uint64_t internal_read_uint64(uint16_t start_addr, uint8_t endian);
    static void internal_read_string(uint16_t start_addr, uint16_t reg_len, uint8_t *data, uint8_t endian);
    static float internal_read_float(uint16_t start_addr, uint8_t endian);   

    //external_read
    static uint16_t external_read(uint16_t addr);
    static uint16_t external_read_sub(uint16_t addr, REG_TYPE regType);
    void cor(uint16_t addr);
    void cor_sub(uint16_t addr, REG_TYPE regType);    
    static uint16_t read_nvr_word(uint16_t addr);          // read word from NVR addr
    static uint16_t external_read_nvr_word(uint16_t addr); // external read word from two NVR addr

    void clear_ErrorCorrection_regs() {
        memset((void*)(&_vendor_private[0x9050 - VENDOR_PRIVATE_BASEADDR]), 0, (size_t)(2*(0x9095-0x9050)));
        memset((void*)(&_vendor_private[0x9098 - VENDOR_PRIVATE_BASEADDR]), 0, (size_t)(2*(0x90A5-0x9098)));

    }

    void stat_pm_over_interval();  


    bool is_TX_DISs();
    bool is_MOD_LOPWRs();

    void regs_init();   

    bool anyNvrPasswordIsVerified();
    void refresh_user_nvr_crc(uint16_t len);
    void save_user_nvr();
    void restore_user_nvr();
    void init_vendor_nvr();
    uint8_t get_grid_by_nvr();
    static uint8_t getNVRChecksum(uint16_t addr, uint16_t len);
    static uint32_t getNvrMinLaserFrequency();
    static uint32_t getNvrMaxLaserFrequency();
    
    void prgAlrm_process();
    void prgAlrm_process_one(app::vio::DIO *prgAlarmPin, uint8_t prgAlrmSrc, uint8_t*, bool*);
    void getHostRXStatusData(uint8_t lane);     //for cb_B64x()
    uint16_t convert_to_AH_HOC_type(uint64_t decimalData);
    void write_exponent_odcc(uint16_t addr, float val);


    static void check_itla_is_ready();
    static void check_abc_is_ready();
    static void wait_itla_is_ready(uint8_t seconds);
    static void wait_abc_is_ready(uint8_t seconds);
    static void wait_itla_abc_is_ready(uint8_t seconds);  

    static inline bool ENABLE_SIOP_B018_ALRM() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_Siop_B018_Alrm);
    }

    static inline bool DISABLE_CRC_EN() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisCrcEn);
    }

    static inline bool DISABLE_CD_REPORT() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisCdReport);
    }

    static inline bool DISABLE_POLLING() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisPoll);
    }

    static inline void DISABLE_POLLING(bool dis) {
        internal_write_bit(0xD801, Bit_D801_DisPoll, dis);
    }

    static inline bool DISABLE_AVS() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisAvs);
    }

    static inline bool DISABLE_PM() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisPm);
    }

    static inline void DISABLE_PM(bool dis) {
        internal_write_bit(0xD801, Bit_D801_DisPm, dis);
    }

    static inline bool DISABLE_DSP_TEMP() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisDspTemp);
    }

    static inline bool DISABLE_OTN_PM() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisOtnPm);
    }

    static inline bool DISABLE_OTN_ALARMS() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisOtnAlrm);
    }

    static inline bool DISABLE_ETHERNET_ALARMS() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisEthAlrm);
    }

    static inline bool DISABLE_DDM_ICR_PI_LOOP() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisIcrLoop);
    }

    static inline bool DISABLE_SOA_PW_CTRL() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisSoaPWCtrl);
    }

    static inline bool ENABLE_DSP_HITLESS_DOWNGRADE() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_EnHitlessDowngrade); 
    }

    static inline bool DISABLE_MONITOR_COMPONENTS() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisMonSlave); 
    }

    static inline bool DISABLE_SIOP_CTRL_LOOP() {
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisSiopCtrl); 
    }

    static inline bool DISABLE_ABC_DMA_MODE() { // False(0): Method_DMA  True(1): Method_GPT
        return MSA::internal_read_sub(0xD801, REG_TYPE::VENDOR_0xD800) & (1 << Bit_D801_DisDmaAbc); 
    }
    
    static inline uint16_t CURRENT_DSP_IMAGE_ID() { //Image id 0: A, 1:B
        return MSA::internal_read_sub(0x902b, REG_TYPE::VENDOR_PRIVATE) & 0b1; 
    }

    static inline void SET_DSP_IMAGE_ID(uint16_t id) { //Image id 0: A, 1:B
        MSA::internal_word_write_sub(0x902b, id, REG_TYPE::VENDOR_PRIVATE); 
    }

    void set_multi_word_flag(uint16_t addr);
    bool check_multi_word_flag(uint16_t addr);

    bool multi_word_flag(int id) {
        return (bool)(_multi_word_flags & (1 << id));
    }

    void multi_word_flag(int id, bool state) {
        auto old_flags = _multi_word_flags;
        old_flags &= ~(1 << id);
        old_flags |= state ? (1 << id) : 0;
        _multi_word_flags = old_flags;
    }

    static void set_multi_word_read_flag(REG_TYPE regType, uint8_t val);
    static bool check_multi_word_read_flag(REG_TYPE regType);
    static void auto_set_multi_word_read_flag(uint16_t addr, REG_TYPE regType);

    static void msa_init_variable();
    static uint32_t itlaStatusF; //0x20 reg, init: 0
    static uint32_t itlaStatusW; //0x21 reg, init: 0
    static uint8_t msm_cur_state;  //fsm_state
    // uint8_t networkCheckerEn = 0; // network checker 
    // uint8_t hostUnframeCheckerEn = 0; // host unframe checker
    // uint8_t hostFramePrbsCheckerEn = 0; // host frame checker
    static uint8_t pmInterval;          // init: 0, 0:1s, 1:2s, 7:8s, ..., 63:64s
    static bool HW_interlock;           // init: 0
    static bool INIT_DONE;      // init: false
    static bool rxSquelchOnLOL;        // init: false
    static bool rxSquelchOnLOLStatus;  // init: false
    static bool rxLosStaus;            // init: false
    static bool rxLolStaus;
    // static bool nvrDownloaded; // = false;
    static bool userNvrPasswordVerified;   // init: false
    static bool vendorNvrPasswordVerified; // init: false

    static uint8_t prgAlarm1Src;        // init: MSA::PRGALRM_HIPWRON
    static uint8_t prgAlarm2Src;      // init: MSA::PRGALRM_READY
    static uint8_t prgAlarm3Src;      // init: MSA::PRGALRM_FAULT

    //  performance monitor
    // PM_STAT pm_count[5][2];
 
    // uint64_t accum_uncorrect_ingress_allframer_accum;
    // uint64_t accum_uncorrect_egress_allframer_accum;
    // unsigned long long fwDownloadAddr = mcu::flash::FLASH::INACTIVE_IMAGE_BASE;
    static uint16_t theB011ValOld;
    static uint16_t theB012ValOld;
    static uint16_t theB014ValOld;
    static uint16_t theB400ValOld;
    static uint16_t theB430ValOld;
    // static uint16_t defaultVal_9015; // pcs_mode
    static uint16_t the9013ValOld;
    static uint16_t the9014ValOld;
    static uint16_t the9015ValOld;
    static uint16_t the9016ValOld;

    static bool dis_abc_polling;
    static bool dis_vcc_detect;
      
    static bool flag_DspFwLoad;
    static bool flag_DspBringUp;
    static bool flag_ItlaRdy;
    static bool flag_AbcLock;
    static bool flag_ApcLock;

    static bool check_itla_isReady_en;
    static bool check_abc_isReady_en;
    static bool upgrade_with_itla;
    static bool upgrade_between_encrrypt_unencrypt_dsp;
    
    static uint32_t overtemp_sec_start;
    static uint32_t overtemp_sec_current;
    // uint32_t overtemp_sec_end;
    // uint32_t overtemp_hour_current;
    static uint32_t overtemp_hour_keep_current;
    static uint32_t overtemp_hour_keep;
    static uint32_t overtemp_hour_accum;
    // uint32_t overtemp_hour_keep_max;

    static VAL97DD val_97dd; //ethernet alarm
    static VAL97E0 val_97e0; //OTUCn/OTU4 Alarm
    static B01DVAL val_b01d;   //Module General Status
    static B023VAL val_b023;   //Module General Status Latch

    static uint16_t itla_delay_ms;
    static bool hold_power_after_fault;
    
  private:

    static void internal_word_write(uint16_t addr, uint16_t val);
    static void internal_word_write_sub(uint16_t addr, uint16_t val, REG_TYPE regType);

    uint8_t *_cfp_nvr_ptr;

    static uint8_t _user_nvr[CFP_USER_NVR_SIZE];
    static uint8_t _vendor_nvr[CFP_VEDNOR_NVR_SIZE];
    static uint16_t _module_vr1[MODULE_VR1_SIZE];
    static uint16_t _network_vr1[NETWORK_VR1_SIZE];
    static uint16_t _network_vr2[NETWORK_VR2_SIZE];
    static uint16_t _host_vr1[HOST_VR1_SIZE];
    static uint16_t _network_pm_vr2[NETWORK_PM_VR2_SIZE];
    static uint16_t _vendor_private[VENDOR_PRIVATE_SIZE];
	static uint16_t _ext_vendor_private[EXT_VENDOR_PRIVATE_SIZE];
    static uint16_t _odcc_private[];
    // static uint16_t _vendor_0xAC00[];
    static uint16_t _vendor_0x9600[VENDOR_0x9600_SIZE];
    static uint16_t _vendor_0x9700[VENDOR_0x9700_SIZE];
    static uint16_t _vendor_0x9800[VENDOR_0x9800_SIZE];
    static uint16_t _vendor_0x9E00[VENDOR_0x9E00_SIZE];
    // static uint16_t _cdb_regs[CDB_REGS_SIZE];
    uint16_t *_cfp_cfg_common_ptr;
    uint16_t *_cfp_cfg_other_ptr;

    static uint16_t _vendor_0xD800[VENDOR_0xD800_SIZE];
    // static uint16_t _v9f02;
    uint32_t _multi_word_flags;
    uint8_t _multi_word_read_flag[32]; // 1:read in process, 0: not in read, idx = (int)(REG_TYPE) - 1, each REG_TYPE share one flag   
    static uint8_t _v81ff, _v807f;  //NVRChecksum

};


} // namespace msa
} // namespace app

extern app::msa::MSA sys_msa;

#ifdef DEBUG
extern "C"  void vTaskGetCombinedRunTimeStats(char *pcWriteBuffer, unsigned long uxClear);
extern "C"  void vTaskClearUsage();
#endif
