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
#include "ec_dsp_canopus.h"
#include "ec_dsp_deneb.h"
#include "util_log.h"
#include "oc_itla.h"
#include "bd_cdmdrv.h"
#include "bd_ad5668.h"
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
#if HAS_EFLASH
    if (wrap_eflash_mutex_owner_id() == this_thread::id()) {
        wrap_eflash_mutex_reCreate();
    }
    if (wrap_efelog_mutex_owner_id() == this_thread::id()) {
        wrap_efelog_mutex_reCreate();
    }
    if (wrap_elog_mutex_owner_id() == this_thread::id()) {
        wrap_elog_mutex_reCreate();
    }
#endif
#if ITLA_MUTEX_EN
    if (itla.mutex_.owner().id() == this_thread::id()) {
        itla.mutex_.reCreate();
    }
#endif
#if HAS_LOGGER
    if (logger.mutex_.owner().id() == this_thread::id()) {
        logger.mutex_.reCreate();
    }
#endif
#elif defined(MCU_ABC)
    if (a_cfp2::abc_i2c2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::abc_i2c2_mutex.reCreate();
    }
    if (cdm_driver.mutex_.owner().id() == this_thread::id()) {
        cdm_driver.mutex_.reCreate();
    }
    if (ad5668.mutex_.owner().id() == this_thread::id()) {
        ad5668.mutex_.reCreate();
    }
#endif

}

#if 0
void thread::waitThreadReleaseMutex(){
// acquires all mutexes before task start
// then releases all mutexes preventing recursively acquires in the following actions 
#if defined(MCU_MAIN)
    if (a_cfp2::main_i2c0_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_i2c0_mutex.acquire(osWaitForever);
        a_cfp2::main_i2c0_mutex.release();
    }
    if (a_cfp2::main_i2c2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_i2c2_mutex.acquire(osWaitForever);
        a_cfp2::main_i2c2_mutex.release();
    }
    if (a_cfp2::main_spi0_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_spi0_mutex.acquire(osWaitForever);
        a_cfp2::main_spi0_mutex.release();
    }
    if (a_cfp2::main_spi2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::main_spi2_mutex.acquire(osWaitForever);
        a_cfp2::main_spi2_mutex.release();
    }
    if (wrap_eflash_mutex_owner_id() == this_thread::id()) {
        wrap_eflash_mutexAcquire();
        wrap_eflash_mutexRelease();
    }
    if (wrap_efelog_mutex_owner_id() == this_thread::id()) {
        wrap_efelog_mutexAcquire();
        wrap_efelog_mutexRelease();
    }
    if (wrap_elog_mutex_owner_id() == this_thread::id()) {
        wrap_elog_mutexAcquire();
        wrap_elog_mutexRelease();
    }
#if ITLA_MUTEX_EN
    if (itla.mutex_.owner().id() == this_thread::id()) {
        itla.mutex_.acquire(osWaitForever);
        itla.mutex_.release();
    }
#endif

#elif defined(MCU_ABC)
    if (a_cfp2::abc_i2c2_mutex.owner().id() == this_thread::id()) {
        a_cfp2::abc_i2c2_mutex.acquire(osWaitForever);
        a_cfp2::abc_i2c2_mutex.release();
    }
    if (cdm_driver.mutex_.owner().id() == this_thread::id()) {
        cdm_driver.mutex_.acquire(osWaitForever);
        cdm_driver.mutex_.release();
    }
    if (ad5668.mutex_.owner().id() == this_thread::id()) {
        ad5668.mutex_.acquire(osWaitForever);
        ad5668.mutex_.release();
    }
#endif
}

#endif

void mutex::reCreate(){
    osMutexDelete(id_);
    id_ = osMutexNew(&local_attr);
}


}
}
