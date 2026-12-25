#ifndef __MEMORY_POOL__
#define __MEMORY_POOL__

#include "java/lang/Object.h"
template <class T>
class MemoryPool final : public java::Object {
  private:
    struct Block {
        /// OWN: deleted in `MemoryPool::destroyBlock`.
        char *buffer;
        long int capacityElements;
        long int usedElements;
        /// ARENA: block of the list `head` of the same `MemoryPool`; deleted with the pool.
        Block *prevRef;
        /// ARENA: block of the list `head` of the same `MemoryPool`; deleted with the pool.
        Block *nextRef;
    };

    /// OWN: first block; all the blocks deleted in the destructor with `destroyBlock`.
    Block *head;
    /// ARENA: last block of the list `head` of this pool; deleted with the pool.
    Block *tailRef;
    /// ARENA: block in use of the list `head` of this pool; deleted with the pool.
    Block *currentRef;
    bool initialized;

    /// OWN (return): new block, or null; the caller links it to the list `head`; deleted with
    /// `destroyBlock`.
    static Block *createBlock(long int capacityElements);
    /// OWN: `block`: deleted by the callee.
    static void destroyBlock(Block *block);

  public:
    MemoryPool();
    MemoryPool(const MemoryPool &) = delete;
    MemoryPool &operator=(const MemoryPool &) = delete;
    ~MemoryPool() final;

    void init(long int sizeInBytes);
    /// ARENA (return): memory of a block of this pool, or null; valid until `free`, `clear` or the
    /// end of the pool; never deleted.
    T *allocate(int numberOfElements);
    void free(int numberOfElements);
    void clear();
    bool expand(int numberOfElements);
};


#endif
