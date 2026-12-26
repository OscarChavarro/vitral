#ifndef __JAVA_SERIALIZABLE__
#define __JAVA_SERIALIZABLE__

namespace java {

/**
Emulation of the marker interface `java.io.Serializable`.

C++ port note: it has no virtual methods, so it adds nothing to the size of the
classes that implement it. `ObjectOutputStream` writes portable values and does
not look for it.
*/
class Serializable {
};

}

#endif
