#ifndef __SHARED_POINTER__
#define __SHARED_POINTER__

#include "java/util/concurrent/atomic/AtomicLong.h"

/**
Reference counted pointer (the Java references to an object shared by
several owners): the pointed object is deleted when the last
`SharedPointer` referencing it is destroyed or reset. The reference counter
is thread safe, but (as for any object) one `SharedPointer` must not be
modified by one thread while other threads access it.
*/
template<class T>
class SharedPointer {
  private:
    /// OWN: shared by the counted copies; deleted in `release` by the last one.
    T *pointer;
    /// OWN: counter shared by the copies; deleted in `release` by the last one.
    java::AtomicLong *references;

    void
    retain()
    {
        if ( references != nullptr ) {
            references->incrementAndGet();
        }
    }

    void
    release()
    {
        if ( references != nullptr && references->decrementAndGet() == 0 ) {
            delete pointer;
            delete references;
        }
        pointer = nullptr;
        references = nullptr;
    }

  public:
    SharedPointer() : pointer(nullptr), references(nullptr) {}

    /// OWN: `inPointer`: ownership passes to this counted pointer and its copies; the last one
    /// deletes it.
    explicit SharedPointer(T *inPointer) :
        pointer(inPointer),
        references(inPointer != nullptr ? new java::AtomicLong(1) : nullptr)
    {
    }

    SharedPointer(const SharedPointer<T> &other) :
        pointer(other.pointer), references(other.references)
    {
        retain();
    }

    ~SharedPointer()
    {
        release();
    }

    SharedPointer<T> &
    operator=(const SharedPointer<T> &other)
    {
        if ( references != other.references ) {
            SharedPointer<T> copy(other);
            release();
            pointer = copy.pointer;
            references = copy.references;
            copy.pointer = nullptr;
            copy.references = nullptr;
        }
        return *this;
    }

    void
    reset()
    {
        release();
    }

    /// BORROW (return): the pointed object; valid while a counted pointer to it lives; never
    /// deleted by the caller.
    T *
    get() const
    {
        return pointer;
    }

    /// BORROW (return): the pointed object; valid while a counted pointer to it lives; never
    /// deleted by the caller.
    T *
    operator->() const
    {
        return pointer;
    }

    T &
    operator*() const
    {
        return *pointer;
    }

    explicit operator bool() const
    {
        return pointer != nullptr;
    }
};

#endif
