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
#include "mcu_flash.h"
#include "app_ddm.h"
#include "util_debug.h"
#include "util_version.h"
#include "util_crc.h"
#ifdef MCU_MAIN
#include "app_msa.h"
#include "util_imc.h"
#endif

namespace mcu {
namespace flash {

static const osMutexAttr_t MCU_FLASH_MUTEX_ATTR = {
    "MCUF",                                 // human readable mutex name
    osMutexRecursive | osMutexPrioInherit,  // attr_bits
    NULL,                                   // memory for control block
    0U                                      // size for control block
};

FLASH::FLASH() : mutex_{&MCU_FLASH_MUTEX_ATTR}{}

void FLASH::page_erase(unsigned long lAddr){
    mutex_.acquire(osWaitForever);
    while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
    FeePErs(lAddr);
    while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
    mutex_.release();
}

void FLASH::mass_erase(uint8_t bank) {
    mutex_.acquire(osWaitForever);
    while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
    FeeMErs(bank);
    while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
    mutex_.release();
}

void FLASH::write_64Bits(unsigned long lAddr, uint64_t udData) {
    mutex_.acquire(osWaitForever);
    while(FeeSta() & BITM_FLASH_FEESTA_CMDBUSY);//wait busy
    // utils::debug::printf("addr 0x%16x, data 0x%16x.\n", lAddr, udData);
    FeeWr(lAddr, udData);
    mutex_.release();
}

void FLASH::write_64Bits_with_check(unsigned long lAddr, uint64_t udData) {
    uint64_t read_data;
    do {
        write_64Bits(lAddr, udData);
        read_data = *(uint64_t *)(lAddr);
        uint8_t ret = sys_msa._cfp_nvr_ptr[lAddr-0x78000];
        utils::debug::printf("write:%d\n",ret);
        if (read_data != udData) {
            // utils::debug::printf("write_64Bits failed, write=%016x, read=%016x, status=%x \n", udData, read_data, FeeSta());
        }
    } while (read_data != udData);
}

void FLASH::erase_standby() {
    for (int i = 0; i < FW_CODE_PAGE_NUM; i++) {  // erase standby flash fw code, total 60pages, 480 Kbytes
        page_erase(INACTIVE_IMAGE_BASE + i * PAGE_SIZE);
    }
    page_erase(B1_KEYS_PAGE_ADDR);              // erase inactive image Keys,K1 K2
    b0_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
    page_erase(INACTIVE_LAST_2nd_PAGE_ADDRESS);  // erase inactive image flag
    // page_erase(INACTIVE_LAST_3rd_PAGE_ADDRESS);  //erase the third page from end   
}

void FLASH::erase_standby_all() {
    mass_erase(1);  // erase the whole inactive image, including code + last 4 pages
    b0_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out  
}

uint8_t FLASH::write_words_flow(unsigned long lAddr, uint16_t *src, uint16_t num) {
    if (num % 4) {  // must be 64bits multiple
        // utils::debug::printf("write_words_flow failed num.\n");
        return 1;
    }

    uint64_t udData;
    uint64_t temp;
    for (int i = 0; i < (num / 4); i++) {
        temp = src[4 * i + 3];
        udData = temp << 48;
        temp = src[4 * i + 2];
        udData |= temp << 32;
        temp = src[4 * i + 1];
        udData |= temp << 16;
        udData |= src[4 * i];
        write_64Bits(lAddr + i * 8, udData);
    }
    return 0;
}


uint32_t FLASH::checksum_crc32(uint32_t addr, uint32_t len, uint16_t blockSize) {
    // const uint16_t blockSize = 256;
    uint32_t end_addr = addr + len;
    uint32_t crcAccum = DEFAULT_CRC32_INIT_VALUE;
    while (addr < end_addr) {
        if ((end_addr - addr) >= blockSize) {
            crcAccum = Crc32(crcAccum, (uint8_t *)(addr), blockSize);
            addr += blockSize;
        } else {
            crcAccum = Crc32(crcAccum, (uint8_t *)(addr), end_addr - addr);
            break;
        }
    }
    return crcAccum;
}
//SET B0 kernel time in b1, must erase before
void FLASH::b0_Kernel_dld_timeout_write(uint32_t timeout){ 
    uint16_t chipid = pADI_MISC->CHIPID;

    if( chipid == 0x570){

    }
    else{
        write_64Bits(B0_KERNEL_DLD_TIMEOUT_ADDR, timeout);
    }
}
//SET B1 kernel time in b0, must erase before
void FLASH::b1_Kernel_dld_timeout_write(uint32_t timeout){
    uint16_t chipid = pADI_MISC->CHIPID;

    if( chipid == 0x570){

    }
    else{
        write_64Bits(B1_KERNEL_DLD_TIMEOUT_ADDR, timeout);
    }
}

// //No used, erase and write k1 of inactive image
// void FLASH::k1b1_write(uint32_t val) {
//     uint32_t k2b1temp =  *((uint32_t *)(K2B1_ADDR));
//     page_erase(B1_KEYS_PAGE_ADDR);
//     write_64Bits(K1B1_ADDR, val);
//     write_64Bits(K2B1_ADDR, k2b1temp);
// }
// //No used, erase and write k2 of inactive image
// void FLASH::k2b1_write(uint32_t val) {
//     uint32_t k1b1temp = *((uint32_t *)(K1B1_ADDR));
//     page_erase(B1_KEYS_PAGE_ADDR);
//     write_64Bits(K1B1_ADDR, k1b1temp);
//     write_64Bits(K2B1_ADDR, val);
// }
// //Commit, executed only when k2b0Val =0xffffffff(after trial run)
// void FLASH::k2b0_write(uint32_t val) { 
//     uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
//     if (k2b0Val != 0xffffffff) {
//         return;
//     }
//     write_64Bits(K2B0_ADDR, val); 
// }

// //Trial Run, erase and write k1,k2 of inactive image
// void FLASH::keys_b1_write(uint32_t k1b1temp, uint32_t k2b1temp) {
//     page_erase(B1_KEYS_PAGE_ADDR);
//     write_64Bits(K1B1_ADDR, k1b1temp);
//     write_64Bits(K2B1_ADDR, k2b1temp);
// }

//keys init while first downloaded
uint8_t FLASH::keys_init_first_downloaded(bool force) {
    uint32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    if( (
        (!a_cfp2::trial_run_state_flag)
        && (DEFAULT_U32VAL == k1b0Val || DEFAULT_U32VAL == k2b0Val)
        ) || force) {
        page_erase(B0_KEYS_PAGE_ADDR); //Erase inactive keys
        b1_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
        write_64Bits(K1B0_ADDR, 1);  // k1b0 
        write_64Bits(K2B0_ADDR, 0);  // k2b0

        page_erase(B1_KEYS_PAGE_ADDR); //Erase inactive keys
        mass_erase(1); //Erase flash 1, clear FLASH error
        b0_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out

        running_flag_set();
        commit_flag_set();
        valid_flag(image_running_at(), true);
#ifdef DEBUG
        utils::debug::printf("image %d keys init, first downloaded\n", (uint8_t)image_running_at());
#endif 
        return 1;
    }
    return 0;
}
// g1_cfp2 implement
void FLASH::copy_image(void) {  
    // erase_standby(); //erace code
    erase_standby_all();    //erace all but kernel timeout
    uint64_t data;
    // uint32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    for (uint32_t addr = 0; addr < FLASH::MAX_DOWNLOAD_CODE_SIZE; addr += 8) {
        data = *(uint64_t *)addr;
        write_64Bits(addr + INACTIVE_IMAGE_BASE, data);
    }
    // write_64Bits(K1B1_ADDR, k1b0Val + 1);
}

// //qdd implement,with crc check
// bool FLASH::copy_image_withcheck() {
//     erase_standby();
//     uint32_t activeLen = *((uint32_t *)(ACTIVE_IMAGE_SIZE_ADDRESS));
//     if(0xffffffff == activeLen) return false;
//     for (uint32_t addr = 0; addr < activeLen; addr += 8) {
//         uint64_t data = *(volatile uint64_t *)addr;     //volatile
//         write_64Bits(INACTIVE_IMAGE_BASE + addr, data);
//     }
//     uint32_t activeCrc = *((uint32_t *)(ACTIVE_IMAGE_CRC32_ADDRESS));
//     write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS, (uint8_t)(PAGE_L2nd_ID::IMAGE_SIZE),activeLen,(uint8_t)(PAGE_L2nd_ID::ID_MAX));
//     write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS, (uint8_t)(PAGE_L2nd_ID::IMAGE_CRC32),activeCrc,(uint8_t)(PAGE_L2nd_ID::ID_MAX));
//     if(inactive_image_crc_check()){
//         uint32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
//         if((0 == k1b0Val) || (0xffffffff == k1b0Val)){
//             return false;
//         }
//         //sta to valid, becuase this page erased in inActive_fw_info_write
//         //so do not need to erase again
//         write_64Bits(INACTIVE_IMAGE_VALID_ADDRESS, STA_VALID_VALUE);

//         page_erase(B1_KEYS_PAGE_ADDR);
//         write_64Bits(K1B1_ADDR, k1b0Val-1);//k1b0,G1-CFP2 is k1b0Val+1,as in MSA_MIS,the dest block should be inactive, running:no
//         // write_64Bits(K2B1_ADDR, 0);// don't commit now
//         return true;
//     }else{
//         return false;
//     }
// }

//write item with erase
void FLASH::write_flash_page_item(uint32_t page_base_addr, uint8_t item_id, uint64_t item_val, uint8_t max_id) {
    uint64_t item_arr[MAX_PAGE_ITEM_NUM];
    if (max_id > MAX_PAGE_ITEM_NUM) return;
    for (uint8_t i=0;i<max_id;i++) {
        *(item_arr + i) = *((uint64_t *)(page_base_addr + i *8)); //Write by 64bits, so prevalue should be 64bits
    }
    page_erase(page_base_addr);
    for (uint8_t i=0;i<max_id;i++) {
        if(item_id==i) write_64Bits(page_base_addr + i * 8, item_val);
        else write_64Bits(page_base_addr + i *8, *(item_arr + i));
    }
    // if(B0_KEYS_PAGE_ADDR == page_base_addr){
    //     b1_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
    // }
    // if(B1_KEYS_PAGE_ADDR == page_base_addr){
    //     b0_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
    // }
}

// bool FLASH::current_is_trial_run() {
//     return 0xFFFFFFFF == *(uint32_t *)K2B0_ADDR;
// }

// //Set trial run flag in flash
// void FLASH::trial_run_first_flag_set(){
//     write_flash_page_item(INACTIVE_LAST_3rd_PAGE_ADDRESS,
//                             (uint8_t)(PAGE_L3rd_ID::IMAGE_TRIAL),
//                             TRIAL_RUN_FLAG_VALUE,
//                             (uint8_t)(PAGE_L3rd_ID::ID_MAX)); 
// }
// bool FLASH::trial_run_first_flag_get(){
//     return TRIAL_RUN_FLAG_VALUE == *(uint32_t *)(TRIAL_RUN_FIRST_FLAG);
// }
// //block1, inactive block, fw info(length, crc32)
// bool FLASH::inActive_fw_info_write(uint32_t length, uint32_t crcVal){
//     page_erase(INACTIVE_LAST_2nd_PAGE_ADDRESS);
//     write_64Bits(INACTIVE_IMAGE_SIZE_ADDRESS, length);
//     write_64Bits(INACTIVE_IMAGE_CRC32_ADDRESS, crcVal);

//     uint32_t inActiveLen = *((uint32_t *)(INACTIVE_IMAGE_SIZE_ADDRESS));
//     uint32_t inActiveCrc = *((uint32_t *)(INACTIVE_IMAGE_CRC32_ADDRESS));

//     if((inActiveLen == length) && (inActiveCrc == crcVal)){
//         return true;
//     }else{
//         return false;
//     }
// }

// bool FLASH::inactive_image_crc_check(){
//     uint32_t inActiveCrc = *((uint32_t *)(INACTIVE_IMAGE_CRC32_ADDRESS));
//     uint32_t inActiveLen = *((uint32_t *)(INACTIVE_IMAGE_SIZE_ADDRESS));
//     if(inActiveCrc != checksum_crc32(INACTIVE_IMAGE_BASE,inActiveLen,128)){
//         return false;//return error
//     }
//     return true;
// }

// void FLASH::write_no_hitless_flag(uint8_t image_num) { // force_no_hitless
//     if (0 == image_num || 1 == image_num) {        
//         uint32_t image_offset = INACTIVE_IMAGE_BASE * image_num;
//         write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS + image_offset,(uint8_t)(PAGE_L2nd_ID::NO_HITLESS_FLAG),NO_HITLESS_FLAG_VALUE,(uint8_t)(PAGE_L2nd_ID::ID_MAX));
//     }
// }

// bool FLASH::active_no_hitless_flag_check() {  // is_active_no_hitless(), no_hitless_flag
//     return NO_HITLESS_FLAG_VALUE == *(uint32_t *)(ACTIVE_NO_HITLESS_FLAG_ADDRESS);
// }

void FLASH::image_size(IMAGE_NO image_num, uint32_t val){
    if(image_num == image_running_at()){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_SIZE),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); 
    } else{
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_SIZE),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX));     
    }
}
uint32_t FLASH::image_size(IMAGE_NO image_num){
    if (image_num == image_running_at()) return *((uint32_t *)(ACTIVE_IMAGE_SIZE_ADDRESS));
    else return *((uint32_t *)(INACTIVE_IMAGE_SIZE_ADDRESS));
}

void FLASH::image_crc(IMAGE_NO image_num, uint32_t val){
    if(image_num == image_running_at()){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_CRC32),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); 
    } else{
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_CRC32),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX));     
    }    
}
uint32_t FLASH::image_crc(IMAGE_NO image_num){
    if (image_num == image_running_at()) return *((uint32_t *)(ACTIVE_IMAGE_CRC32_ADDRESS));
    else return *((uint32_t *)(INACTIVE_IMAGE_CRC32_ADDRESS));    
}

void FLASH::running_flag(IMAGE_NO image_num, bool en){     //image_num: 0:A ,1 :B, en:1,set_flag, 0:clear
    uint64_t target_val = en? COMMITED_VALUE: DEFAULT_U64VAL;
    uint64_t another_val = en? DEFAULT_U64VAL: COMMITED_VALUE;
    if(image_num == image_running_at()){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),target_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set active running_flag 
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),another_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear inactive running_flag 
    } else {        
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),target_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set inactive running_flag         
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),another_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear active running_flag 
    }
#ifdef MCU_MAIN
    if((0==image_num && en) || (1==image_num && !en)) { //A set, or B clear
        sys_msa.internal_write_bit(0xB051, 12, 0);                  // Image Running: Image A
    } else {        //B
        sys_msa.internal_write_bit(0xB051, 12, 1);                  // Image Running: Image B

    } 
#endif // MCU_MAIN       
}

void FLASH::running_flag_set() {
    IMAGE_NO active_img = image_running_at();
    valid_flag(active_img,true); //running should be valid
    write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),RUNNING_VALUE,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set active running_flag 
    write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_RUNNING),DEFAULT_U64VAL,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear inactive running_flag 
#ifdef MCU_MAIN
    if(IMAGE_NO::IMAGE_A == active_img){
        sys_msa.internal_write_bit(0xB051, 12, 0);                  // Image Running: Image A
    } else {        //B
        sys_msa.internal_write_bit(0xB051, 12, 1);                  // Image Running: Image B

    } 
#endif // MCU_MAIN     
}

bool FLASH::running_flag(IMAGE_NO image_num){
    if(image_num == image_running_at()) return RUNNING_VALUE == *((uint32_t *)(ACTIVE_IMAGE_RUNNING_ADDRESS)); 
    else return RUNNING_VALUE == *((uint32_t *)(INACTIVE_IMAGE_RUNNING_ADDRESS));    
}

void FLASH::commit_flag(IMAGE_NO image_num, bool en){     //image_num: 0:A ,1 :B, en:1,set_flag, 0:clear 
    uint64_t target_val = en? COMMITED_VALUE: DEFAULT_U64VAL;
    uint64_t another_val = en? DEFAULT_U64VAL: COMMITED_VALUE;
    if(image_num == image_running_at()){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),target_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set active commited_flag 
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),another_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear inactive commited_flag 
    } else{        
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),target_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set inactive commited_flag         
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),another_val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear active commited_flag 
    }
#ifdef MCU_MAIN
    if((0==image_num && en) || (1==image_num && !en)) { //A set, or B clear
        sys_msa.internal_write_bit(0xB051, 7, 0);                   // Image Committed : Image A
    } else {        //B
        sys_msa.internal_write_bit(0xB051, 7, 1);                   // Image Committed : Image B
    }
#endif // MCU_MAIN
}

void FLASH::commit_flag_set(){ 
    IMAGE_NO commit_img = image_committed_at();
    IMAGE_NO active_img = image_running_at();
    if(commit_img == active_img){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),COMMITED_VALUE,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set active commited_flag 
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),DEFAULT_U64VAL,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear inactive commited_flag 
    } else{
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),DEFAULT_U64VAL,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //clear active commited_flag 
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_COMMIT),COMMITED_VALUE,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set inactive commited_flag         
    }
#ifdef MCU_MAIN
    if(IMAGE_NO::IMAGE_A == commit_img) { 
        sys_msa.internal_write_bit(0xB051, 7, 0);                   // Image Committed : Image A
    } else {        //B
        sys_msa.internal_write_bit(0xB051, 7, 1);                   // Image Committed : Image B
    }
#endif // MCU_MAIN
}

bool FLASH::commit_flag(IMAGE_NO image_num){ //0:A ,1 :B
    if (image_num == image_running_at()) return COMMITED_VALUE == *((uint32_t *)(ACTIVE_IMAGE_COMMIT_ADDRESS));
    else return COMMITED_VALUE == *((uint32_t *)(INACTIVE_IMAGE_COMMIT_ADDRESS));
}

void FLASH::valid_flag(IMAGE_NO image_num, bool en){     //image_num: 0:A ,1 :B, en:1,set_flag, 0:clear
    uint64_t val = en? STA_VALID_VALUE: DEFAULT_U64VAL; 
    if(image_num == image_running_at()){
        write_flash_page_item(ACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_VALID),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set active valid_flag 
    } else{
        write_flash_page_item(INACTIVE_LAST_2nd_PAGE_ADDRESS,(uint8_t)(PAGE_L2nd_ID::IMAGE_VALID),val,(uint8_t)(PAGE_L2nd_ID::ID_MAX)); //set inactive valid_flag         
    }
#ifdef MCU_MAIN
    if(en){ //set
        if(0==image_num ){ //A set
            sys_msa.internal_bits_write(0xB051, 0b11 << 10, 1 << 10);   // Image A Status :Valid Image
        } else {        //B
            sys_msa.internal_bits_write(0xB051, 0b11 << 8, 1 << 8);     // Image B Status :Valid Image
        }  
    } else { //clear
        if(0==image_num ){ //A clear
            sys_msa.internal_bits_write(0xB051, 0b11 << 10, 0 << 10);   // Image A Status :No Image
        } else {        //B clear
            sys_msa.internal_bits_write(0xB051, 0b11 << 8, 0 << 8);     // Image B Status :No Image
        }  
    }
#endif // MCU_MAIN
}
bool FLASH::valid_flag(IMAGE_NO image_num){
    if(image_num == image_running_at()) return STA_VALID_VALUE == *((uint32_t *)(ACTIVE_IMAGE_VALID_ADDRESS));
    else  return STA_VALID_VALUE == *((uint32_t *)(INACTIVE_IMAGE_VALID_ADDRESS));    
}

void FLASH::trial_run_image(IMAGE_NO image_num) { 
    int32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    int32_t k1b1Val = *((uint32_t *)(K1B1_ADDR));
    uint32_t k2b1Val = *((uint32_t *)(K2B1_ADDR));
    IMAGE_NO commit_img = image_committed_at();
    IMAGE_NO active_img = image_running_at();
    if (image_num == active_img){
        return;
    }
#if 0
    if (active_img == commit_img) { //needed or not?
        page_erase(B1_KEYS_PAGE_ADDR);
        b0_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
        write_64Bits(K1B1_ADDR, k1b0Val + 1);  
        write_64Bits(K2B1_ADDR, DEFAULT_U64VAL); 
    }
#endif
    a_cfp2::trial_run_swap_flag = IMAGE_NO::IMAGE_A == image_num? a_cfp2::SWAP_TO_A:a_cfp2::SWAP_TO_B;
    a_cfp2::trial_run_state_flag = true;

}

bool FLASH::commit_image(IMAGE_NO image_num) {
    int32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    int32_t k1b1Val = *((uint32_t *)(K1B1_ADDR));
    uint32_t k2b1Val = *((uint32_t *)(K2B1_ADDR));
    if (image_num == image_committed_at()) 
        return true;
    if(image_num == image_running_at()) {   // Only running_image can be committed
        page_erase(B0_KEYS_PAGE_ADDR);
        b1_Kernel_dld_timeout_write(KERNEL_DLD_TIMEOUT);// set kernel download time-out
        if(k1b0Val <= k1b1Val){
            if (-1 == k1b1Val) {
                write_64Bits(K1B0_ADDR, 1); 
            } else {
                write_64Bits(K1B0_ADDR, k1b1Val + 1); 
            }             
        } else {
            write_64Bits(K1B0_ADDR, k1b0Val);
        }
        write_64Bits(K2B0_ADDR, 0);
        commit_flag(image_num,true);
        return true;
    }
    return false;
}
bool FLASH::is_committed(IMAGE_NO image_num) {
    int32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    int32_t k1b1Val = *((uint32_t *)(K1B1_ADDR));
    uint32_t k2b1Val = *((uint32_t *)(K2B1_ADDR));
    if(image_num == image_running_at()) {
        return (0 == k2b0Val) && (k1b0Val > k1b1Val);
    } else {
        return (0 == k2b1Val) && (k1b1Val > k1b0Val); //Trial_run
    }     
}
FLASH::IMAGE_NO FLASH::image_committed_at() {
    int32_t k1b0Val = *((uint32_t *)(K1B0_ADDR));
    uint32_t k2b0Val = *((uint32_t *)(K2B0_ADDR));
    int32_t k1b1Val = *((uint32_t *)(K1B1_ADDR));
    uint32_t k2b1Val = *((uint32_t *)(K2B1_ADDR));
    IMAGE_NO active_img = image_running_at();
    IMAGE_NO inactive_img = IMAGE_NO::IMAGE_A == active_img ? IMAGE_NO::IMAGE_B:IMAGE_NO::IMAGE_A;
    IMAGE_NO commit_img;
    if((0==k2b0Val)&&(0==k2b1Val)) {
        if(k1b0Val > k1b1Val){
            commit_img = active_img;
        } else if(k1b0Val < k1b1Val) {
            commit_img = inactive_img;
        } else{     //k1b0Val = k1b1Val, re-initialize
            keys_init_first_downloaded(true);
            commit_img = active_img;
        }
    } else if(0==k2b0Val) {
        commit_img = active_img;
    } else if (0==k2b1Val) {
        commit_img = inactive_img;
    } else {            // k2b0Val !=0, k2b1Val !=0 , no commit image. re-initialize
        keys_init_first_downloaded(true);
        commit_img = active_img;
    }
    return commit_img;
}

FLASH::IMAGE_NO FLASH::image_running_at() {
    if(pADI_FLASH->FEECON1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE)
    {
        return IMAGE_NO::IMAGE_B;//IMAGE B is active
    }
    else
    {
        return IMAGE_NO::IMAGE_A;//IMAGE A is active
    }
}
// no used
void FLASH::image_state_init(){ 
    sys_hrc.wait_us(1000);  //wait for FEECON1 refresh
    IMAGE_NO active_img = image_running_at();
    IMAGE_NO commit_img = image_committed_at();
    // Trial_run initialization
    if (a_cfp2::trial_run_state_flag){
#ifdef DEBUG
        utils::debug::printf("trial_run state init \n");
#endif
#ifdef MCU_MAIN
        sys_msa.internal_write(0xB051,0); //INIT 0xb051
#endif
        running_flag_set();
        commit_flag_set();
#ifdef MCU_MAIN
        if (IMAGE_A == active_img){ //RUN(A) from B
            if(IMAGE_A ==commit_img){
                sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA3);
            } else {
                sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB4);
            }            
        }else { //RUN(B) from A
            if(IMAGE_B ==commit_img){
                sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB3);
            } else {
                sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA4);
            }                       
        }
        sys_msa.internal_bits_write(0xb051, 0b11 << 14, (uint16_t)app::msa::MSA::UPGRADE_COMMAND_STATUS::COMPLETED << 14);
#endif
        a_cfp2::trial_run_state_flag=false;
        return;
    }
    // Normal initialization 
    running_flag_set();
    commit_flag_set();

#ifdef MCU_MAIN
    app::msa::STATEVAL state_val;
    state_val.word = 0;

    state_val.bit.state_Running_A = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img);
    state_val.bit.state_Running_B = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_B == active_img);

    state_val.bit.state_Commited_A = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_A == commit_img);
    state_val.bit.state_Commited_B = (uint16_t)(mcu::flash::FLASH::IMAGE_NO::IMAGE_B == commit_img);

    state_val.bit.state_Valid_A = valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A);
    state_val.bit.state_Valid_B = valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B);

    state_val.bit.state_Version = utils::version::image_A_version()==utils::version::image_B_version()? 1: 0;
#ifdef DEBUG
    utils::debug::printf("state_val = 0x%x \n", state_val.word);
#endif    
    switch(state_val.word)
    {
    case 0b0000111:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA1);
    } break;
    case 0b0100111:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA3);
    } break;
    case 0b0101110:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA4);
    } break;
    case 0b1100111:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA5);
    } break;
    case 0b0111000:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB1);
    } break;
    case 0b0111100:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB3);
    } break;
    case 0b0110101:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB4);
    } break;
    case 0b1111100:{
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB5);
    } break;
    default: //unknown err
        sys_msa.image_state(app::msa::MSA::IMAGE_STATE::INIT);
        break;
    }

    // re-initialize state if unknown err
    if (app::msa::MSA::IMAGE_STATE::INIT == sys_msa.image_state()){ 
#ifdef DEBUG
        utils::debug::printf("re-initialize state, state_val = %x \n", state_val.word);
#endif
        sys_msa.internal_write(0xB051,0);
        // re-commit the active image
        commit_image(active_img);
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img){
            imc_upgrade.commit_image_A();
        }else { 
            imc_upgrade.commit_image_B(); 
        }

        running_flag_set();
        imc_flash.running_flag_set();
        commit_flag_set();
        imc_flash.commit_flag_set();   
        if (mcu::flash::FLASH::IMAGE_NO::IMAGE_A == active_img){
            sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SA1);            
            valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid
            valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image            
            
            imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,true);    // Image A: Valid
            imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,false);   // Image B: no image
        } else {
            sys_msa.image_state(app::msa::MSA::IMAGE_STATE::SB1);
            valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image

            imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_B,true);    // Image B: Valid
            imc_flash.valid_flag(mcu::flash::FLASH::IMAGE_NO::IMAGE_A,false);   // Image A: no image
        }
    }
#endif 

}

}  // namespace flash
}  // namespace mcu
