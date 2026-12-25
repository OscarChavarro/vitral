#include <pthread.h>

#include "java/util/concurrent/locks/_ReadHolds.h"

namespace java {

static pthread_once_t keyOnce = PTHREAD_ONCE_INIT;
static pthread_key_t firstOfThread;

/// OWN: `first`: list of a thread that ends; deleted here.
void
_ReadHolds::deleteAll(void *first)
{
    /// OWN: element of the list; deleted in this loop.
    _ReadHolds *current = static_cast<_ReadHolds *>(first);
    while ( current != nullptr ) {
        /// OWN: next element; deleted in the next turn of the loop.
        _ReadHolds *following = current->next;
        delete current;
        current = following;
    }
}

void
_ReadHolds::createKey()
{
    pthread_key_create(&firstOfThread, &_ReadHolds::deleteAll);
}

/// BORROW (return): list of the calling thread, or null.
_ReadHolds *
_ReadHolds::getFirst()
{
    pthread_once(&keyOnce, &_ReadHolds::createKey);
    return static_cast<_ReadHolds *>(pthread_getspecific(firstOfThread));
}

/// BORROW: `lockRef`: lock of the caller, or null. Return: place of the thread, or null.
_ReadHolds *
_ReadHolds::find(const void *lockRef)
{
    /// BORROW: element of the list of the thread; valid in this function.
    _ReadHolds *currentRef = getFirst();
    while ( currentRef != nullptr && currentRef->lockRef != lockRef ) {
        currentRef = currentRef->next;
    }
    return currentRef;
}

/// BORROW: `lockRef`: lock of the caller; must not be destroyed while it is held.
void
_ReadHolds::add(const void *lockRef)
{
    /// BORROW: element of the list of the thread; valid in this function.
    _ReadHolds *holdsRef = find(lockRef);
    if ( holdsRef == nullptr ) {
        holdsRef = find(nullptr);
        if ( holdsRef == nullptr ) {
            /// OWN: handed to the thread; deleted in `deleteAll`.
            holdsRef = new _ReadHolds(lockRef, getFirst());
            pthread_setspecific(firstOfThread, holdsRef);
        }
        holdsRef->lockRef = lockRef;
    }
    holdsRef->count++;
}

/// BORROW: `lockRef`: lock of the caller.
bool
_ReadHolds::remove(const void *lockRef)
{
    /// BORROW: element of the list of the thread; valid in this function.
    _ReadHolds *holdsRef = find(lockRef);
    if ( holdsRef == nullptr ) {
        return false;
    }
    holdsRef->count--;
    if ( holdsRef->count == 0 ) {
        holdsRef->lockRef = nullptr;
    }
    return true;
}

/// BORROW: `lockRef`: lock of the caller.
int
_ReadHolds::getCount(const void *lockRef)
{
    /// BORROW: element of the list of the thread, or null; valid in this function.
    const _ReadHolds *holdsRef = find(lockRef);
    return holdsRef == nullptr ? 0 : holdsRef->count;
}

}
