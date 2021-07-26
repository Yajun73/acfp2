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

#include <stdint.h>
#include "ADuCM410.h"
#include "mcu_flash.h"

namespace utils {
namespace version {

bool image_exists(uint32_t baseaddr);

inline bool __attribute__((always_inline)) Active_exists() {
    return image_exists(mcu::flash::FLASH::ACTIVE_IMAGE_BASE);
}

inline bool __attribute__((always_inline)) Inactive_exists() {
    return image_exists(mcu::flash::FLASH::INACTIVE_IMAGE_BASE);
}
uint32_t image_version(uint32_t baseaddr);

inline uint32_t __attribute__((always_inline)) Active_version() {
    return image_version(mcu::flash::FLASH::ACTIVE_IMAGE_BASE);
}

inline uint32_t __attribute__((always_inline)) Inactive_version() {
    return image_version(mcu::flash::FLASH::INACTIVE_IMAGE_BASE);
}

inline uint32_t __attribute__((always_inline)) image_A_version() { 
    bool swapped = pADI_FLASH->FEECON1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE;
    return swapped ? Inactive_version() : Active_version();
}

inline uint32_t __attribute__((always_inline)) image_B_version() { 
    bool swapped = pADI_FLASH->FEECON1 & BITM_FLASH_FEECON1_SWAPPROGRAMCODE;
    return swapped ? Active_version() : Inactive_version();
}

} // namespace version
} // namespace utils