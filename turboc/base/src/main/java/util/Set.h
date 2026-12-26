#ifndef __SET__
#define __SET__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Collection.h"

/**
Emulation of `java.util.Set`: a collection without equal elements.
*/
template <class E>
class Set : public Collection<E> {
  public:
    virtual ~Set() {}

    /**
    @return true if the element was not present before
    */
    virtual BOOLEAN add(const E &element) = 0;

    /**
    @return true if the element was present
    */
    virtual BOOLEAN remove(const E &element) = 0;

    virtual void clear() = 0;
};

#endif
