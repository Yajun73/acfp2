/*====================================================================
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------
*/

/**
 * @brief IMC (Inter-MCU Communication) Header file
 *
 */

#include <cassert>
#include <stdint.h>
#include "app_debug.h"
#include "mcu_i2c.h"
#include "util_ao.h"
#include "util_debug.h"
#include "app_msa.h"
#include "app_vio.h"

#define IMC_MUTEX_EN 1
#define IMC_READ_MSA_ERR 0xffffffff

namespace utils {
namespace imc {

constexpr uint16_t IMC_SLAVE_ADDR = 0x80;

constexpr uint8_t IMC_TRY_COUNT = 3;
constexpr uint8_t IMC_RETURN_OK = 0;
constexpr uint8_t IMC_RETURN_TIMEOUT = -9;
constexpr uint8_t IMC_TIMEOUT_IN_SECONDS = 3;


// int8_t wait_for_cip();
// void imc_reset();

class IMC_Master {
  public:
    IMC_Master(mcu::i2c::I2C_BasicMaster &,utils::rtos::mutex &);
    ~IMC_Master() = default;
    static constexpr int IMC_BASEADDR = 0x9C00;
    static constexpr int IMC_DDB_SIZE = 0x200;
    static uint16_t _regs_shadow[IMC_DDB_SIZE];

    int regw(uint16_t addr, uint16_t val);
    uint16_t regr(uint16_t addr);
    void regw_dld(uint16_t reg_addr, const uint8_t *datap, size_t len);
    void regr_dld(uint16_t reg_addr, uint8_t *datap, size_t len);
    void regw_float(uint16_t start_addr, float data, uint8_t endian);
    float regr_float(uint16_t start_addr, uint8_t endian);
    bool wait_for_idle();
    // uint8_t wait_for_cip();
    void imc_reset(); // notify abc to reset i2c
    bool forward_to_slave(uint16_t _9c00);
    void crc_insert();
    bool crc_check();
    void resetImcSlave();
    utils::rtos::mutex &_mutex;

    void mutex_acquire() {
      osStatus_t ret = _mutex.acquire(osWaitForever);
    }
    void mutex_release() {
      osStatus_t ret = _mutex.release();
    }
    inline __attribute__((always_inline)) const osThreadId_t mutex_owner_id() {
      return _mutex.owner().id();
    }
    void mutex_reCreate() {
      _mutex.reCreate();
    }
  private:
    mcu::i2c::I2C_BasicMaster &_i2cm;
    bool idle();
    bool cip();
}; // namespace imc


class IMC_DIO {
  public:
    IMC_DIO(int id) : _id{id} {}
    ~IMC_DIO() = default;

    bool state(void);
    void state(bool);

  private:
    int _id;
};

class IMC_AIN {
  public:
    IMC_AIN(int id) : _id{id} {}
    ~IMC_AIN() = default;

    void val(float &, uint16_t &);

  private:
    int _id;
};

class IMC_AOUT {
  public:
    IMC_AOUT(int id) : _id{id} {}
    ~IMC_AOUT() = default;

    // void val(float &, uint16_t &);
    void vals(uint16_t &, float &);
    void aval(float);
    void dval(uint16_t);

  private:
    int _id;
};

class IMC_ABC {
  public:
    IMC_ABC() = default;
    ~IMC_ABC() = default;

    void setting(int freq, int amp, int theta, int iter);
    void setting(int &freq, int &amp, int &theta, int &iter);

    void pid(int ph, float p, float i, float d, float i_min, float i_max);
    void pid(int ph, float &p, float &i, float &d, float &i_min, float &i_max);

    void service(uint16_t sta);
    uint16_t service(void);

    void polarity(uint16_t ph, uint16_t pol);
    uint16_t polarity(uint16_t ph);

    void theta(uint16_t ph, int t);
    uint16_t theta(uint16_t ph);

    void stage(uint16_t ph, uint16_t t);
    uint16_t stage(uint16_t ph);
    uint16_t stage_get_all(void);

    void method(uint16_t ph, int t);
    uint16_t method(uint16_t ph);
    
    void vga_base(uint16_t dval); //vga_dval without gain
    uint16_t vga_base(void);      //vga_dval without gain
    
    void vga_gain_base(uint16_t val); //vga_dval with gain for child 
    uint16_t vga_gain_base(void);     //child vga_dval with gain for child 
    
    void vga_gain_base_parent(uint16_t val); //vga_dval with gain  for parent
    uint16_t vga_gain_base_parent(void);     //vga_dval with gain for parent

    void demodCalcFactor_child(float val); 
    float demodCalcFactor_child(void);     

    void demodCalcFactor_parent(float val); 
    float demodCalcFactor_parent(void); 

    void vga_debug_gain(uint16_t val); //vga_debug_gain
    uint16_t vga_debug_gain(void);      //vga_debug_gain

    void ServoMethod(uint8_t);
    uint16_t ServoMethod();

    void pid_initialize();

    float curr_demod(uint16_t ph);
    void average_all_demod(float* demod, uint16_t cycle_count) ; 

    void enDacSet(bool en);
    bool enDacSet();

    bool wait_ready(uint16_t timeout_s =10);
    bool force_relock(uint16_t vga_base_set=1);
    void test_demod_under_offset_and_vga_gain_base(uint16_t* child_demod, uint16_t *parent_demod, uint16_t vga_gain_base_set=8, uint8_t vga_type=0, float bias_offset=0.05, uint16_t cycle=10, float demodFactor=156.0f, bool en_demodfactor=false);
    bool search_best_vga_gain_base(uint8_t *DemodCalcFactorAdj, float *DemodCalcFactor_ratio, uint16_t* vga_range_low, uint16_t* vga_range_high, uint16_t* min_offset, uint16_t* vga_cali, uint16_t demod_tar=1000, uint16_t tar_offset=300, uint8_t vga_type=0, uint16_t vga_start=1*8, uint16_t vga_end=6*8, uint16_t vga_step=1*8, float bias_offset=0.05, uint16_t cycle=10, bool select_min=false);
    void calib_vga(uint16_t demod_tar, uint16_t tar_offset, uint8_t vga_type=0, float bias_offset=0.05, uint16_t cycle=10, bool save_cfg=false, bool en_check=false);
    void init_vga();
    
    uint64_t service_start_ticks = 0;
    app::vio::AOUT bias_dac[6] ={ {app::vio::AOUT::ID::PH_XP_DAC},  
                                  {app::vio::AOUT::ID::PH_XI_DAC},
                                  {app::vio::AOUT::ID::PH_XQ_DAC},
                                  {app::vio::AOUT::ID::PH_YP_DAC},
                                  {app::vio::AOUT::ID::PH_YI_DAC},
                                  {app::vio::AOUT::ID::PH_YQ_DAC}};
    bool vga_calib_print=false;
};

class IMC_CDM_DRV {
  public:
    IMC_CDM_DRV() = default;
    ~IMC_CDM_DRV() = default;
    void initialize_cfg();
    void regw_noread(uint32_t regv);
    uint16_t regr(uint16_t addr);
    void regw(uint32_t regw_addrvalue, uint16_t timeout=5);
    void drv_type();
    void gain(uint16_t ch, uint16_t g);
    uint16_t gain(uint16_t ch);
    void peakctl(uint16_t ch, uint16_t p);
    uint16_t peakctl(uint16_t ch);
    uint16_t peak_detector(uint16_t ch);
    uint16_t temperature();
    void squelch_all(bool);
    bool squelch_all(void);
};

class IMC_UPGRADE {
  public:
    IMC_UPGRADE() = default;
    ~IMC_UPGRADE() = default;
    void upgrade_start();
    bool block_done(uint16_t length, uint16_t *data);
    bool download_complete();
    bool run_image_A();
    bool run_image_B();
    bool run_image_A_force_no_hitless();
    bool run_image_B_force_no_hitless();
    void copy_image();
    bool commit_image_A();
    bool commit_image_B();
    uint64_t version();

  private:
    bool run_image(uint8_t id);
    bool commit_image(uint16_t image);
};

class IMC_ABC_MCU {
  public:
    IMC_ABC_MCU() = default;
    ~IMC_ABC_MCU() = default;
    void ABC_Process_Lowpwr();
    void dis_polling(bool dis);
    uint32_t read_msa(uint16_t addr);
    void write_msa(uint16_t addr, uint16_t val);  
    void write_bits_msa(uint16_t addr, uint16_t bits, uint16_t val);  // bits 1 for write
    void write_bit_msa(uint16_t addr, uint8_t idx, uint8_t val);// idx: 0-15, val:0-1

    bool ENABLE_ABC_POLLING() { 
        return read_msa(0x9302) & (1 << app::msa::Bit_9302_EnABCPoll); 
    }
    void ENABLE_ABC_POLLING(bool en) {
        write_bit_msa(0x9302, app::msa::Bit_9302_EnABCPoll, en);
    } 
    bool ENABLE_CDM_GAIN_ADJ() { 
        return read_msa(0x9302) & (1 << app::msa::Bit_9302_EnCdmGainAdjust); 
    }
    void ENABLE_CDM_GAIN_ADJ(bool en) {
        write_bit_msa(0x9302, app::msa::Bit_9302_EnCdmGainAdjust, en);
    } 
};

class IMC_FLASH {
  public:
    IMC_FLASH() = default;
    ~IMC_FLASH() = default;
    void reset();
    void write_words_flow(unsigned long lAddr, uint16_t *data, uint16_t len);
    void running_flag(uint8_t image_num, bool en); //0:A  1:B
    bool running_flag(uint8_t image_num);//0:A  1:B
    void running_flag_set();
    void commit_flag(uint8_t image_num, bool en); //0:A  1:B
    bool commit_flag(uint8_t image_num); //0:A  1:B
    void commit_flag_set();
    void valid_flag(uint8_t image_num, bool en); //0:A  1:B
    bool valid_flag(uint8_t image_num); //0:A  1:B
    void erase_standby(); 
    void erase_standby_all(); 

};

#if HAS_WDT_BREATH
class IMC_WDT {
  public:
    IMC_WDT()= default;
    ~IMC_WDT() = default;
    void enable(bool en);
    bool enable();
};
#endif

} // namespace imc
} // namespace utils

#if defined(MCU_MAIN)
extern utils::imc::IMC_Master imc_master;
extern utils::imc::IMC_UPGRADE imc_upgrade;
extern utils::imc::IMC_ABC imc_abc;
extern utils::imc::IMC_ABC_MCU imc_abc_mcu;
extern utils::imc::IMC_FLASH imc_flash;
#if HAS_WDT_BREATH
extern utils::imc::IMC_WDT imc_wdt;
#endif
#else
//extern utils::imc::IMC_Slave imc_slave;
#endif
