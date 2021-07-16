/*
 * This file is part of the EasyFlash Library.
 *
 * Copyright (c) 2015-2019, Armink, <armink.ztl@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining
 * a copy of this software and associated documentation files (the
 * 'Software'), to deal in the Software without restriction, including
 * without limitation the rights to use, copy, modify, merge, publish,
 * distribute, sublicense, and/or sell copies of the Software, and to
 * permit persons to whom the Software is furnished to do so, subject to
 * the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED 'AS IS', WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
 * MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.
 * IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY
 * CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,
 * TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE
 * SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.
 *
 * Function: Portable interface for each platform.
 * Created on: 2015-01-16
 */

#include <easyflash.h>
#include <stdarg.h>
#include <debugio.h>
#include <cmsis_os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "FreeRTOS.h"
#include "task.h"
#include "wrap_s25fl064.h"

static long env_test[10] = {1,2,3,4};
/* default environment variables set for user */
static const ef_env default_env_set[] = {
        {"iap_need_copy_app","0"},
        {"iap_copy_app_size","0"},
        {"stop_in_bootloader","0"},
        {"device_id","1"},
        {"boot_times","0"},
        {"env_test",&env_test,sizeof(env_test)},
};

static char log_buf[128];
// static osSemaphoreId_t env_cache_lock;
/* declare the handle of the wrap_s26fl064 */
// static int handle_s25f064 = -1; 

/**
 * Flash port for hardware initialize.
 *
 * @param default_env default ENV set for user
 * @param default_env_size default ENV size
 *
 * @return result
 */
EfErrCode ef_port_init(ef_env const **default_env, size_t *default_env_size) {
    EfErrCode result = EF_NO_ERR;

    *default_env = default_env_set;
    *default_env_size = sizeof(default_env_set) / sizeof(default_env_set[0]);
    // env_cache_lock = osSemaphoreNew(1U, 1U, NULL);
    //wrap_GetInstance(&handle_s25f064);
    return result;
}

/**
 * Read data from flash.
 * @note This operation's units is word.
 *
 * @param addr flash address
 * @param buf buffer to store read data
 * @param size read bytes size
 *
 * @return result
 */
EfErrCode ef_port_read(uint32_t addr, uint32_t *buf, size_t size) {
    // EfErrCode result = EF_NO_ERR;
    // size_t i;
    // EF_ASSERT(size % 4 == 0);

    /* copy from flash to ram */
    // for(; size > 0; size -= 4, addr += 4, buf++) {
    //     wrap_read_s25fl64(addr, (uint8_t *)buf, 4);
    // }
    /*copy from flash to ram */
    // if(size < 4) {
    //     wrap_read_s25fl64(addr, (uint8_t *)buf, 4);
    // } else {
    //     for(i = 0; i < size; i += 4, buf++,addr += 4){
    //         wrap_read_s25fl64(addr, (uint8_t *)buf, 4);
    //     }
    // }
    wrap_read_s25fl64(addr, (uint8_t *)buf, (uint32_t)size);

    return EF_NO_ERR;
}

/**
 * Erase data on flash.
 * @note This operation is irreversible.
 * @note This operation's units is different which on many chips. 
 * 
 * @param addr flash address
 * @param size erase bytes size
 *
 * @return result
 * 
 * @note s25fl64's sector size is 4096
 */
EfErrCode ef_port_erase(uint32_t addr, size_t size) {
    // EfErrCode result = EF_NO_ERR;
    // size_t erase_sectors, i;
    // /* make sure the start address is a multiple of EF_ERASE_MIN_SIZE */
    // EF_ASSERT(addr % EF_ERASE_MIN_SIZE == 0);
    
    // /* calculate sectors */
    // erase_sectors = size / 4096;
    // if (size % 4096 != 0) {
    //     erase_sectors++;
    // }
    // /* start erase */ 
    // for(i = 0; i < erase_sectors; i++) {
    //     wrap_erase_s25fl64(addr / 4096 + i);
    //     // osDelay(5);
    // }
    // return result;
    bool ret = wrap_erase_s25fl64(addr, size);
    return ret? EF_NO_ERR: EF_ERASE_ERR;
}
/**
 * Write data to flash.
 * @note This operation's units is word.
 * @note This operation must after erase. @see flash_erase.
 *
 * @param addr flash address
 * @param buf the write data buffer
 * @param size write bytes size
 *
 * @return result
 */
EfErrCode ef_port_write(uint32_t addr, const uint32_t *buf, size_t size) {
    // EfErrCode result = EF_NO_ERR;
    // size_t i;
    // uint32_t read_data;

    // // EF_ASSERT(size % 4 == 0);

    // /* start write */
    // for(i = 0; i < size; i += 4, buf++,addr += 4){
    //     wrap_write_s25fl64(addr,  (uint8_t *)buf,  4);
    //     /* check data */
    //     wrap_read_s25fl64(addr, &read_data, 4);
    //     if(read_data != *buf){
    //         result = EF_WRITE_ERR;
    //         break;
    //     }
    // }
    uint32_t ret = wrap_write_s25fl64(addr, (uint8_t *)buf, size);
    return -1 == ret? EF_WRITE_ERR :EF_NO_ERR;
}

/**
 * lock the ENV ram cache
 */
void ef_port_env_lock(void) {
    
    /* You can add your code under here. */
    // osSemaphoreAcquire(env_cache_lock, osWaitForever); 
    wrap_eflash_mutexAcquire();   
}

/**
 * unlock the ENV ram cache
 */
void ef_port_env_unlock(void) {
    
    /* You can add your code under here. */
    // osSemaphoreRelease(env_cache_lock); 
    wrap_eflash_mutexRelease();   
}


/**
 * This function is print flash debug info.
 *$$$$$$$$
 * @param file the file which has call this function
 * @param line the line number which has call this function
 * @param format output format
 * @param ... args
 *
 */
void ef_log_debug(const char *file, const long line, const char *format, ...) {

#ifdef PRINT_DEBUG

    va_list args;

    /* args point to the first variable parameter */
    va_start(args, format);
    ef_print("[Flash](%s:%ld) ", file, line);
    /* must use vprintf to print */
    vsprintf(log_buf, format, args);
    ef_print("%s", log_buf);
    va_end(args);

#endif

}

/**
 * This function is print flash routine info.
 *$$$$$$$$
 * @param format output format
 * @param ... args
 */
void ef_log_info(const char *format, ...) {
    va_list args;

    /* args point to the first variable parameter */
    va_start(args, format);
    ef_print("[Flash]");
    /* must use vprintf to print */
    vsprintf(log_buf, format, args);
    ef_print("%s", log_buf);
    va_end(args);
}
/**
 * This function is print flash non-package info.
 *$$$$$$$$
 * @param format output format
 * @param ... args
 */
void ef_print(const char *format, ...) {
    va_list args;

    /* args point to the first variable parameter */
    va_start(args, format);

    /* must use vprintf to print */
    vsprintf(log_buf, format, args);
    // debug_printf("%s", log_buf);    
    va_end(args);
}
