#ifndef __JAVA_TREE_MAP_NODE__
#define __JAVA_TREE_MAP_NODE__

namespace java {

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
    bool red;

  public:
    _TreeMapNode():
        parentRef(nullptr),
        leftRef(nullptr),
        rightRef(nullptr),
        red(false)
    {
    }

    _TreeMapNode(const _TreeMapNode &) = delete;
    _TreeMapNode &operator=(const _TreeMapNode &) = delete;

    /// ARENA (return): entry of the same map, or null.
    _TreeMapNode *getParent() const { return parentRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void setParent(_TreeMapNode *valueRef) { parentRef = valueRef; }
    /// ARENA (return): entry of the same map, or null.
    _TreeMapNode *getChild(bool isLeft) const { return isLeft ? leftRef : rightRef; }
    /// ARENA: `valueRef`: entry of the same map, or null.
    void
    setChild(bool isLeft, _TreeMapNode *valueRef)
    {
        if ( isLeft ) {
            leftRef = valueRef;
        }
        else {
            rightRef = valueRef;
        }
    }
    bool isRed() const { return red; }
    void setRed(bool value) { red = value; }
};

}

#endif
