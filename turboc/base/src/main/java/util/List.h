#ifndef __LIST__
#define __LIST__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/Collection.h"

/**
Emulation of `java.util.List`: a collection whose elements have an index, from
0 on.

C++ port note: `ArrayList` has these methods but does not implement this
interface, unlike the cpp version: its `get`, used in every loop, would be
virtual, and the legacy compilers would need the equality of any element.
*/
template <class E>
class List : public Collection<E> {
  public:
    virtual ~List() {}

    /**
    @return the element itself, which can be changed in place
    @throws IndexOutOfBoundsException when `index < 0` or `index >= size()`
    */
    virtual E &get(long index) = 0;
    virtual const E &get(long index) const = 0;

    /**
    @return the element that was at `index`
    @throws IndexOutOfBoundsException when `index < 0` or `index >= size()`
    */
    virtual E set(long index, E element) = 0;

    /**
    Adds the element at the end.
    @return true
    */
    virtual BOOLEAN add(E element) = 0;

    /**
    @return the removed element
    @throws IndexOutOfBoundsException when `index < 0` or `index >= size()`
    */
    virtual E remove(long index) = 0;

    virtual void clear() = 0;
};

#endif
