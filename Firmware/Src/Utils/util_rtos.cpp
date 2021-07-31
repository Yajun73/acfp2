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
 * @brief CMSIS-RTOS2 related class encapsulation layer.
 *
 */
#include "util_imc.h"
#include "util_rtos.h"
#include "bd_s25fl064.h"
#include "ec_dsp.h"
#include "oc_itla.h"
#include "wrap_s25fl064.h"
namespace utils {
namespace rtos {

osStatus_t thread::restart(void) {
//    utils::debug::printf("restart id 0x%8x.\n", id_);

    osStatus_t sta =  osThreadTerminate(id_);
    if (osOK == sta) {
        id_ = osThreadNew(func_, param_, attrp_);
    }
    return sta;
}

void thread::threadStartReleaseMutex(){
    osStatus_t mSta;
#if defined(MCU_MAIN)
    if (a_cfp2::main_i2c0_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_i2c0_mutex.reCreate();
    }
    if (a_cfp2::main_i2c2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_i2c2_mutex.reCreate();
    }
    if (a_cfp2::main_spi0_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_spi0_mutex.reCreate();
    }
    if (a_cfp2::main_spi2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_spi2_mutex.reCreate();
    }
    if (wrap_eflash_mutex_owner_id() == this_thread::id()) {
        wrap_eflash_mutex_reCreate();
    }
    if (wrap_efelog_mutex_owner_id() == this_thread::id()) {
        wrap_efelog_mutex_reCreate();
    }
    if (wrap_elog_mutex_owner_id() == this_thread::id()) {
        wrap_elog_mutex_reCreate();
    }
#if ITLA_MUTEX_EN
    if (itla.mutex_.owner().id() == this_thread::id()) {
        itla.mutex_.reCreate();
        // utils::debug::printf("thread 0x%8x release itla mutex, sta %d.\n", this_thread::id(), mSta);
    }
#endif

#elif defined(MCU_ABC)
    if (a_cfp2::abc_i2c2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::abc_i2c2_mutex.reCreate();
    }
#endif

}

// void thread::waitThreadReleaseMutex(){
//     // acquires all mutexes before task start 
// #if VDM_MUTEX
//     task_pm.vdm_mutex.acquire(osWaitForever);
// #endif

// #if TX_VOA_CTRL_MUTEX
//     txVOA_mutex.acquire(osWaitForever);
// #endif

// #if AD5592_AND_FLASH_MUTEX_EN
//     s25fl064.mutex_.acquire(osWaitForever);
// #endif
// #if IMC_MUTEX_EN
//     imc_master.mutex_acquire();
// #endif
// #if ITLA_MUTEX_EN
//     itla.mutex_.acquire(osWaitForever);
// #endif
// #if CANOPUS_MUTEX_EN
//     canopus.res_acquire();
// #endif



// #if AD5246_MUTEX
//     ad5246_mutex.acquire(osWaitForever);
// #endif

// #if ABC_MCU_AD5592_MUTEX_EN
// //    abc_mcu_spi2_mutex.acquire(osWaitForever);
// #endif 



//     // then releases all mutexes preventing recursively acquires in the following actions
// #if AD5592_AND_FLASH_MUTEX_EN    
//     s25fl064.mutex_.release();
// #endif

// #if IMC_MUTEX_EN
//     imc_master.mutex_release();
// #endif

// #if ITLA_MUTEX_EN
//     itla.mutex_.release();
// #endif

// #if CANOPUS_MUTEX_EN
//     canopus.res_release();
// #endif



// #if TX_VOA_CTRL_MUTEX
//     txVOA_mutex.release();
// #endif

// #if AD5246_MUTEX
//     ad5246_mutex.release();
// #endif

// #if VDM_MUTEX
//     task_pm.vdm_mutex.release();
// #endif

// #if ABC_MCU_AD5592_MUTEX_EN
// //    abc_mcu_spi2_mutex.release();
// #endif 

// }

void mutex::reCreate(){
    osMutexDelete(id_);
    id_ = osMutexNew(&local_attr);
}




}
}
