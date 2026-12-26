#ifndef __JAVA_SUPPRESS_WARNINGS__
#define __JAVA_SUPPRESS_WARNINGS__

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"

namespace java {

/**
Emulation of the annotation `java.lang.SuppressWarnings`: the names of the
warnings of the compiler to suppress.

C++ port note: C++ has no annotations; the class only holds their values.
*/
class SuppressWarnings {
  private:
    ArrayList<String> value;

  public:
    explicit SuppressWarnings(const ArrayList<String> &value) : value(value) {}

    const ArrayList<String> &getValue() const { return value; }
};

}

#endif
