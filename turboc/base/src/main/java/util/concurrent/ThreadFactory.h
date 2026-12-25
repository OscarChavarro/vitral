#ifndef __THREAD_FACTORY__
#define __THREAD_FACTORY__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Runnable.h"
#include "java/lang/Thread.h"

/**
Emulation of `java.util.concurrent.ThreadFactory`: makes the threads of an
executor, i.e. to give them a name or the room of their stack.
*/
class ThreadFactory {
  public:
    virtual ~ThreadFactory() {}

    /**
    @param taskRef what the thread runs; it belongs to the executor
    @return a thread that is not started yet, owned by the caller
    */
    /// BORROW: `taskRef`: task of the caller; must live until its `run` ends; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    virtual Thread *newThread(Runnable *taskRef) = 0;
};

#endif
