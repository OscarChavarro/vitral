#ifndef __TREE_MAP_NODE__
#define __TREE_MAP_NODE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"

/**
The part of an entry of a `TreeMap` that does not depend on the types of the
key and the value (internal to `TreeMap`): its place in the tree. It is only
made and deleted as a `_TreeMapEntry`.
*/
class _TreeMapNode {
  private:
    /// ARENA: entries of the same `TreeMap`, or null; deleted by it.
    _TreeMapNode *parentRef;
    /// ARENA: as `parentRef`.
    _TreeMapNode *leftRef;
    /// ARENA: as `parentRef`.
    _TreeMapNode *rightRef;
    BOOLEAN red;

    _TreeMapNode(const _TreeMapNode &);
    _TreeMapNode &operator=(const _TreeMapNode &);

  public:
    _TreeMapNode():
        parentRef(NULL),
        leftRef(NULL),
        rightRef(NULL),
        red(FALSE)
    {
    }

    /// ARENA (return): entry of the same map, or null.
    _TreeMapNode *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void setParent(_TreeMapNode *valueRef) { parentRef = valueRef; }
    /// ARENA (return): entry of the same map, or null.
    _TreeMapNode *getChild(BOOLEAN isLeft) const { return isLeft ? leftRef : rightRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void
    setChild(BOOLEAN isLeft, _TreeMapNode *valueRef)
    {
        if ( isLeft ) {
            leftRef = valueRef;
        }
        else {
            rightRef = valueRef;
        }
    }
    BOOLEAN isRed() const { return red; }
    void setRed(BOOLEAN value) { red = value; }
};

#endif
