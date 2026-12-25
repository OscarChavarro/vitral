#ifndef __JAVA_READ_HOLDS__
#define __JAVA_READ_HOLDS__

namespace java {

/**
The read locks that the calling thread has (internal to
`ReentrantReadWriteLock`), as the `HoldCounter` that the JDK keeps in a
`ThreadLocal`. A thread has few of them at the same time, so they are a list,
where a free place is used again.
*/
class _ReadHolds {
  private:
    /// BORROW: lock of the caller, or null in a free place; only its address is used.
    const void *lockRef;
    int count;
    /// OWN: next one of the thread, or null; deleted in `deleteAll`, when the thread ends.
    _ReadHolds *next;

    /// BORROW: `inLockRef`: lock of the caller. OWN: `inNext`: ownership passes to this object.
    _ReadHolds(const void *inLockRef, _ReadHolds *inNext): lockRef(inLockRef), count(0), next(inNext) {}

    /// BORROW (return): list of the calling thread, or null.
    static _ReadHolds *getFirst();
    /// BORROW: `lockRef`: lock of the caller, or null. Return: place of the thread, or null.
    static _ReadHolds *find(const void *lockRef);
    static void createKey();
    /// OWN: `first`: list of a thread that ends; deleted here.
    static void deleteAll(void *first);

  public:
    /// BORROW: `lockRef`: lock of the caller; must not be destroyed while it is held.
    static void add(const void *lockRef);

    /**
    @return false when the calling thread does not have the read lock
    */
    /// BORROW: `lockRef`: lock of the caller.
    static bool remove(const void *lockRef);

    /// BORROW: `lockRef`: lock of the caller.
    static int getCount(const void *lockRef);
};

}

#endif
