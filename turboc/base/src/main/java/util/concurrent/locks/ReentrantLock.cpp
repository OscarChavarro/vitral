#ifndef VITRAL_WITHOUT_PTHREADS
#include <sys/time.h>
#include <time.h>
#endif

#include "java/lang/System.h"
#include "java/lang/Thread.h"
#include "java/util/concurrent/locks/ReentrantLock.h"

long long
_LockCondition::awaitNanos(long long nanosTimeout)
{
    if ( nanosTimeout <= 0 ) {
        return 0;
    }
    const long long start = System::nanoTime();
#ifdef VITRAL_WITHOUT_PTHREADS
    // No other thread can signal: the wait is the whole time
    Thread::sleep((nanosTimeout + 999999) / 1000000);
#else
    const long long nanosPerSecond = VSDK_LL(1000000000);
    struct timeval now;
    gettimeofday(&now, NULL);
    const long long nanos = ((long long)(now.tv_usec)) * 1000 + nanosTimeout % nanosPerSecond;
    struct timespec deadline;
    deadline.tv_sec = now.tv_sec + ((time_t)(nanosTimeout / nanosPerSecond + nanos / nanosPerSecond));
    deadline.tv_nsec = ((long)(nanos % nanosPerSecond));
    pthread_cond_timedwait(&condition, mutexRef, &deadline);
#endif
    return nanosTimeout - (System::nanoTime() - start);
}
