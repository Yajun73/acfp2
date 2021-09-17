/*********************************************************************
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

#pragma once

// #include <stdint.h>

#include <FeeLib.h>
#include "util_rtos.h"

namespace mcu {
namespace flash {

class FLASH{
  public:
    FLASH();
    ~FLASH() = default;

    enum IMAGE_NO{
        IMAGE_A,
        IMAGE_B,
    };
    static constexpr uint32_t PAGE_SIZE = 0x2000;                     //8k bytes, minimize erase unit
    static constexpr uint32_t ACTIVE_IMAGE_BASE = 0;                  //flash block0: 0x00000 - 0x7ffff, 64pages(0:63page)
    static constexpr uint32_t INACTIVE_IMAGE_BASE = 0x00080000;       //flash block1: 0x80000 - 0xfffff, 64pages(0:63page)
    static constexpr uint32_t FW_CODE_PAGE_NUM = 60;                  //firmware code size: 60pages,480k bytes



    static constexpr uint32_t ACTIVE_LAST_4th_PAGE_ADDRESS = 60*8*1024 + ACTIVE_IMAGE_BASE;       //0x78000
    static constexpr uint32_t ACTIVE_LAST_3rd_PAGE_ADDRESS = 61*8*1024 + ACTIVE_IMAGE_BASE;       //0x7A000
    static constexpr uint32_t ACTIVE_LAST_2nd_PAGE_ADDRESS = 62*8*1024 + ACTIVE_IMAGE_BASE;       //0x7C000
    static constexpr uint32_t ACTIVE_LAST_1st_PAGE_ADDRESS = 63*8*1024 + ACTIVE_IMAGE_BASE;       //0x7E000

    static constexpr uint32_t INACTIVE_LAST_4th_PAGE_ADDRESS = 60*8*1024 + INACTIVE_IMAGE_BASE;   //0xF8000
    static constexpr uint32_t INACTIVE_LAST_3rd_PAGE_ADDRESS = 61*8*1024 + INACTIVE_IMAGE_BASE;   //0xFA000
    static constexpr uint32_t INACTIVE_LAST_2nd_PAGE_ADDRESS = 62*8*1024 + INACTIVE_IMAGE_BASE;   //0xFC000
    static constexpr uint32_t INACTIVE_LAST_1st_PAGE_ADDRESS = 63*8*1024 + INACTIVE_IMAGE_BASE;   //0xFE000

    enum class PAGE_L2nd_ID : uint8_t { //Last 2nd page
      IMAGE_SIZE,
      IMAGE_CRC32,
      IMAGE_RUNNING,
      IMAGE_COMMIT,
      IMAGE_VALID,
      NO_HITLESS_FLAG,
      ID_MAX
    };
    enum class PAGE_L3rd_ID : uint8_t {  //Last 3rd page
      // IMAGE_TRIAL,
      IMAGE_USTATE,
      ID_MAX
    };
    static constexpr uint32_t MAX_PAGE_ITEM_NUM = (uint32_t)(PAGE_L2nd_ID::ID_MAX); //NOW Last 2nd page > Last 3rd page

    static constexpr uint32_t ACTIVE_IMAGE_SIZE_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_SIZE)*8;            //0x7C000, Header info
    static constexpr uint32_t ACTIVE_IMAGE_CRC32_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_CRC32)*8;          //0x7C008, Header info      
    static constexpr uint32_t ACTIVE_IMAGE_RUNNING_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_RUNNING)*8;      //0x7C010
    static constexpr uint32_t ACTIVE_IMAGE_COMMIT_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_COMMIT)*8;        //0x7C018
    static constexpr uint32_t ACTIVE_IMAGE_VALID_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_VALID)*8;          //0x7C020
    static constexpr uint32_t ACTIVE_NO_HITLESS_FLAG_ADDRESS = ACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::NO_HITLESS_FLAG)*8;  //0x7A028
    
    // static constexpr uint32_t ACTIVE_IMAGE_TRIAL_ADDRESS = ACTIVE_LAST_3rd_PAGE_ADDRESS+ (uint32_t)(PAGE_L3rd_ID::IMAGE_TRIAL)*8;           //0x7A000   
    static constexpr uint32_t ACTIVE_IMAGE_USTATE_ADDRESS = ACTIVE_LAST_3rd_PAGE_ADDRESS+ (uint32_t)(PAGE_L3rd_ID::IMAGE_USTATE)*8;         //0x7A000, old:0x7A008 

    static constexpr uint32_t INACTIVE_IMAGE_SIZE_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_SIZE)*8;;           //0xFC000, Header info
    static constexpr uint32_t INACTIVE_IMAGE_CRC32_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_CRC32)*8;          //0xFC008, Header info
    static constexpr uint32_t INACTIVE_IMAGE_RUNNING_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_RUNNING)*8;      //0xFC010
    static constexpr uint32_t INACTIVE_IMAGE_COMMIT_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_COMMIT)*8;        //0xFC018
    static constexpr uint32_t INACTIVE_IMAGE_VALID_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::IMAGE_VALID)*8;          //0xFC020
    static constexpr uint32_t INACTIVE_NO_HITLESS_FLAG_ADDRESS = INACTIVE_LAST_2nd_PAGE_ADDRESS + (uint32_t)(PAGE_L2nd_ID::NO_HITLESS_FLAG)*8;  //0xFA028
    
    // static constexpr uint32_t INACTIVE_IMAGE_TRIAL_ADDRESS = INACTIVE_LAST_3rd_PAGE_ADDRESS + (uint32_t)(PAGE_L3rd_ID::IMAGE_TRIAL)*8;          //0xFA000=0x80000+61*0x2000:(0:7),the third page from end
    static constexpr uint32_t INACTIVE_IMAGE_USTATE_ADDRESS = INACTIVE_LAST_3rd_PAGE_ADDRESS+ (uint32_t)(PAGE_L3rd_ID::IMAGE_USTATE)*8;         //0xFA000, old:0xFA008 
  
    // static constexpr uint32_t TRIAL_RUN_FIRST_FLAG = INACTIVE_IMAGE_TRIAL_ADDRESS;               //0xFA000;
    static constexpr uint32_t IMAGE_UPGRADE_STATE = ACTIVE_IMAGE_USTATE_ADDRESS;                    //0x7A000

    static constexpr uint32_t B0_KEYS_PAGE_ADDR = ACTIVE_LAST_1st_PAGE_ADDRESS;                     //KEYS at the last page
    static constexpr uint32_t B1_KEYS_PAGE_ADDR = INACTIVE_LAST_1st_PAGE_ADDRESS;                   //KEYS at the last page

    static constexpr uint32_t K1B0_ADDR = 0x0007FFC0;
    static constexpr uint32_t K2B0_ADDR = 0x0007FFC8;
    static constexpr uint32_t K1B1_ADDR = 0x000FFFC0;
    static constexpr uint32_t K2B1_ADDR = 0x000FFFC8;
    static constexpr uint32_t B0_KERNEL_DLD_TIMEOUT_ADDR = 0x000FFFD8;      //Block 0 kernel time located at L1st page of Block1
    static constexpr uint32_t B1_KERNEL_DLD_TIMEOUT_ADDR = 0x0007FFD8;      //Block 1 kernel time located at L1st page of Block0
    static constexpr uint32_t KERNEL_DLD_TIMEOUT = 200;
    static constexpr uint32_t DEFAULT_U32VAL = 0xFFFFFFFF;
    static constexpr uint64_t DEFAULT_U64VAL = 0xFFFFFFFFFFFFFFFFLL;

    static constexpr uint32_t CRC32_ERROR = 0xeeeeeeee;
    static constexpr uint32_t RUNNING_VALUE = 0x1234abcd;
    static constexpr uint32_t COMMITED_VALUE = 0xabcd1234;
    static constexpr uint32_t STA_VALID_VALUE = 0x5aa5cdef;
    // static constexpr uint32_t TRIAL_RUN_FLAG_VALUE = 0x5a5a5a5a;
    // static constexpr uint32_t NO_HITLESS_FLAG_VALUE = 0x5b5b5b5b;

    static constexpr uint32_t MAX_DOWNLOAD_CODE_SIZE = FW_CODE_PAGE_NUM * PAGE_SIZE;                //0x78000, MAX_MAIN_CODE_SIZE,60*8k
    static constexpr uint32_t MAX_DOWNLOAD_CODE_ADR = MAX_DOWNLOAD_CODE_SIZE + INACTIVE_IMAGE_BASE; //0xF8000, MAX_MAIN_CODE_ADDR
    static constexpr uint8_t FW_BIN_TAIL_LEN = 0x10; //old format? for slave-mcu crc check 
    // uint32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    // uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    // uint32_t k1b1Val = *((uint32_t *)(K1B1_ADDR));
    // uint32_t k2b1Val = *((uint32_t *)(K2B1_ADDR));
    static constexpr uint32_t NVR_ADDR_ON_MCU = ACTIVE_LAST_4th_PAGE_ADDRESS; //0x78000  ACTIVE_LAST_4th_PAGE_ADDRESS
    static constexpr uint32_t NVR_LEN_ON_MCU = 0x200;
    static constexpr uint32_t COMMON_LEN_ON_MCU = 0x1000;
    static constexpr uint32_t CONFIG_TABLE_COMMON_ADDR_ON_MCU = ACTIVE_LAST_4th_PAGE_ADDRESS + NVR_LEN_ON_MCU; // 0x78200
    static constexpr uint32_t CONFIG_TABLE_OTHER_ADDR_ON_MCU = ACTIVE_LAST_4th_PAGE_ADDRESS + COMMON_LEN_ON_MCU;  // 0x79000

    void page_erase(unsigned long lAddr); 
    void mass_erase(uint8_t bank);
    void write_64Bits(unsigned long lAddr,uint64_t udData);
    void write_64Bits_with_check(unsigned long lAddr, uint64_t udData);
    void erase_standby();
    void erase_standby_all();    
    uint8_t write_words_flow(unsigned long lAddr, uint16_t * src, uint16_t num);
    
    uint32_t checksum_crc32(uint32_t addr, uint32_t len, uint16_t blockSize=128);

    void b0_Kernel_dld_timeout_write(uint32_t timeout); 
    void b1_Kernel_dld_timeout_write(uint32_t timeout); 

    // void k1b1_write(uint32_t val);
    // void k2b1_write(uint32_t val);
    // void k2b0_write(uint32_t val);
    // void keys_b1_write(uint32_t k1b1temp, uint32_t k2b1temp);
    uint8_t keys_init_first_downloaded(bool force=false);

    void copy_image(void);
    bool copy_image_withcheck();
    
    //Last 4 pages item read and write
    void write_flash_page_item(uint32_t page_base_addr, uint8_t item_id, uint64_t item_val, uint8_t max_id);
    


    static bool current_is_trial_run();
    void trial_run_first_flag_set();
    bool trial_run_first_flag_get();

    bool inActive_fw_info_write(uint32_t length, uint32_t crcVal);
    bool inactive_image_crc_check();

    void image_size(IMAGE_NO, uint32_t);
    uint32_t image_size(IMAGE_NO);

    void image_crc(IMAGE_NO, uint32_t);
    uint32_t image_crc(IMAGE_NO);

    void running_flag(IMAGE_NO, bool); //image_num: 0:A ,1 :B, en:1,set_flag, 0:clear
    void running_flag_set();      //auto set running_flag
    bool running_flag(IMAGE_NO);
  
    void commit_flag(IMAGE_NO, bool);
    void commit_flag_set();     //auto set commit_flag
    bool commit_flag(IMAGE_NO);

    void valid_flag(IMAGE_NO, bool);
    bool valid_flag(IMAGE_NO);

    void trial_run_image(IMAGE_NO);
    bool commit_image(IMAGE_NO);
    bool is_committed(IMAGE_NO);

    IMAGE_NO image_committed_at(); 
    IMAGE_NO image_running_at();
    
    void image_state_init();

    utils::rtos::mutex mutex_;    
};

}  // namespace flash
}  // namespace mcu

extern mcu::flash::FLASH mcu_flash;
