#ifndef __COLLECTION__
#define __COLLECTION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"

template <class E>
class ArrayList;

/**
Emulation of `java.util.Collection`: a group of elements.

C++ port note: `iterator()` is not here, because each collection gives an
object of its own type; through this interface the elements are visited in the
list of `toArray`.
*/
template <class E>
class Collection : public Object {
  public:
    virtual ~Collection() {}

    virtual long size() const = 0;
    virtual BOOLEAN isEmpty() const = 0;
    virtual BOOLEAN contains(const E &element) const = 0;

    /**
    @return a copy of the elements, in the order of the iterator (Java gives an
    array)
    */
    virtual ArrayList<E> toArray() const = 0;
};

#endif
