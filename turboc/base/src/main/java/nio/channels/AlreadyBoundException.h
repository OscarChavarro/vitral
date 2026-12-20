#ifndef __ALREADY_BOUND_EXCEPTION__
#define __ALREADY_BOUND_EXCEPTION__

#include "java/lang/IllegalStateException.h"

/**
Emulation of `java.nio.channels.AlreadyBoundException`: a channel that has
a local address is bound again.
*/
class AlreadyBoundException : public IllegalStateException {
  public:
    AlreadyBoundException() : IllegalStateException() {}
    virtual ~AlreadyBoundException() {}
};

#endif
