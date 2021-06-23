//#include "../../util_debug.h"
#include "FreeRTOS.h"
#include "task.h"

extern "C" {

void vApplicationIdleHook(void) { /*utils::debug::printf("IdleHook.\n"); */}
void vApplicationTickHook(void) { /*utils::debug::printf("TickHook.\n");*/ }
void vApplicationMallocFailedHook(void) { /*utils::debug::printf("MallocFailedHook.\n");*/ }
void vApplicationDaemonTaskStartupHook(void) { /*utils::debug::printf("DaemonTaskStartupHook.\n");*/ }
void vApplicationStackOverflowHook(TaskHandle_t xTask, signed char *pcTaskName) {
//    utils::debug::printf("StackOverflowHook: %s.\n", pcTaskName);
}
}
