#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalMonitorStateException.h"
#include "java/util/concurrent/locks/_ReadWriteLockState.h"

_ReadWriteLockState::_ReadWriteLockState() :
    writeHolds(0), readLocks(0), firstHolds(NULL)
{
    writer = pthread_self();
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init(&released, NULL);
}

_ReadWriteLockState::~_ReadWriteLockState()
{
    while ( firstHolds != NULL ) {
        /// OWN: element of the list; deleted here.
        _ReadHolds *current = firstHolds;
        firstHolds = current->getNext();
        delete current;
    }
    pthread_cond_destroy(&released);
    pthread_mutex_destroy(&mutex);
}

BOOLEAN
_ReadWriteLockState::isWriter() const
{
    return writeHolds > 0 && pthread_equal(writer, pthread_self());
}

/// BORROW (return): element of the calling thread with some lock, or null.
_ReadHolds *
_ReadWriteLockState::findHolds() const
{
    /// BORROW: element of the list; valid in this function.
    _ReadHolds *currentRef = firstHolds;
    while ( currentRef != NULL &&
            (currentRef->getCount() == 0 || !currentRef->isOf(pthread_self())) ) {
        currentRef = currentRef->getNext();
    }
    return currentRef;
}

BOOLEAN
_ReadWriteLockState::takeRead()
{
    if ( writeHolds > 0 && !isWriter() ) {
        return FALSE;
    }
    /// BORROW: element of the calling thread; valid in this function.
    _ReadHolds *holdsRef = findHolds();
    if ( holdsRef == NULL ) {
        // The place of a thread that has no lock now, or a new one
        holdsRef = firstHolds;
        while ( holdsRef != NULL && holdsRef->getCount() > 0 ) {
            holdsRef = holdsRef->getNext();
        }
        if ( holdsRef == NULL ) {
            holdsRef = new _ReadHolds(pthread_self(), firstHolds);
            firstHolds = holdsRef;
        }
        holdsRef->setThread(pthread_self());
    }
    holdsRef->setCount(holdsRef->getCount() + 1);
    readLocks++;
    return TRUE;
}

BOOLEAN
_ReadWriteLockState::takeWrite()
{
    if ( !isWriter() ) {
        if ( writeHolds > 0 || readLocks > 0 ) {
            return FALSE;
        }
        writer = pthread_self();
    }
    writeHolds++;
    return TRUE;
}

void
_ReadWriteLockState::lockRead()
{
    pthread_mutex_lock(&mutex);
    while ( !takeRead() ) {
        pthread_cond_wait(&released, &mutex);
    }
    pthread_mutex_unlock(&mutex);
}

BOOLEAN
_ReadWriteLockState::tryLockRead()
{
    pthread_mutex_lock(&mutex);
    BOOLEAN taken = takeRead();
    pthread_mutex_unlock(&mutex);
    return taken;
}

void
_ReadWriteLockState::unlockRead()
{
    pthread_mutex_lock(&mutex);
    /// BORROW: element of the calling thread, or null; valid in this function.
    _ReadHolds *holdsRef = findHolds();
    if ( holdsRef == NULL ) {
        pthread_mutex_unlock(&mutex);
        throw IllegalMonitorStateException(
            "attempt to unlock read lock, not locked by current thread");
    }
    holdsRef->setCount(holdsRef->getCount() - 1);
    readLocks--;
    if ( readLocks == 0 ) {
        pthread_cond_broadcast(&released);
    }
    pthread_mutex_unlock(&mutex);
}

void
_ReadWriteLockState::lockWrite()
{
    pthread_mutex_lock(&mutex);
    while ( !takeWrite() ) {
        pthread_cond_wait(&released, &mutex);
    }
    pthread_mutex_unlock(&mutex);
}

BOOLEAN
_ReadWriteLockState::tryLockWrite()
{
    pthread_mutex_lock(&mutex);
    BOOLEAN taken = takeWrite();
    pthread_mutex_unlock(&mutex);
    return taken;
}

void
_ReadWriteLockState::unlockWrite()
{
    pthread_mutex_lock(&mutex);
    if ( !isWriter() ) {
        pthread_mutex_unlock(&mutex);
        throw IllegalMonitorStateException();
    }
    writeHolds--;
    if ( writeHolds == 0 ) {
        pthread_cond_broadcast(&released);
    }
    pthread_mutex_unlock(&mutex);
}

long
_ReadWriteLockState::getReadLockCount()
{
    pthread_mutex_lock(&mutex);
    long count = readLocks;
    pthread_mutex_unlock(&mutex);
    return count;
}

long
_ReadWriteLockState::getReadHoldCount()
{
    pthread_mutex_lock(&mutex);
    /// BORROW: element of the calling thread, or null; valid in this function.
    const _ReadHolds *holdsRef = findHolds();
    long count = 0;
    if ( holdsRef != NULL ) {
        count = holdsRef->getCount();
    }
    pthread_mutex_unlock(&mutex);
    return count;
}

BOOLEAN
_ReadWriteLockState::isWriteLocked()
{
    pthread_mutex_lock(&mutex);
    BOOLEAN locked = writeHolds > 0;
    pthread_mutex_unlock(&mutex);
    return locked;
}

long
_ReadWriteLockState::getWriteHoldCount()
{
    pthread_mutex_lock(&mutex);
    long count = isWriter() ? writeHolds : 0;
    pthread_mutex_unlock(&mutex);
    return count;
}
