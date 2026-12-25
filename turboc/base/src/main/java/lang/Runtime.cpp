#include "java/lang/Runtime.h"
#include "java/lang/PosixThreads.h"

#ifndef VITRAL_WITHOUT_PTHREADS
#include <unistd.h>
#endif

Runtime &
Runtime::getRuntime()
{
    static Runtime theRuntime;
    return theRuntime;
}

int
Runtime::availableProcessors() const
{
#if !defined(VITRAL_WITHOUT_PTHREADS) && defined(_SC_NPROCESSORS_ONLN)
    const long count = sysconf(_SC_NPROCESSORS_ONLN);
    return count < 1 ? 1 : (int)count;
#else
    return 1;
#endif
}
