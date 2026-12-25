#ifndef __HASH_MAP_TREE_LINKS__
#define __HASH_MAP_TREE_LINKS__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"

class _HashMapNode;

/**
Place of an entry of a `HashMap` in the red-black tree of its bucket
(internal to `HashMap`). It is apart from the entry, as most of the buckets
are plain lists, and because an entry must not move when its bucket turns
into a tree: `HashMap::get` gives a pointer to its value.
*/
class _HashMapTreeLinks {
  private:
    /// ARENA: entries of the same bucket of the `HashMap`, or null; deleted by it.
    _HashMapNode *parentRef;
    /// ARENA: as `parentRef`.
    _HashMapNode *leftRef;
    /// ARENA: as `parentRef`.
    _HashMapNode *rightRef;
    /// ARENA: as `parentRef`; the entry whose next one is this entry.
    _HashMapNode *previousRef;
    BOOLEAN red;

  public:
    _HashMapTreeLinks():
        parentRef(NULL),
        leftRef(NULL),
        rightRef(NULL),
        previousRef(NULL),
        red(FALSE)
    {
    }

    /// ARENA (return): entry of the same bucket, or null.
    _HashMapNode *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void setParent(_HashMapNode *valueRef) { parentRef = valueRef; }
    /// ARENA (return): entry of the same bucket, or null.
    _HashMapNode *getChild(BOOLEAN isLeft) const { return isLeft ? leftRef : rightRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void
    setChild(BOOLEAN isLeft, _HashMapNode *valueRef)
    {
        if ( isLeft ) {
            leftRef = valueRef;
        }
        else {
            rightRef = valueRef;
        }
    }
    /// ARENA (return): entry of the same bucket, or null.
    _HashMapNode *getPrevious() const { return previousRef; }
    /// ARENA: `valueRef`: entry of the same bucket, or null.
    void setPrevious(_HashMapNode *valueRef) { previousRef = valueRef; }
    BOOLEAN isRed() const { return red; }
    void setRed(BOOLEAN value) { red = value; }
};

#endif
