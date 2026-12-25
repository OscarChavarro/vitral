#ifndef __HASH_MAP_NODE__
#define __HASH_MAP_NODE__

#include <stddef.h>

#include "java/util/_HashMapTreeLinks.h"

/**
The part of an entry of a `HashMap` that does not depend on the types of the
key and the value (internal to `HashMap`): its hash and its place in the
bucket. It is only made and deleted as a `_HashMapEntry`.
*/
class _HashMapNode {
  private:
    // 32 bits, with their sign
    long hash;
    /// ARENA: next entry of the same bucket of the `HashMap`, or null; deleted in
    /// `HashMap::clear` or `HashMap::remove`.
    _HashMapNode *nextRef;
    /// OWN: place in the tree of the bucket, or null when the bucket is a plain list; deleted in
    /// `setTree` or in the destructor.
    _HashMapTreeLinks *tree;

    _HashMapNode(const _HashMapNode &);
    _HashMapNode &operator=(const _HashMapNode &);

  public:
    _HashMapNode(long inHash):
        hash(inHash),
        nextRef(NULL),
        tree(NULL)
    {
    }

    ~_HashMapNode() { delete tree; }

    long getHash() const { return hash; }
    /// ARENA (return): entry of the same bucket of the `HashMap`, or null.
    _HashMapNode *getNext() const { return nextRef; }
    /// ARENA: `valueRef`: entry of the same bucket of the `HashMap`, or null.
    void setNext(_HashMapNode *valueRef) { nextRef = valueRef; }
    /// BORROW (return): links owned by this entry, or null; valid until `setTree`.
    _HashMapTreeLinks *getTree() const { return tree; }
    /// OWN: `inTree`: ownership passes to this entry, or null.
    void
    setTree(_HashMapTreeLinks *inTree)
    {
        if ( inTree != tree ) {
            delete tree;
            tree = inTree;
        }
    }
};

#endif
