#include "java/util/_RedBlackTree.h"

namespace java {

bool
_RedBlackTree::isRed(const _TreeMapNode *nodeRef)
{
    return nodeRef != nullptr && nodeRef->isRed();
}

/**
@return the first (or the last) entry of the part of the tree below `nodeRef`
*/
_TreeMapNode *
_RedBlackTree::getDeepest(_TreeMapNode *nodeRef, bool isLeft)
{
    while ( nodeRef != nullptr && nodeRef->getChild(isLeft) != nullptr ) {
        nodeRef = nodeRef->getChild(isLeft);
    }
    return nodeRef;
}

_TreeMapNode *
_RedBlackTree::getFollowing(const _TreeMapNode *nodeRef)
{
    if ( nodeRef->getChild(false) != nullptr ) {
        return getDeepest(nodeRef->getChild(false), true);
    }
    /// ARENA: entry above `nodeRef`, or null; valid in this function.
    _TreeMapNode *parentRef = nodeRef->getParent();
    while ( parentRef != nullptr && parentRef->getChild(false) == nodeRef ) {
        nodeRef = parentRef;
        parentRef = nodeRef->getParent();
    }
    return parentRef;
}

/**
Puts `newRef`, or nothing, in the place that `oldRef` has below `parentRef`
(null: at the root).
*/
/// ARENA: `parentRef`, `oldRef`, `newRef`: entries of the tree, or null.
void
_RedBlackTree::replaceChild(
    _TreeMapNode *parentRef,
    const _TreeMapNode *oldRef,
    _TreeMapNode *newRef)
{
    if ( newRef != nullptr ) {
        newRef->setParent(parentRef);
    }
    if ( parentRef == nullptr ) {
        rootRef = newRef;
    }
    else {
        parentRef->setChild(parentRef->getChild(true) == oldRef, newRef);
    }
}

/**
Rotates to the left (or to the right): the child of the other side takes the
place of `nodeRef`, which goes below it.
*/
/// ARENA: `nodeRef`: entry of the tree.
void
_RedBlackTree::rotate(_TreeMapNode *nodeRef, bool isLeft)
{
    /// ARENA: child that goes up; valid in this function.
    _TreeMapNode *childRef = nodeRef->getChild(!isLeft);
    /// ARENA: child of `childRef` that changes its parent, or null; valid in this function.
    _TreeMapNode *innerRef = childRef->getChild(isLeft);
    nodeRef->setChild(!isLeft, innerRef);
    if ( innerRef != nullptr ) {
        innerRef->setParent(nodeRef);
    }
    replaceChild(nodeRef->getParent(), nodeRef, childRef);
    childRef->setChild(isLeft, nodeRef);
    nodeRef->setParent(childRef);
}

/**
Restores the colors of the tree after `nodeRef` was added as a leaf.
*/
/// ARENA: `nodeRef`: entry of the tree.
void
_RedBlackTree::balanceInsertion(_TreeMapNode *nodeRef)
{
    nodeRef->setRed(true);
    while ( isRed(nodeRef->getParent()) ) {
        /// ARENA: parent of the entry, red; valid in this turn of the loop.
        _TreeMapNode *parentRef = nodeRef->getParent();
        /// ARENA: parent of `parentRef`, as the root is black; valid in this turn of the loop.
        _TreeMapNode *grandRef = parentRef->getParent();
        const bool isLeft = grandRef->getChild(true) == parentRef;
        /// ARENA: brother of `parentRef`, or null; valid in this turn of the loop.
        _TreeMapNode *uncleRef = grandRef->getChild(!isLeft);
        if ( isRed(uncleRef) ) {
            uncleRef->setRed(false);
            parentRef->setRed(false);
            grandRef->setRed(true);
            nodeRef = grandRef;
            continue;
        }
        if ( parentRef->getChild(!isLeft) == nodeRef ) {
            rotate(parentRef, isLeft);
            nodeRef = parentRef;
            parentRef = nodeRef->getParent();
        }
        parentRef->setRed(false);
        grandRef->setRed(true);
        rotate(grandRef, !isLeft);
    }
    rootRef->setRed(false);
}

/**
Restores the colors of the tree when the ways through `nodeRef` have a black
entry less.
*/
/// ARENA: `nodeRef`: entry of the tree.
void
_RedBlackTree::balanceDeletion(_TreeMapNode *nodeRef)
{
    while ( nodeRef != rootRef && !isRed(nodeRef) ) {
        /// ARENA: parent of the entry; valid in this turn of the loop.
        _TreeMapNode *parentRef = nodeRef->getParent();
        const bool isLeft = parentRef->getChild(true) == nodeRef;
        /// ARENA: brother of the entry, which exists as its ways have a black entry at least;
        /// valid in this turn of the loop.
        _TreeMapNode *brotherRef = parentRef->getChild(!isLeft);
        if ( isRed(brotherRef) ) {
            brotherRef->setRed(false);
            parentRef->setRed(true);
            rotate(parentRef, isLeft);
            brotherRef = parentRef->getChild(!isLeft);
        }
        /// ARENA: child of the brother on the other side of the entry, or null; valid in this
        /// turn of the loop.
        _TreeMapNode *outsideRef = brotherRef->getChild(!isLeft);
        if ( !isRed(outsideRef) ) {
            /// ARENA: child of the brother on the side of the entry, or null; valid in this block.
            _TreeMapNode *insideRef = brotherRef->getChild(isLeft);
            brotherRef->setRed(true);
            if ( !isRed(insideRef) ) {
                nodeRef = parentRef;
                continue;
            }
            insideRef->setRed(false);
            rotate(brotherRef, !isLeft);
            outsideRef = brotherRef;
            brotherRef = insideRef;
        }
        brotherRef->setRed(parentRef->isRed());
        parentRef->setRed(false);
        outsideRef->setRed(false);
        rotate(parentRef, isLeft);
        nodeRef = rootRef;
    }
    nodeRef->setRed(false);
}

/**
An entry with two children changes places with the one that follows it, which
has no left child.
*/
/// ARENA: `nodeRef`: entry of the tree.
void
_RedBlackTree::exchangeWithFollowing(_TreeMapNode *nodeRef)
{
    /// ARENA: children of the entry; valid in this function.
    _TreeMapNode *leftRef = nodeRef->getChild(true);
    /// ARENA: as `leftRef`.
    _TreeMapNode *rightRef = nodeRef->getChild(false);
    /// ARENA: entry that follows; valid in this function.
    _TreeMapNode *followingRef = getDeepest(rightRef, true);
    /// ARENA: right child of `followingRef`, or null; valid in this function.
    _TreeMapNode *followingRightRef = followingRef->getChild(false);
    /// ARENA: parent of `followingRef`; valid in this function.
    _TreeMapNode *followingParentRef = followingRef->getParent();
    const bool followingIsRed = followingRef->isRed();
    followingRef->setRed(nodeRef->isRed());
    nodeRef->setRed(followingIsRed);
    replaceChild(nodeRef->getParent(), nodeRef, followingRef);
    if ( followingRef == rightRef ) {
        followingRef->setChild(false, nodeRef);
        nodeRef->setParent(followingRef);
    }
    else {
        followingParentRef->setChild(true, nodeRef);
        nodeRef->setParent(followingParentRef);
        followingRef->setChild(false, rightRef);
        rightRef->setParent(followingRef);
    }
    followingRef->setChild(true, leftRef);
    leftRef->setParent(followingRef);
    nodeRef->setChild(true, nullptr);
    nodeRef->setChild(false, followingRightRef);
    if ( followingRightRef != nullptr ) {
        followingRightRef->setParent(nodeRef);
    }
}

void
_RedBlackTree::add(_TreeMapNode *nodeRef, _TreeMapNode *parentRef, bool isLeft)
{
    nodeRef->setParent(parentRef);
    if ( parentRef == nullptr ) {
        rootRef = nodeRef;
    }
    else {
        parentRef->setChild(isLeft, nodeRef);
    }
    elementCount++;
    balanceInsertion(nodeRef);
}

void
_RedBlackTree::remove(_TreeMapNode *nodeRef)
{
    elementCount--;
    if ( nodeRef->getChild(true) != nullptr && nodeRef->getChild(false) != nullptr ) {
        exchangeWithFollowing(nodeRef);
    }
    /// ARENA: only child of the entry, or null; valid in this function.
    _TreeMapNode *childRef = nodeRef->getChild(nodeRef->getChild(true) != nullptr);
    if ( childRef != nullptr ) {
        // The child is red, and takes the place and the color of the entry
        replaceChild(nodeRef->getParent(), nodeRef, childRef);
        childRef->setRed(false);
        return;
    }
    // Balanced while the entry still marks the place that is left empty
    if ( !nodeRef->isRed() ) {
        balanceDeletion(nodeRef);
    }
    replaceChild(nodeRef->getParent(), nodeRef, nullptr);
}

_TreeMapNode *
_RedBlackTree::takeLeaf(_TreeMapNode *&cursorRef)
{
    /// ARENA: entry of the way down; valid in this function.
    _TreeMapNode *leafRef = cursorRef == nullptr ? rootRef : cursorRef;
    if ( leafRef == nullptr ) {
        return nullptr;
    }
    /// ARENA: child of `leafRef`, or null; valid in this function.
    _TreeMapNode *childRef = leafRef;
    while ( childRef != nullptr ) {
        leafRef = childRef;
        childRef = leafRef->getChild(leafRef->getChild(true) != nullptr);
    }
    cursorRef = leafRef->getParent();
    replaceChild(cursorRef, leafRef, nullptr);
    elementCount--;
    return leafRef;
}

}
