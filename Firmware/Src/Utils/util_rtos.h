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

#pragma once

#include <cmsis_os2.h>
#include <string.h>
#include <FreeRTOS.h>
#include <queue.h>

namespace utils {
namespace rtos {

namespace kernel {
inline __attribute__((always_inline)) osStatus_t init(void) { return osKernelInitialize(); }

inline __attribute__((always_inline)) osKernelState_t state(void) { return osKernelGetState(); }

inline __attribute__((always_inline)) osStatus_t info(osVersion_t *version, char *id_buf, uint32_t id_size) {
    return osKernelGetInfo(version, id_buf, id_size);
}

inline __attribute__((always_inline)) osStatus_t start(void) { return osKernelStart(); }

inline __attribute__((always_inline)) int32_t lock(void) { return osKernelLock(); }

inline __attribute__((always_inline)) int32_t unlock(void) { return osKernelUnlock(); }

inline __attribute__((always_inline)) int32_t restore_lock(int32_t lck) { return osKernelRestoreLock(lck); }

inline __attribute__((always_inline)) uint32_t suspend(void) { return osKernelSuspend(); }

inline __attribute__((always_inline)) void resume(uint32_t ticks) { return osKernelResume(ticks); }

inline __attribute__((always_inline)) uint32_t tick_count(void) { return osKernelGetTickCount(); }

inline __attribute__((always_inline)) uint32_t tick_freq(void) { return osKernelGetTickFreq(); }

inline __attribute__((always_inline)) uint32_t systimer_count(void) { return osKernelGetSysTimerCount(); }

inline __attribute__((always_inline)) uint32_t systimer_freq(void) { return osKernelGetSysTimerFreq(); }

} /* namespace kernel */

inline __attribute__((always_inline)) osStatus_t delay(uint32_t ticks) { return osDelay(ticks); }

inline __attribute__((always_inline)) osStatus_t delay_until(uint32_t ticks) { return osDelayUntil(ticks); }

inline __attribute__((always_inline)) osStatus_t delay_until_deta(uint32_t ticks) { 
  uint32_t ticks_final = osKernelGetSysTimerCount();
  ticks_final +=  ticks;
  return osDelayUntil(ticks_final); 
}


class thread {
  public:
    inline __attribute__((always_inline))
    thread(osThreadFunc_t func, void *argument = nullptr, const osThreadAttr_t *attr = nullptr) {
        func_ = func;
        param_ = argument;
        if (nullptr != attr) {
            memcpy(&attr_, attr, sizeof(attr_));
            attrp_ = &attr_;
        } else
            attrp_ = nullptr;
        id_ = osThreadNew(func_, param_, attrp_);
    }

    inline __attribute__((always_inline)) thread(osThreadId_t id) : id_{id} {}

    inline __attribute__((always_inline)) thread(osThreadFunc_t func, void *argument = nullptr, const char *name = "-",
        osPriority_t prio = osPriorityNormal, uint32_t stack_size = 0) {
        attr_.name = name;
        attr_.priority = prio;
        attr_.stack_size = stack_size;
        attrp_ = &attr_;
        func_ = func;
        param_ = argument;
        id_ = osThreadNew(func_, param_, attrp_);
    }

    thread() = delete;
    thread(const thread &) = default;
    thread(thread &&) = default;
    thread &operator=(const thread &) = default;
    thread &operator=(thread &&) = default;

    ~thread() = default;

    inline __attribute__((always_inline)) const osThreadId_t id(void) const { return id_; }

    inline __attribute__((always_inline)) const char *name(void) const { return osThreadGetName(id_); }

    inline __attribute__((always_inline)) osThreadState_t state(void) const { return osThreadGetState(id_); }

    inline __attribute__((always_inline)) osStatus_t priority(osPriority_t prio) {
        return osThreadSetPriority(id_, prio);
    }

    inline __attribute__((always_inline)) osPriority_t priority(void) const { return osThreadGetPriority(id_); }

    inline __attribute__((always_inline)) osStatus_t suspend(void) { return osThreadSuspend(id_); }

    inline __attribute__((always_inline)) osStatus_t resume(void) { return osThreadResume(id_); }

    inline __attribute__((always_inline)) osStatus_t detach(void) { return osThreadDetach(id_); }

    inline __attribute__((always_inline)) osStatus_t join(void) { return osThreadJoin(id_); }

    inline __attribute__((always_inline)) osStatus_t terminate(void) { return osThreadTerminate(id_); }

    osStatus_t restart(void);

    inline __attribute__((always_inline)) uint32_t flags_set(uint32_t flags) { return osThreadFlagsSet(id_, flags); }

    static void threadStartReleaseMutex();
    static void waitThreadReleaseMutex();
  private:
    osThreadId_t id_;
    osThreadFunc_t func_;
    osThreadAttr_t attr_, *attrp_;
    void *param_;
};

namespace this_thread {

constexpr auto id = osThreadGetId;
constexpr auto yield = osThreadYield;
constexpr auto exit = osThreadExit;
constexpr auto flags_clear = osThreadFlagsClear;
constexpr auto flags_get = osThreadFlagsGet;
constexpr auto flags_wait = osThreadFlagsWait;

inline __attribute__((always_inline)) rtos::thread thread(void) { return rtos::thread(id()); }

} /* namespace this_thread */

class semaphore {
  public:
    inline __attribute__((always_inline))
    semaphore(uint32_t max_count, uint32_t initial_count, const osSemaphoreAttr_t *attr) {
        id_ = osSemaphoreNew(max_count, initial_count, attr);
    }

    semaphore() = delete;
    semaphore(const semaphore &) = default;
    semaphore(semaphore &&) = default;
    semaphore &operator=(const semaphore &) = default;
    semaphore &operator=(semaphore &&) = default;

    inline __attribute__((always_inline)) ~semaphore() { osSemaphoreDelete(id_); }

    inline __attribute__((always_inline)) osStatus_t acquire(uint32_t timeout) {
        return osSemaphoreAcquire(id_, timeout);
    }

    inline __attribute__((always_inline)) osStatus_t release(void) { return osSemaphoreRelease(id_); }

    inline __attribute__((always_inline)) const char *name(void) { return osSemaphoreGetName(id_); }

    inline __attribute__((always_inline)) uint32_t count(void) { return osSemaphoreGetCount(id_); }

  private:
    osSemaphoreId_t id_;
};

class mutex {
  public:
    inline __attribute__((always_inline)) mutex(const osMutexAttr_t *attr) {
        id_ = osMutexNew(attr);
        memcpy(&local_attr, attr, sizeof(osMutexAttr_t));
    }

    mutex() = delete;
    mutex(const mutex &) = default;
    mutex(mutex &&) = default;
    mutex &operator=(const mutex &) = default;
    mutex &operator=(mutex &&) = default;

    void reCreate();

    inline __attribute__((always_inline)) ~mutex() { osMutexDelete(id_); }

    inline __attribute__((always_inline)) osStatus_t acquire(uint32_t timeout) { return osMutexAcquire(id_, timeout); }

    inline __attribute__((always_inline)) osStatus_t release(void) { return osMutexRelease(id_); }

    inline __attribute__((always_inline)) rtos::thread owner() { return rtos::thread(osMutexGetOwner(id_)); }

    inline __attribute__((always_inline)) const char *name(void) { return osMutexGetName(id_); }

  private:
    osMutexId_t id_;
    osMutexAttr_t local_attr;
};

class timer {
  public:
    inline __attribute__((always_inline))
    timer(osTimerFunc_t func, osTimerType_t type, void *argument, const osTimerAttr_t *attr) {
        id_ = osTimerNew(func, type, argument, attr);
    }

    timer() = delete;
    timer(const timer &) = default;
    timer(timer &&) = default;
    timer &operator=(const timer &) = default;
    timer &operator=(timer &&) = default;

    inline __attribute__((always_inline)) ~timer() { osTimerDelete(id_); }

    inline __attribute__((always_inline)) osStatus_t start(uint32_t ticks) { return osTimerStart(id_, ticks); }

    inline __attribute__((always_inline)) osStatus_t stop(void) { return osTimerStop(id_); }

    inline __attribute__((always_inline)) uint32_t is_running(void) { return osTimerIsRunning(id_); }

    inline __attribute__((always_inline)) const char *name(void) { return osTimerGetName(id_); }

  private:
    osTimerId_t id_;
};

class message_queue {
  public:
    inline __attribute__((always_inline))
    message_queue(uint32_t msg_count, uint32_t msg_size, const osMessageQueueAttr_t *attr) {
        id_ = osMessageQueueNew(msg_count, msg_size, attr);
    }

    message_queue() = delete;
    message_queue(const message_queue &) = default;
    message_queue(message_queue &&) = default;
    message_queue &operator=(const message_queue &) = default;
    message_queue &operator=(message_queue &&) = default;

    inline __attribute__((always_inline)) ~message_queue() { osMessageQueueDelete(id_); }

    inline __attribute__((always_inline)) osStatus_t put(const void *msg_ptr, uint8_t msg_prio, uint32_t timeout) {
        return osMessageQueuePut(id_, msg_ptr, msg_prio, timeout);
    }

    inline __attribute__((always_inline)) osStatus_t get(void *msg_ptr, uint8_t *msg_prio, uint32_t timeout) {
        // return osMessageQueueGet(id_, msg_ptr, msg_prio, timeout);
        return (pdTRUE == xQueueReceive((QueueHandle_t)id_, msg_ptr, timeout) ? osOK : osError);
    }

    inline __attribute__((always_inline)) uint32_t capacity(void) { return osMessageQueueGetCapacity(id_); }

    inline __attribute__((always_inline)) uint32_t msg_size(void) { return osMessageQueueGetMsgSize(id_); }

    inline __attribute__((always_inline)) uint32_t count(void) { return osMessageQueueGetCount(id_); }

    inline __attribute__((always_inline)) uint32_t space(void) { return osMessageQueueGetSpace(id_); }

    inline __attribute__((always_inline)) const char *name(void) { return osMessageQueueGetName(id_); }

    inline __attribute__((always_inline)) osStatus_t reset(void) { return osMessageQueueReset(id_); }

  private:
    osMessageQueueId_t id_;
};

class event_flags {
  public:
    inline __attribute__((always_inline)) event_flags(const osEventFlagsAttr_t *attr) { id_ = osEventFlagsNew(attr); }

    event_flags() = delete;
    event_flags(const event_flags &) = default;
    event_flags(event_flags &&) = default;
    event_flags &operator=(const event_flags &) = default;
    event_flags &operator=(event_flags &&) = default;

    inline __attribute__((always_inline)) ~event_flags() { osEventFlagsDelete(id_); }

    inline __attribute__((always_inline)) uint32_t set(uint32_t flags) { return osEventFlagsSet(id_, flags); }

    inline __attribute__((always_inline)) uint32_t clear(uint32_t flags) { return osEventFlagsClear(id_, flags); }

    inline __attribute__((always_inline)) uint32_t get(void) { return osEventFlagsGet(id_); }

    inline __attribute__((always_inline)) uint32_t wait(uint32_t flags, uint32_t options, uint32_t timeout) {
        return osEventFlagsWait(id_, flags, options, timeout);
    }

    inline __attribute__((always_inline)) const char *name(void) { return osEventFlagsGetName(id_); }

  private:
    osEventFlagsId_t id_;
};

class memory_pool {
  public:
    inline __attribute__((always_inline))
    memory_pool(uint32_t block_count, uint32_t block_size, const osMemoryPoolAttr_t *attr) {
        id_ = osMemoryPoolNew(block_count, block_size, attr);
    }

    memory_pool() = delete;
    memory_pool(const memory_pool &) = default;
    memory_pool(memory_pool &&) = default;
    memory_pool &operator=(const memory_pool &) = default;
    memory_pool &operator=(memory_pool &&) = default;

    inline __attribute__((always_inline)) ~memory_pool() { osMemoryPoolDelete(id_); }

    inline __attribute__((always_inline)) void *alloc(uint32_t timeout) { return osMemoryPoolAlloc(id_, timeout); }

    inline __attribute__((always_inline)) osStatus_t alloc(void *block) { return osMemoryPoolFree(id_, block); }

    inline __attribute__((always_inline)) uint32_t capacity(void) { return osMemoryPoolGetCapacity(id_); }

    inline __attribute__((always_inline)) uint32_t block_size(void) { return osMemoryPoolGetBlockSize(id_); }

    inline __attribute__((always_inline)) uint32_t count(void) { return osMemoryPoolGetCount(id_); }

    inline __attribute__((always_inline)) uint32_t space(void) { return osMemoryPoolGetSpace(id_); }

    inline __attribute__((always_inline)) const char *name(void) { return osMemoryPoolGetName(id_); }

  private:
    osMemoryPoolId_t id_;
};

} // namespace rtos
} // namespace utils
