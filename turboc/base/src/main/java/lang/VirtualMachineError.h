#ifndef __VIRTUAL_MACHINE_ERROR__
#define __VIRTUAL_MACHINE_ERROR__

#include "java/lang/Error.h"

/**
Emulation of `java.lang.VirtualMachineError`: there are no resources left to
continue. As in Java, only its subclasses can be made.
*/
class VirtualMachineError : public Error {
  protected:
    VirtualMachineError() : Error() {}
    VirtualMachineError(const String &message) : Error(message) {}

  public:
    virtual ~VirtualMachineError() {}
};

#endif
