#ifndef __JAVA_DEPRECATED__
#define __JAVA_DEPRECATED__

#include "java/lang/String.h"

namespace java {

/**
Emulation of the annotation `java.lang.Deprecated`: the version that deprecated
an element (an empty text by default, as in Java) and if it will be removed.

C++ port note: C++ has no annotations; the class only holds their values.
*/
class Deprecated {
  private:
    String since;
    bool forRemoval;

  public:
    explicit Deprecated(const String &since = String(), bool forRemoval = false) :
        since(since), forRemoval(forRemoval) {}

    const String &getSince() const { return since; }
    bool isForRemoval() const { return forRemoval; }
};

}

#endif
