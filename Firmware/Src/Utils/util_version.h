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