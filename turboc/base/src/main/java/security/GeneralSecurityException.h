#ifndef __GENERAL_SECURITY_EXCEPTION__
#define __GENERAL_SECURITY_EXCEPTION__

#include "java/lang/Exception.h"

/**
Emulation of `java.security.GeneralSecurityException`: the parent of the
exceptions of the security classes.
*/
class GeneralSecurityException : public Exception {
  public:
    GeneralSecurityException() : Exception() {}
    explicit GeneralSecurityException(const String &message) : Exception(message) {}
    virtual ~GeneralSecurityException() {}
};

#endif
