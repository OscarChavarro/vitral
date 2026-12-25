#ifndef __JAVA_ERROR__
#define __JAVA_ERROR__

#include "java/lang/Throwable.h"

namespace java {

/**
Emulation of `java.lang.Error`: a serious problem that a program is not
expected to catch. As in Java, it is not an `Exception`.
*/
class Error : public Throwable {
  public:
    Error() : Throwable() {}
    explicit Error(const String &message) : Throwable(message) {}
    virtual ~Error() {}
};

}

#endif
