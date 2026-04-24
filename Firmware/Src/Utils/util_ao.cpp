#include <cassert>
#include "util_ao.h"
#include "util_debug.h"

namespace utils {

ActiveObject::ActiveObject(const char *name, osPriority_t prio, uint32_t stack_sz) : thread{&static_task_func, this, name, prio, stack_sz} {
    utils::debug::printf("new %s.\n", name);
}

void ActiveObject::static_task_func(void *param){
    static_cast<ActiveObject *>(param)->spin();
    assert(false);
}

} // namespace utils
