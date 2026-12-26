#ifndef __CLONEABLE__
#define __CLONEABLE__

/**
Emulation of the marker interface `java.lang.Cloneable`.

C++ port note: it has no virtual methods, so it adds nothing to the size of the
classes that implement it. The objects are cloned with their copy constructor.
*/
class Cloneable {
};

#endif
