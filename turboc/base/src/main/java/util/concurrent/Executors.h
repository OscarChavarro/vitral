#ifndef __EXECUTORS__
#define __EXECUTORS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/ExecutorService.h"
#include "java/util/concurrent/ThreadFactory.h"

/**
Emulation of `java.util.concurrent.Executors`. The caller owns the executors.
*/
class Executors {
  public:
    /// OWN (return): new object; the caller deletes it.
    static ExecutorService *newFixedThreadPool(int numberOfThreads);

    /**
    @param threadFactoryRef makes the threads of the pool. It is only used during
    this call: unlike in Java, every thread starts with the pool
    */
    /// BORROW: `threadFactoryRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static ExecutorService *newFixedThreadPool(int numberOfThreads, ThreadFactory *threadFactoryRef);
};

#endif
