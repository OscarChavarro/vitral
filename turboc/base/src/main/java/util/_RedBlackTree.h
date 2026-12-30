#ifndef __RED_BLACK_TREE__
#define __RED_BLACK_TREE__

#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/_TreeMapNode.h"

/**
The red-black tree of a `TreeMap` (internal to `TreeMap`): the part that does
not depend on the types of the key and the value. The map looks for the place of
a key, and this class links the entries and keeps the tree balanced:

- The root and the empty places are black.
- The children of a red entry are black.
- All the ways from an entry down to an empty place have the same number of
  black entries.

So the way to any entry has at most `2 * log2(size + 1)` entries. An entry does
not move while it is in the tree: only its links change.
*/
class _RedBlackTree {
  private:
    /// ARENA: entries of the map, which deletes them; null when it is empty.
    _TreeMapNode *rootRef;
    long elementCount;

    /// ARENA: `nodeRef`: entry of the tree, or null.
    static BOOLEAN isRed(const _TreeMapNode *nodeRef);
    /// ARENA: `nodeRef`: entry of the tree, or null. Return: as it.
    static _TreeMapNode *getDeepest(_TreeMapNode *nodeRef, BOOLEAN isLeft);
    void replaceChild(_TreeMapNode *parentRef, const _TreeMapNode *oldRef, _TreeMapNode *newRef);
    void rotate(_TreeMapNode *nodeRef, BOOLEAN isLeft);
    void balanceInsertion(_TreeMapNode *nodeRef);
    void balanceDeletion(_TreeMapNode *nodeRef);
    void exchangeWithFollowing(_TreeMapNode *nodeRef);

    _RedBlackTree(const _RedBlackTree &);
    _RedBlackTree &operator=(const _RedBlackTree &);

  public:
    _RedBlackTree(): rootRef(NULL), elementCount(0) {}

    long getElementCount() const { return elementCount; }
    /// ARENA (return): entry of the tree, or null when it is empty.
    _TreeMapNode *getRoot() const { return rootRef; }
    /// ARENA (return): entry of the tree, or null when it is empty.
    _TreeMapNode *getFirst() const { return getDeepest(rootRef, TRUE); }
    /// ARENA (return): entry of the tree, or null when it is empty.
    _TreeMapNode *getLast() const { return getDeepest(rootRef, FALSE); }

    /**
    @return the entry that goes after `nodeRef` in the order of the tree, or
    null when it is the last one
    */
    /// ARENA: `nodeRef`: entry of the tree. Return: as it.
    static _TreeMapNode *getFollowing(const _TreeMapNode *nodeRef);

    /**
    Adds an entry in an empty place.
    @param isLeft the side of `parentRef` where the place is
    */
    /// ARENA: `nodeRef`, `parentRef`: new entry, and the one above its place, or null when the tree
    /// is empty.
    void add(_TreeMapNode *nodeRef, _TreeMapNode *parentRef, BOOLEAN isLeft);

    /**
    Takes an entry out of the tree.
    */
    /// ARENA: `nodeRef`: entry of the tree; the caller deletes it.
    void remove(_TreeMapNode *nodeRef);

    /**
    Takes an entry without children out of a tree that is going to be empty,
    without balance. `cursorRef` is null at the start, and has the place where
    the next call continues.
    @return null when there are no more entries
    */
    /// ARENA: `cursorRef`: entry of the tree, or null. Return: entry that the caller deletes, or
    /// null.
    _TreeMapNode *takeLeaf(_TreeMapNode *&cursorRef);
};

#endif
