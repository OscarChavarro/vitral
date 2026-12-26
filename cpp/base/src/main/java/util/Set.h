#ifndef __JAVA_SET__
#define __JAVA_SET__

#include "java/util/Collection.h"

namespace java {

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
    virtual bool add(const E &element) = 0;

    /**
    @return true if the element was present
    */
    virtual bool remove(const E &element) = 0;

    virtual void clear() = 0;
};

}

#endif
