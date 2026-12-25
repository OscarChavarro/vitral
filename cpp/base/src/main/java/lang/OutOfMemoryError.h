#ifndef __JAVA_OUT_OF_MEMORY_ERROR__
#define __JAVA_OUT_OF_MEMORY_ERROR__

#include "java/lang/VirtualMachineError.h"

namespace java {

/**
Emulation of `java.lang.OutOfMemoryError`, thrown also by `Thread::start` when
the system makes no thread.
*/
class OutOfMemoryError : public VirtualMachineError {
  public:
    OutOfMemoryError() : VirtualMachineError() {}
    explicit OutOfMemoryError(const String &message) : VirtualMachineError(message) {}
    virtual ~OutOfMemoryError() {}
};

}

#endif
