#ifndef __WRAP_S25FL064_H__
#define __WRAP_S25FL064_H__

#include <stdint.h>
#include "FreeRTOS.h"
#include "cmsis_os2.h"

#ifdef __cplusplus
extern "C" {
#endif

extern osThreadId_t wrap_eflash_mutex_owner_id();
extern void wrap_eflash_mutex_reCreate();
extern void wrap_eflash_mutexAcquire();
extern void wrap_eflash_mutexRelease();

extern osThreadId_t wrap_efelog_mutex_owner_id();
extern void wrap_efelog_mutex_reCreate();
extern void wrap_efelog_mutexAcquire();
extern void wrap_efelog_mutexRelease();

extern osThreadId_t wrap_elog_mutex_owner_id();
extern void wrap_elog_mutex_reCreate();
extern void wrap_elog_mutexAcquire();
extern void wrap_elog_mutexRelease();

extern uint32_t wrap_read_s25fl64(uint32_t address, uint8_t *data, uint32_t count);
extern uint32_t wrap_write_s25fl64(uint32_t address, const uint8_t *data, uint32_t count);
extern bool wrap_erase_s25fl64(uint32_t address, size_t size);

#ifdef __cplusplus
};
#endif
#endif 