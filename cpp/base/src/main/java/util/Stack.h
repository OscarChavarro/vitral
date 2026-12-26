#ifndef __JAVA_STACK__
#define __JAVA_STACK__

#include "java/lang/ArrayIndexOutOfBoundsException.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "java/util/EmptyStackException.h"
#include "java/util/List.h"

namespace java {

/**
Emulation of `java.util.Stack`: a list whose last element is the top.

C++ port note: it has an `ArrayList` inside (Java: a `Vector`), as that class can
not be extended.
*/
template <class E>
class Stack final: public List<E> {
  private:
    ArrayList<E> elements;

    long
    checkIndex(long index) const
    {
        if ( index < 0 || index >= elements.size() ) {
            throw ArrayIndexOutOfBoundsException(
                String("Array index out of range: ") + String::valueOf(index));
        }
        return index;
    }

    long
    top() const
    {
        if ( elements.isEmpty() ) {
            throw EmptyStackException();
        }
        return elements.size() - 1;
    }

  public:
    Stack(): elements() {}

    long size() const override { return elements.size(); }
    bool isEmpty() const override { return elements.isEmpty(); }
    bool contains(const E &element) const override { return elements.contains(element); }
    ArrayList<E> toArray() const override { return elements; }

    /**
    @throws ArrayIndexOutOfBoundsException when the index is not in the stack,
    as all the methods with an index
    */
    E &get(long index) override { return elements.get(checkIndex(index)); }
    const E &get(long index) const override { return elements.get(checkIndex(index)); }
    E set(long index, E element) override { return elements.set(checkIndex(index), element); }
    bool add(E element) override { return elements.add(element); }
    E remove(long index) override { return elements.remove(checkIndex(index)); }
    void clear() override { elements.clear(); }

    /**
    The elements from the bottom to the top.
    */
    Iterator<E> iterator() const { return elements.iterator(); }

    /**
    Adds the element at the top.
    @return the element
    */
    const E &
    push(const E &element)
    {
        elements.add(element);
        return elements.get(elements.size() - 1);
    }

    /**
    Removes the element of the top.
    @throws EmptyStackException when the stack is empty
    */
    E pop() { return elements.remove(top()); }

    /**
    @return the element of the top
    @throws EmptyStackException when the stack is empty
    */
    E &peek() { return elements.get(top()); }
    const E &peek() const { return elements.get(top()); }

    bool empty() const { return elements.isEmpty(); }

    /**
    @return the distance from the top (1 is the top) of the nearest element
    equal to the given one, or -1
    */
    long
    search(const E &element) const
    {
        for ( long i = elements.size() - 1; i >= 0; i-- ) {
            if ( Objects::equals(elements.get(i), element) ) {
                return elements.size() - i;
            }
        }
        return -1;
    }
};

}

#endif
