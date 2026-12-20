#ifndef __ASYNC_CLOSE_EXCEPTION__
#define __ASYNC_CLOSE_EXCEPTION__

#include "java/nio/channels/ClosedChannelException.h"

/**
Emulation of `java.nio.channels.AsynchronousCloseException`: another thread
closes the channel while this one is blocked in an operation on it.
*/
class AsynchronousCloseException : public ClosedChannelException {
  public:
    AsynchronousCloseException() : ClosedChannelException() {}
    virtual ~AsynchronousCloseException() {}
};

#endif
