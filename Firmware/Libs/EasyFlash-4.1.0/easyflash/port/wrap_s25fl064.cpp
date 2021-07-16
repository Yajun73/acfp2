#include "wrap_s25fl064.h"
#include "bd_s25fl064.h"
#include "prj_common.h"


#ifdef __cplusplus
extern "C" {
#endif

osThreadId_t wrap_eflash_mutex_owner_id(){
	return a_cfp2::eflash_mutex.owner().id();
}
void wrap_eflash_mutex_reCreate(){
	a_cfp2::eflash_mutex.reCreate();
}
void wrap_eflash_mutexAcquire(){
	a_cfp2::eflash_mutex.acquire(osWaitForever);
}
void wrap_eflash_mutexRelease(){
	a_cfp2::eflash_mutex.release();
}

osThreadId_t wrap_efelog_mutex_owner_id(){
	return a_cfp2::efelog_mutex.owner().id();
}
void wrap_efelog_mutex_reCreate(){
	a_cfp2::efelog_mutex.reCreate();
}
void wrap_efelog_mutexAcquire(){
	a_cfp2::efelog_mutex.acquire(osWaitForever);
}
void wrap_efelog_mutexRelease(){
	a_cfp2::efelog_mutex.release();
}

osThreadId_t wrap_elog_mutex_owner_id(){
	return a_cfp2::elog_mutex.owner().id();
}
void wrap_elog_mutex_reCreate(){
	a_cfp2::elog_mutex.reCreate();
}
void wrap_elog_mutexAcquire(){
	a_cfp2::elog_mutex.acquire(osWaitForever);
}
void wrap_elog_mutexRelease(){
	a_cfp2::elog_mutex.release();
}

uint32_t wrap_read_s25fl64(uint32_t address, uint8_t *data, uint32_t count)
{
	return s25fl064.hsread(address, data, count);
}
uint32_t wrap_write_s25fl64(uint32_t address, const uint8_t *data, size_t count)
{
	return s25fl064.program(address, data, (uint32_t)count);
}
bool wrap_erase_s25fl64(uint32_t address, size_t size)
{
	bool ret;
	size_t erase_sectors = size / bd::flash::S25FL064::SECTOR_SIZE;
    if (size % bd::flash::S25FL064::SECTOR_SIZE != 0) {
        erase_sectors++;
    }
    /* start erase */
	size_t i; 
    for(i = 0; i < erase_sectors; i++) {
        if (!s25fl064.erase_sector(address / 4096 + i)){
			ret = false;
		}
        // osDelay(5);
    }
	return ret;
}
#ifdef __cplusplus
};
#endif