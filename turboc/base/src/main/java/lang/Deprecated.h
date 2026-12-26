#ifndef __DEPRECATED__
#define __DEPRECATED__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Emulation of the annotation `java.lang.Deprecated`: the version that deprecated
an element (an empty text by default, as in Java) and if it will be removed.

C++ port note: C++ has no annotations; the class only holds their values.
*/
class Deprecated {
  private:
    String since;
    BOOLEAN forRemoval;

  public:
    explicit Deprecated(const String &since = String(), BOOLEAN forRemoval = FALSE) :
        since(since), forRemoval(forRemoval) {}

    const String &getSince() const { return since; }
    BOOLEAN isForRemoval() const { return forRemoval; }
};

#endif
