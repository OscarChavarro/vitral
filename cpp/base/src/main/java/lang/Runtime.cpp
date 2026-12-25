#include "java/lang/Runtime.h"

#include <unistd.h>

#ifdef __linux__
#include <sched.h>
#endif

namespace java {

Runtime &
Runtime::getRuntime()
{
    static Runtime theRuntime;
    return theRuntime;
}

int
Runtime::availableProcessors() const
{
#ifdef __linux__
    // As the virtual machine of Java: only the processors that the process may use
    cpu_set_t usable;
    if ( sched_getaffinity(0, sizeof(usable), &usable) == 0 ) {
        return CPU_COUNT(&usable);
    }
#endif
    const long count = sysconf(_SC_NPROCESSORS_ONLN);
    return count < 1 ? 1 : static_cast<int>(count);
}

}
