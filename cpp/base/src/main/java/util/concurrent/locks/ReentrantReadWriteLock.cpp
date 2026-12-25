#include "java/lang/IllegalMonitorStateException.h"
#include "java/util/concurrent/locks/ReentrantReadWriteLock.h"
#include "java/util/concurrent/locks/_ReadHolds.h"

namespace java {

ReentrantReadWriteLock::ReentrantReadWriteLock()
    : state(0), waitingThreads(0), writer(), readerLock(*this), writerLock(*this)
{
    pthread_mutex_init(&mutex, nullptr);
    pthread_cond_init(&released, nullptr);
}

ReentrantReadWriteLock::~ReentrantReadWriteLock()
{
    pthread_cond_destroy(&released);
    pthread_mutex_destroy(&mutex);
}

bool
ReentrantReadWriteLock::tryShared()
{
    unsigned int current = __atomic_load_n(&state, __ATOMIC_SEQ_CST);
    while ( (current & EXCLUSIVE_MASK) == 0 || isWriteLockedByCurrentThread() ) {
        if (__atomic_compare_exchange_n(
                &state, &current, current + SHARED_UNIT, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST)) {
            return true;
        }
    }
    return false;
}

bool
ReentrantReadWriteLock::tryExclusive()
{
    if ( isWriteLockedByCurrentThread() ) {
        __atomic_add_fetch(&state, 1, __ATOMIC_SEQ_CST);
        return true;
    }
    unsigned int expected = 0;
    if ( !__atomic_compare_exchange_n(&state, &expected, 1, false, __ATOMIC_SEQ_CST, __ATOMIC_SEQ_CST) ) {
        return false;
    }
    __atomic_store_n(&writer, pthread_self(), __ATOMIC_SEQ_CST);
    return true;
}

void
ReentrantReadWriteLock::acquire(bool (ReentrantReadWriteLock::*attempt)())
{
    if ( (this->*attempt)() ) {
        return;
    }
    pthread_mutex_lock(&mutex);
    // Who releases the lock changes the state before it reads this counter: either it sees the counter, or the attempt
    // sees the state
    __atomic_add_fetch(&waitingThreads, 1, __ATOMIC_SEQ_CST);
    while ( !(this->*attempt)() ) {
        pthread_cond_wait(&released, &mutex);
    }
    __atomic_sub_fetch(&waitingThreads, 1, __ATOMIC_SEQ_CST);
    pthread_mutex_unlock(&mutex);
}

void
ReentrantReadWriteLock::wakeUpWaitingThreads()
{
    if ( __atomic_load_n(&waitingThreads, __ATOMIC_SEQ_CST) > 0 ) {
        pthread_mutex_lock(&mutex);
        pthread_cond_broadcast(&released);
        pthread_mutex_unlock(&mutex);
    }
}

int
ReentrantReadWriteLock::getReadLockCount() const
{
    return static_cast<int>(__atomic_load_n(&state, __ATOMIC_SEQ_CST) >> 16);
}

int
ReentrantReadWriteLock::getReadHoldCount() const
{
    return _ReadHolds::getCount(this);
}

bool
ReentrantReadWriteLock::isWriteLocked() const
{
    return (__atomic_load_n(&state, __ATOMIC_SEQ_CST) & EXCLUSIVE_MASK) != 0;
}

bool
ReentrantReadWriteLock::isWriteLockedByCurrentThread() const
{
    // The writer clears its name before it releases the lock, so nobody else can read its own name here
    return isWriteLocked() && pthread_equal(__atomic_load_n(&writer, __ATOMIC_SEQ_CST), pthread_self());
}

int
ReentrantReadWriteLock::getWriteHoldCount() const
{
    return isWriteLockedByCurrentThread() ? static_cast<int>(__atomic_load_n(&state, __ATOMIC_SEQ_CST) & EXCLUSIVE_MASK)
                                          : 0;
}

void
ReentrantReadWriteLock::ReadLock::lock()
{
    owner.acquire(&ReentrantReadWriteLock::tryShared);
    _ReadHolds::add(&owner);
}

bool
ReentrantReadWriteLock::ReadLock::tryLock()
{
    if ( !owner.tryShared() ) {
        return false;
    }
    _ReadHolds::add(&owner);
    return true;
}

void
ReentrantReadWriteLock::ReadLock::unlock()
{
    if ( !_ReadHolds::remove(&owner) ) {
        throw IllegalMonitorStateException("attempt to unlock read lock, not locked by current thread");
    }
    if ( __atomic_sub_fetch(&owner.state, SHARED_UNIT, __ATOMIC_SEQ_CST) == 0 ) {
        owner.wakeUpWaitingThreads();
    }
}

void
ReentrantReadWriteLock::WriteLock::lock()
{
    owner.acquire(&ReentrantReadWriteLock::tryExclusive);
}

bool
ReentrantReadWriteLock::WriteLock::tryLock()
{
    return owner.tryExclusive();
}

void
ReentrantReadWriteLock::WriteLock::unlock()
{
    const int holds = owner.getWriteHoldCount();
    if ( holds == 0 ) {
        throw IllegalMonitorStateException();
    }
    if ( holds == 1 ) {
        __atomic_store_n(&owner.writer, pthread_t(), __ATOMIC_SEQ_CST);
    }
    __atomic_sub_fetch(&owner.state, 1, __ATOMIC_SEQ_CST);
    if ( holds == 1 ) {
        owner.wakeUpWaitingThreads();
    }
}

bool
ReentrantReadWriteLock::WriteLock::isHeldByCurrentThread() const
{
    return owner.isWriteLockedByCurrentThread();
}

int
ReentrantReadWriteLock::WriteLock::getHoldCount() const
{
    return owner.getWriteHoldCount();
}

}
