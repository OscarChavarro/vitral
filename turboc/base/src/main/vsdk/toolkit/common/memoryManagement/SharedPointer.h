#ifndef __SHARED_POINTER__
#define __SHARED_POINTER__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/concurrent/locks/ReentrantLock.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

/**
Reference counted pointer: the
pointed object is deleted when the last `SharedPointer` referencing it is
destroyed or reset. The reference counter is thread safe, but (as for
one owner object must not be modified by
one thread while other threads access it.
*/
template<class T>
class SharedPointer {
  private:
    class ControlBlock {
      private:
        ReentrantLock lock;
        long references;

      public:
        ControlBlock() : lock(), references(1) {}
        ReentrantLock &getLock() { return lock; }
        long getReferences() const { return references; }
        void setReferences(long value) { references = value; }
    };

    /// OWN: deleted in `SharedPointer::release` by the last counted copy.
    T *pointer;
    /// OWN: deleted in `SharedPointer::release`.
    ControlBlock *control;

    void retain()
    {
        if ( control != NULL ) {
            ReentrantLockGuard guard(control->getLock());
            control->setReferences(control->getReferences() + 1);
        }
    }

    void release()
    {
        if ( control == NULL ) {
            return;
        }
        BOOLEAN last;
        {
            ReentrantLockGuard guard(control->getLock());
            control->setReferences(control->getReferences() - 1);
            last = control->getReferences() == 0;
        }
        if ( last ) {
            delete pointer;
            delete control;
        }
        pointer = NULL;
        control = NULL;
    }

  public:
    SharedPointer() : pointer(NULL), control(NULL) {}

    /// OWN: `inPointer`: ownership passes to this counted pointer and its copies; the last one
    /// deletes it.
    explicit SharedPointer(T *inPointer) :
        pointer(inPointer), control(inPointer != NULL ? new ControlBlock() : NULL)
    {
    }

    SharedPointer(const SharedPointer<T> &other) :
        pointer(other.pointer), control(other.control)
    {
        retain();
    }

    ~SharedPointer()
    {
        release();
    }

    SharedPointer<T> &operator=(const SharedPointer<T> &other)
    {
        if ( control != other.control ) {
            SharedPointer<T> copy(other);
            release();
            pointer = copy.pointer;
            control = copy.control;
            copy.pointer = NULL;
            copy.control = NULL;
        }
        return *this;
    }

    void reset()
    {
        release();
    }

    /// BORROW (return): the pointed object; valid while a counted pointer to it lives; never
    /// deleted by the caller.
    T *get() const
    {
        return pointer;
    }

    /// BORROW (return): the pointed object; valid while a counted pointer to it lives; never
    /// deleted by the caller.
    T *operator->() const
    {
        return pointer;
    }

    T &operator*() const
    {
        return *pointer;
    }

    BOOLEAN operator!() const
    {
        return pointer == NULL;
    }
};

#endif
