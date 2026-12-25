#ifndef __JAVA_VIRTUAL_MACHINE_ERROR__
#define __JAVA_VIRTUAL_MACHINE_ERROR__

#include "java/lang/Error.h"

namespace java {

/**
Emulation of `java.lang.VirtualMachineError`: there are no resources left to
continue. As in Java, only its subclasses can be made.
*/
class VirtualMachineError : public Error {
  protected:
    VirtualMachineError() : Error() {}
    explicit VirtualMachineError(const String &message) : Error(message) {}

  public:
    virtual ~VirtualMachineError() {}
};

}

#endif
