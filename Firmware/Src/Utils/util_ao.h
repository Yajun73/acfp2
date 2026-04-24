#pragma once

#include "util_rtos.h"

namespace utils {

class ActiveObject : public rtos::thread {
  public:
    ActiveObject(const char *name = "-", osPriority_t prio = osPriorityNormal, uint32_t stack_size = 0);

  protected:
    virtual void spin(void) = 0;

  private:
    static void static_task_func(void *param);
};

} // namespace utils