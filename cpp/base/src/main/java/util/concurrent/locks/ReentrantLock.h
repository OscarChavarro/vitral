#ifndef __JAVA_REENTRANT_LOCK__
#define __JAVA_REENTRANT_LOCK__

#include <pthread.h>

#include <ctime>

#include "java/util/concurrent/locks/Condition.h"

namespace java {

/**
Emulation of `java.util.concurrent.locks.ReentrantLock` over a recursive
POSIX mutex.
*/
class ReentrantLock {
  private:
    pthread_mutex_t mutex;

    // The conditions of this lock, over its mutex
    class LockCondition : public Condition {
      private:
        /// BORROW: lock that made this condition with `newCondition`; must outlive it; never
        /// deleted here.
        ReentrantLock &lock;
        pthread_cond_t condition;

      public:
        explicit LockCondition(ReentrantLock &inLock) : lock(inLock)
        {
            pthread_cond_init(&condition, nullptr);
        }

        ~LockCondition() override
        {
            pthread_cond_destroy(&condition);
        }

        void
        await() override
        {
            pthread_cond_wait(&condition, &lock.mutex);
        }

        long long
        awaitNanos(long long nanosTimeout) override
        {
            if ( nanosTimeout <= 0 ) {
                return 0;
            }
            const long long NANOS_PER_SECOND = 1000000000LL;
            struct timespec start;
            clock_gettime(CLOCK_MONOTONIC, &start);
            struct timespec deadline;
            clock_gettime(CLOCK_REALTIME, &deadline);
            const long long nanos = deadline.tv_nsec + nanosTimeout % NANOS_PER_SECOND;
            deadline.tv_sec += static_cast<time_t>(nanosTimeout / NANOS_PER_SECOND +
                nanos / NANOS_PER_SECOND);
            deadline.tv_nsec = static_cast<long>(nanos % NANOS_PER_SECOND);
            pthread_cond_timedwait(&condition, &lock.mutex, &deadline);
            struct timespec end;
            clock_gettime(CLOCK_MONOTONIC, &end);
            return nanosTimeout -
                (static_cast<long long>(end.tv_sec) - start.tv_sec) * NANOS_PER_SECOND -
                (static_cast<long long>(end.tv_nsec) - start.tv_nsec);
        }

        void
        signal() override
        {
            pthread_cond_signal(&condition);
        }

        void
        signalAll() override
        {
            pthread_cond_broadcast(&condition);
        }
    };

  public:
    ReentrantLock()
    {
        pthread_mutexattr_t attributes;
        pthread_mutexattr_init(&attributes);
        pthread_mutexattr_settype(&attributes, PTHREAD_MUTEX_RECURSIVE);
        pthread_mutex_init(&mutex, &attributes);
        pthread_mutexattr_destroy(&attributes);
    }

    ReentrantLock(const ReentrantLock &) = delete;
    ReentrantLock &operator=(const ReentrantLock &) = delete;

    ~ReentrantLock()
    {
        pthread_mutex_destroy(&mutex);
    }

    void
    lock()
    {
        pthread_mutex_lock(&mutex);
    }

    void
    unlock()
    {
        pthread_mutex_unlock(&mutex);
    }

    /**
    As Java `ReentrantLock.newCondition`: a new condition bound to this lock.
    The caller owns it (deletes it before the lock is destroyed).
    */
    /// OWN (return): new object; the caller deletes it.
    Condition *
    newCondition()
    {
        return new LockCondition(*this);
    }
};

}

#endif
