#ifndef __PRIORITY_QUEUE__
#define __PRIORITY_QUEUE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Object.h"
#include "java/util/Comparator.h"
#include "java/util/Iterator.h"
#include "java/util/function/Consumer.h"
#include "java/util/function/Predicate.h"

template <class T>
class PriorityQueue : public Object {
  private:
    enum { DEFAULT_CAPACITY = 11 };

    int currentSize;
    int maxSize;
    int activeLimit;
    /// OWN: heap of the elements; deleted in `releaseStorage`, called by the destructor.
    T *data;

    void init(int initialCapacity);
    void allocateStorage(int capacity);
    void releaseStorage();
    void ensureCapacity(int requiredCapacity);
    void siftUp(int index);
    void siftDown(int index);
    BOOLEAN lessThan(const T& a, const T& b) const;

    // The functions of `iterator()`
    /// BORROW: `queueRef`: valid during the call; never deleted here.
    static long iteratorSize(const void *queueRef);
    /// BORROW: `queueRef`: valid during the call; never deleted here.
    static const T &iteratorElement(const void *queueRef, long index);

  public:
    PriorityQueue();
    PriorityQueue(int initialCapacity);
    virtual ~PriorityQueue();

    BOOLEAN add(const T& elem);
    BOOLEAN offer(const T& elem);
    T peek();
    T poll();
    int size() const;
    void clear();

    /**
    As Java `PriorityQueue.iterator`: the elements in no particular order
    (the order of the heap).
    */
    Iterator<T> iterator() const;

    BOOLEAN removeIf(Predicate<T>& p);
    void forEach(Consumer<T>& action) const;

    BOOLEAN contains(const T& elem) const;
    BOOLEAN remove(const T& elem);
    /// OWN (return): new object; the caller deletes it.
    T* toArray() const;
    /// BORROW: `targetRef`: can be returned to the caller; never deleted here.
    /// BORROW (return): parameter `targetRef`; never deleted by the caller.
    T* toArray(T* targetRef) const;
private:
    // Not copyable: declared and not defined
    PriorityQueue(const PriorityQueue&);
    PriorityQueue& operator=(const PriorityQueue&);
};


#endif
