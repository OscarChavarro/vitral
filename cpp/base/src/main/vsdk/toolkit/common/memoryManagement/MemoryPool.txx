#ifndef __MEMORY_POOL_TXX__
#define __MEMORY_POOL_TXX__

#include "vsdk/toolkit/common/memoryManagement/MemoryPool.h"
template <class T>
MemoryPool<T>::MemoryPool():
    head(nullptr),
    tailRef(nullptr),
    currentRef(nullptr),
    initialized(false)
{
}

template <class T>
MemoryPool<T>::~MemoryPool() {
    /// OWN: block of the list `head`; deleted in this loop.
    Block *it = head;
    while ( it != nullptr ) {
        /// OWN: next block of the list `head`; deleted in the next turn of the loop.
        Block *next = it->nextRef;
        destroyBlock(it);
        it = next;
    }
    head = nullptr;
    tailRef = nullptr;
    currentRef = nullptr;
    initialized = false;
}

template <class T>
typename MemoryPool<T>::Block *
MemoryPool<T>::createBlock(long int capacityElements) {
    if ( capacityElements <= 0 ) {
        return nullptr;
    }
    /// OWN: deleted in this function, returned to the caller.
    Block *block = new Block();
    if ( block == nullptr ) {
        return nullptr;
    }
    block->buffer = new char[capacityElements * static_cast<long int>(sizeof(T))];
    if ( block->buffer == nullptr ) {
        delete block;
        return nullptr;
    }
    block->capacityElements = capacityElements;
    block->usedElements = 0;
    block->prevRef = nullptr;
    block->nextRef = nullptr;
    return block;
}

template <class T>
void
MemoryPool<T>::destroyBlock(Block *block) {
    if ( block == nullptr ) {
        return;
    }
    delete[] block->buffer;
    block->buffer = nullptr;
    delete block;
}

template <class T>
void
MemoryPool<T>::init(long int sizeInBytes) {
    if ( initialized ) {
        return;
    }

    if ( sizeInBytes <= 0 ) {
        return;
    }

    long int elements = sizeInBytes / static_cast<long int>(sizeof(T));
    if ( elements <= 0 ) {
        elements = 1;
    }

    /// OWN: handed to `head`, handed to `tailRef`, handed to `currentRef`.
    Block *first = createBlock(elements);
    if ( first == nullptr ) {
        return;
    }

    head = first;
    tailRef = first;
    currentRef = first;
    initialized = true;
}

template <class T>
T *
MemoryPool<T>::allocate(int numberOfElements) {
    if ( !initialized || numberOfElements <= 0 ) {
        return nullptr;
    }

    const long int request = static_cast<long int>(numberOfElements);
    if ( request <= 0 ) {
        return nullptr;
    }

    /// ARENA: block of the list `head` of this pool; valid in this function.
    Block *scanRef = currentRef != nullptr ? currentRef : tailRef;
    while ( scanRef != nullptr ) {
        if ( scanRef->usedElements + request <= scanRef->capacityElements ) {
            /// ARENA: memory of a block of this pool; deleted with the pool.
            T *outRef = reinterpret_cast<T *>(
                scanRef->buffer + (scanRef->usedElements * static_cast<long int>(sizeof(T))));
            scanRef->usedElements += request;
            currentRef = scanRef;
            return outRef;
        }
        scanRef = scanRef->nextRef;
    }

    return nullptr;
}

template <class T>
void
MemoryPool<T>::free(int numberOfElements) {
    if ( !initialized || numberOfElements <= 0 ) {
        return;
    }

    const long int release = static_cast<long int>(numberOfElements);
    long int remaining = release;
    /// ARENA: block of the list `head` of this pool; valid in this function.
    Block *scanRef = currentRef != nullptr ? currentRef : tailRef;
    while ( scanRef != nullptr && remaining > 0 ) {
        if ( scanRef->usedElements >= remaining ) {
            scanRef->usedElements -= remaining;
            remaining = 0;
            currentRef = scanRef;
        } else {
            remaining -= scanRef->usedElements;
            scanRef->usedElements = 0;
            scanRef = scanRef->prevRef;
            currentRef = scanRef;
        }
    }

    if ( currentRef == nullptr ) {
        currentRef = head;
    }
}

template <class T>
void
MemoryPool<T>::clear() {
    /// ARENA: block of the list `head` of this pool; valid in this function.
    for ( Block *itRef = head; itRef != nullptr; itRef = itRef->nextRef ) {
        itRef->usedElements = 0;
    }
    currentRef = head;
}

template <class T>
bool
MemoryPool<T>::expand(int numberOfElements) {
    if ( numberOfElements <= 0 ) {
        return true;
    }

    const long int grow = static_cast<long int>(numberOfElements);
    if ( grow <= 0 ) {
        return false;
    }

    /// OWN: handed to `head`, handed to `tailRef`, handed to `currentRef`.
    Block *newBlock = createBlock(grow);
    if ( newBlock == nullptr ) {
        return false;
    }

    if ( head == nullptr ) {
        head = newBlock;
        tailRef = newBlock;
        currentRef = newBlock;
    } else {
        newBlock->prevRef = tailRef;
        tailRef->nextRef = newBlock;
        tailRef = newBlock;
        currentRef = newBlock;
    }
    initialized = true;
    return true;
}

#endif
