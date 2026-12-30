#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "java/util/_HashMapTable.h"

static const long DEFAULT_INITIAL_CAPACITY = 16L;
#ifdef __TURBOC__
// The largest power of two of pointers that fit in one segment
static const long MAXIMUM_CAPACITY = 8192L;
#else
static const long MAXIMUM_CAPACITY = 0x40000000L;
#endif
static const float LOAD_FACTOR = 0.75F;
// Entries of a bucket that turn it into a tree, and back into a list
static const long TREEIFY_THRESHOLD = 8L;
static const long UNTREEIFY_THRESHOLD = 6L;
// A smaller table is doubled instead of getting a tree
static const long MIN_TREEIFY_CAPACITY = 64L;

_HashMapTable::_HashMapTable(KeyOrder inKeyOrder):
    buckets(NULL),
    bucketCount(0),
    elementCount(0),
    modificationCount(0),
    threshold(0),
    keyOrder(inKeyOrder)
{
}

_HashMapTable::~_HashMapTable()
{
    discard();
}

/**
The smallest power of two that is not less than `capacity`.
*/
long
_HashMapTable::tableSizeFor(long capacity)
{
    long size = 1;
    while ( size < capacity && size < MAXIMUM_CAPACITY ) {
        size *= 2;
    }
    return size;
}

void
_HashMapTable::setInitialCapacity(long capacity)
{
    if ( capacity < 0 ) {
        String message("Illegal initial capacity: ");
        message += String::valueOf(capacity);
        throw IllegalArgumentException(message);
    }
    threshold = tableSizeFor(capacity);
}

void
_HashMapTable::setInitialCapacityFor(long numberOfElements)
{
    if ( numberOfElements > 0 ) {
        threshold = tableSizeFor((long)(((float)numberOfElements) / LOAD_FACTOR + 1.0F));
    }
}

BOOLEAN
_HashMapTable::prepare()
{
    if ( buckets == NULL ) {
        resize();
    }
    return buckets != NULL;
}

/**
Makes the first table, or one with twice the buckets. The entries of a bucket
go to the bucket of the same index or to the new one at the old size further
on, in the same order. Without memory (Turbo C++ 3.0) the table is not
changed.
*/
void
_HashMapTable::resize()
{
    const long oldCount = bucketCount;
    if ( oldCount >= MAXIMUM_CAPACITY ) {
        threshold = 0x7FFFFFFFL;
        return;
    }
    long newCount = oldCount * 2;
    if ( oldCount == 0 ) {
        newCount = threshold > 0 ? threshold : DEFAULT_INITIAL_CAPACITY;
    }

    /// OWN: handed to `buckets`.
    _HashMapNode **newBuckets = new _HashMapNode *[(size_t)newCount];
    if ( newBuckets == NULL ) {
        return;
    }
    long i;
    for ( i = 0; i < newCount; i++ ) {
        newBuckets[i] = NULL;
    }
    for ( i = 0; i < oldCount; i++ ) {
        if ( buckets[i] != NULL ) {
            splitBucket(newBuckets, i);
        }
    }
    delete[] buckets;
    buckets = newBuckets;
    bucketCount = newCount;
    threshold = (long)(((float)newCount) * LOAD_FACTOR);
}

/**
Moves the entries of a bucket, list or tree, to its two buckets of the new
table.
*/
/// BORROW: `newBucketsRef`: new table; valid during the call; never deleted here.
void
_HashMapTable::splitBucket(_HashMapNode **newBucketsRef, long index)
{
    const BOOLEAN wasTree = buckets[index]->getTree() != NULL;
    /// ARENA: first and last entries of the two lists; owned by the `HashMap`.
    _HashMapNode *firstRefs[2];
    /// ARENA: as `firstRefs`.
    _HashMapNode *lastRefs[2];
    long counts[2];
    int side;
    for ( side = 0; side < 2; side++ ) {
        firstRefs[side] = NULL;
        lastRefs[side] = NULL;
        counts[side] = 0;
    }
    /// ARENA: entry of the bucket; owned by the `HashMap`.
    _HashMapNode *currentRef = buckets[index];
    while ( currentRef != NULL ) {
        /// ARENA: next entry of the old bucket; owned by the `HashMap`.
        _HashMapNode *nextRef = currentRef->getNext();
        side = (currentRef->getHash() & bucketCount) != 0 ? 1 : 0;
        currentRef->setNext(NULL);
        if ( lastRefs[side] == NULL ) {
            firstRefs[side] = currentRef;
        }
        else {
            lastRefs[side]->setNext(currentRef);
        }
        if ( wasTree ) {
            currentRef->getTree()->setPrevious(lastRefs[side]);
        }
        lastRefs[side] = currentRef;
        counts[side]++;
        currentRef = nextRef;
    }
    for ( side = 0; side < 2; side++ ) {
        /// ARENA: bucket of the new table; valid in this loop.
        _HashMapNode *&bucketRef = newBucketsRef[index + side * bucketCount];
        bucketRef = firstRefs[side];
        if ( !wasTree || bucketRef == NULL ) {
            continue;
        }
        if ( counts[side] <= UNTREEIFY_THRESHOLD ) {
            untreeify(bucketRef);
        }
        else if ( firstRefs[1 - side] != NULL ) {
            // With all the entries on one side the tree is still right
            treeify(bucketRef);
        }
    }
}

/// ARENA: `nodeRef`: entry owned by the `HashMap`; valid until `remove`, `empty` or `discard`.
void
_HashMapTable::add(_HashMapNode *nodeRef)
{
    /// ARENA: bucket of the key; valid until `resize`.
    _HashMapNode *&bucketRef = buckets[nodeRef->getHash() & (bucketCount - 1)];
    if ( bucketRef == NULL ) {
        bucketRef = nodeRef;
    }
    else if ( bucketRef->getTree() != NULL ) {
        putInTree(bucketRef, nodeRef);
    }
    else {
        /// ARENA: last entry of the bucket; valid in this function.
        _HashMapNode *lastRef = bucketRef;
        long count = 1;
        while ( lastRef->getNext() != NULL ) {
            lastRef = lastRef->getNext();
            count++;
        }
        lastRef->setNext(nodeRef);
        if ( count >= TREEIFY_THRESHOLD ) {
            if ( bucketCount < MIN_TREEIFY_CAPACITY ) {
                resize();
            }
            else {
                treeify(bucketRef);
            }
        }
    }
    elementCount++;
    modificationCount++;
    if ( elementCount > threshold ) {
        resize();
    }
}

/// ARENA: `nodeRef`: entry of the table.
void
_HashMapTable::remove(_HashMapNode *nodeRef, BOOLEAN isMovable)
{
    /// ARENA: bucket of the key; valid in this function.
    _HashMapNode *&bucketRef = buckets[nodeRef->getHash() & (bucketCount - 1)];
    if ( nodeRef->getTree() != NULL ) {
        removeFromTree(bucketRef, nodeRef, isMovable);
    }
    else if ( bucketRef == nodeRef ) {
        bucketRef = nodeRef->getNext();
    }
    else {
        /// ARENA: entry before the removed one; valid in this function.
        _HashMapNode *previousRef = bucketRef;
        while ( previousRef->getNext() != nodeRef ) {
            previousRef = previousRef->getNext();
        }
        previousRef->setNext(nodeRef->getNext());
    }
    elementCount--;
    modificationCount++;
}

void
_HashMapTable::empty()
{
    for ( long i = 0; i < bucketCount; i++ ) {
        buckets[i] = NULL;
    }
    elementCount = 0;
    modificationCount++;
}

void
_HashMapTable::discard()
{
    delete[] buckets;
    buckets = NULL;
    bucketCount = 0;
    elementCount = 0;
    modificationCount++;
    threshold = 0;
}

//= Trees ===================================================================

/// ARENA: `nodeRef`: entry of a tree of the table. Return: as it.
_HashMapNode *
_HashMapTable::rootOf(_HashMapNode *nodeRef)
{
    while ( nodeRef->getTree()->getParent() != NULL ) {
        nodeRef = nodeRef->getTree()->getParent();
    }
    return nodeRef;
}

/// ARENA: `nodeRef`: entry of a tree, or null.
BOOLEAN
_HashMapTable::isRed(const _HashMapNode *nodeRef)
{
    return nodeRef != NULL && nodeRef->getTree()->isRed();
}

/**
@return true if a new entry goes to the left of another one. Equal hashes of
keys without order are told apart by address, as Java does by identity.

C++ port note: as numbers, as Turbo C++ only compares the offsets of its far
pointers.
*/
/// ARENA: `newRef`, `nodeRef`: entries of the same bucket.
BOOLEAN
_HashMapTable::goesLeft(const _HashMapNode *newRef, const _HashMapNode *nodeRef) const
{
    if ( newRef->getHash() != nodeRef->getHash() ) {
        return newRef->getHash() < nodeRef->getHash();
    }
    const int order = (*keyOrder)(newRef, nodeRef);
    if ( order != 0 ) {
        return order < 0;
    }
    return (unsigned long)newRef <= (unsigned long)nodeRef;
}

/**
Puts `newRef`, or nothing when it is null, in the place that `oldRef` has below
`parentRef` (null: at the root).
*/
/// ARENA: `rootRef`, `parentRef`, `oldRef`, `newRef`: entries of the same tree.
void
_HashMapTable::replaceChild(_HashMapNode *&rootRef, _HashMapNode *parentRef, _HashMapNode *oldRef,
                            _HashMapNode *newRef)
{
    if ( newRef != NULL ) {
        newRef->getTree()->setParent(parentRef);
    }
    if ( parentRef == NULL ) {
        rootRef = newRef;
    }
    else {
        parentRef->getTree()->setChild(parentRef->getTree()->getChild(TRUE) == oldRef, newRef);
    }
}

/**
Rotates to the left (or to the right): the child of the other side takes the
place of `nodeRef`, which goes below it.
*/
/// ARENA: `rootRef`, `nodeRef`: entries of the same tree.
void
_HashMapTable::rotate(_HashMapNode *&rootRef, _HashMapNode *nodeRef, BOOLEAN isLeft)
{
    /// ARENA: child that goes up; valid in this function.
    _HashMapNode *childRef = nodeRef->getTree()->getChild(!isLeft);
    /// ARENA: child of `childRef` that changes its parent, or null; valid in this function.
    _HashMapNode *innerRef = childRef->getTree()->getChild(isLeft);
    nodeRef->getTree()->setChild(!isLeft, innerRef);
    if ( innerRef != NULL ) {
        innerRef->getTree()->setParent(nodeRef);
    }
    replaceChild(rootRef, nodeRef->getTree()->getParent(), nodeRef, childRef);
    childRef->getTree()->setChild(isLeft, nodeRef);
    nodeRef->getTree()->setParent(childRef);
}

/**
Restores the colors of the tree after `nodeRef` was added as a leaf.
@return the root
*/
/// ARENA: `rootRef`, `nodeRef`: entries of the same tree. Return: as they.
_HashMapNode *
_HashMapTable::balanceInsertion(_HashMapNode *rootRef, _HashMapNode *nodeRef)
{
    nodeRef->getTree()->setRed(TRUE);
    while ( isRed(nodeRef->getTree()->getParent()) ) {
        /// ARENA: parent of the entry, red; valid in this turn of the loop.
        _HashMapNode *parentRef = nodeRef->getTree()->getParent();
        /// ARENA: parent of `parentRef`, as the root is black; valid in this turn of the loop.
        _HashMapNode *grandRef = parentRef->getTree()->getParent();
        const BOOLEAN isLeft = grandRef->getTree()->getChild(TRUE) == parentRef;
        /// ARENA: brother of `parentRef`, or null; valid in this turn of the loop.
        _HashMapNode *uncleRef = grandRef->getTree()->getChild(!isLeft);
        if ( isRed(uncleRef) ) {
            uncleRef->getTree()->setRed(FALSE);
            parentRef->getTree()->setRed(FALSE);
            grandRef->getTree()->setRed(TRUE);
            nodeRef = grandRef;
            continue;
        }
        if ( parentRef->getTree()->getChild(!isLeft) == nodeRef ) {
            rotate(rootRef, parentRef, isLeft);
            nodeRef = parentRef;
            parentRef = nodeRef->getTree()->getParent();
        }
        parentRef->getTree()->setRed(FALSE);
        grandRef->getTree()->setRed(TRUE);
        rotate(rootRef, grandRef, !isLeft);
    }
    rootRef->getTree()->setRed(FALSE);
    return rootRef;
}

/**
Restores the colors of the tree when the paths through `nodeRef` have a black
entry less.
@return the root
*/
/// ARENA: `rootRef`, `nodeRef`: entries of the same tree. Return: as they.
_HashMapNode *
_HashMapTable::balanceDeletion(_HashMapNode *rootRef, _HashMapNode *nodeRef)
{
    while ( nodeRef != rootRef && !isRed(nodeRef) ) {
        /// ARENA: parent of the entry; valid in this turn of the loop.
        _HashMapNode *parentRef = nodeRef->getTree()->getParent();
        const BOOLEAN isLeft = parentRef->getTree()->getChild(TRUE) == nodeRef;
        /// ARENA: brother of the entry, or null; valid in this turn of the loop.
        _HashMapNode *brotherRef = parentRef->getTree()->getChild(!isLeft);
        if ( isRed(brotherRef) ) {
            brotherRef->getTree()->setRed(FALSE);
            parentRef->getTree()->setRed(TRUE);
            rotate(rootRef, parentRef, isLeft);
            brotherRef = parentRef->getTree()->getChild(!isLeft);
        }
        if ( brotherRef == NULL ) {
            nodeRef = parentRef;
            continue;
        }
        /// ARENA: child of the brother on the side of the entry, or null; valid in this turn.
        _HashMapNode *insideRef = brotherRef->getTree()->getChild(isLeft);
        /// ARENA: the other child of the brother, or null; valid in this turn.
        _HashMapNode *outsideRef = brotherRef->getTree()->getChild(!isLeft);
        if ( !isRed(insideRef) && !isRed(outsideRef) ) {
            brotherRef->getTree()->setRed(TRUE);
            nodeRef = parentRef;
            continue;
        }
        if ( !isRed(outsideRef) ) {
            insideRef->getTree()->setRed(FALSE);
            brotherRef->getTree()->setRed(TRUE);
            rotate(rootRef, brotherRef, !isLeft);
            brotherRef = parentRef->getTree()->getChild(!isLeft);
            outsideRef = brotherRef->getTree()->getChild(!isLeft);
        }
        brotherRef->getTree()->setRed(parentRef->getTree()->isRed());
        parentRef->getTree()->setRed(FALSE);
        if ( outsideRef != NULL ) {
            outsideRef->getTree()->setRed(FALSE);
        }
        rotate(rootRef, parentRef, isLeft);
        nodeRef = rootRef;
    }
    nodeRef->getTree()->setRed(FALSE);
    return rootRef;
}

/**
Makes the root of the tree the first entry of the bucket.
*/
/// ARENA: `bucketRef`, `rootRef`: entries of the same bucket.
void
_HashMapTable::moveRootToFront(_HashMapNode *&bucketRef, _HashMapNode *rootRef)
{
    /// ARENA: first entry of the bucket until now; valid in this function.
    _HashMapNode *firstRef = bucketRef;
    if ( firstRef == rootRef ) {
        return;
    }
    /// ARENA: entry before the root in the list; valid in this function.
    _HashMapNode *previousRef = rootRef->getTree()->getPrevious();
    /// ARENA: entry after the root in the list, or null; valid in this function.
    _HashMapNode *nextRef = rootRef->getNext();
    previousRef->setNext(nextRef);
    if ( nextRef != NULL ) {
        nextRef->getTree()->setPrevious(previousRef);
    }
    firstRef->getTree()->setPrevious(rootRef);
    rootRef->setNext(firstRef);
    rootRef->getTree()->setPrevious(NULL);
    bucketRef = rootRef;
}

/**
Makes the tree of the entries of a bucket, in the order of its list. Without
memory (Turbo C++ 3.0) the bucket stays as a list.
*/
/// ARENA: `bucketRef`: first entry of the bucket.
void
_HashMapTable::treeify(_HashMapNode *&bucketRef)
{
    /// ARENA: root of the tree; valid in this function.
    _HashMapNode *rootRef = NULL;
    /// ARENA: entry before `nodeRef` in the list, or null; valid in this function.
    _HashMapNode *previousRef = NULL;
    /// ARENA: entry of the bucket; valid in this function.
    _HashMapNode *nodeRef = bucketRef;
    while ( nodeRef != NULL ) {
        nodeRef->setTree(new _HashMapTreeLinks());
        if ( nodeRef->getTree() == NULL ) {
            untreeify(bucketRef);
            return;
        }
        nodeRef->getTree()->setPrevious(previousRef);
        previousRef = nodeRef;
        /// ARENA: entry below which the new one goes, or null; valid in this turn of the loop.
        _HashMapNode *parentRef = NULL;
        BOOLEAN isLeft = FALSE;
        /// ARENA: entry of the way down; valid in this turn of the loop.
        _HashMapNode *currentRef = rootRef;
        while ( currentRef != NULL ) {
            parentRef = currentRef;
            isLeft = goesLeft(nodeRef, currentRef);
            currentRef = currentRef->getTree()->getChild(isLeft);
        }
        if ( parentRef == NULL ) {
            rootRef = nodeRef;
        }
        else {
            nodeRef->getTree()->setParent(parentRef);
            parentRef->getTree()->setChild(isLeft, nodeRef);
            rootRef = balanceInsertion(rootRef, nodeRef);
        }
        nodeRef = nodeRef->getNext();
    }
    moveRootToFront(bucketRef, rootRef);
}

/// ARENA: `firstRef`: first entry of a bucket.
void
_HashMapTable::untreeify(_HashMapNode *firstRef)
{
    while ( firstRef != NULL ) {
        firstRef->setTree(NULL);
        firstRef = firstRef->getNext();
    }
}

/**
Adds an entry, whose key is not in the bucket, to a tree. In the list it goes
after its parent.
*/
/// ARENA: `bucketRef`, `newRef`: first entry of the bucket and the new one.
void
_HashMapTable::putInTree(_HashMapNode *&bucketRef, _HashMapNode *newRef)
{
    newRef->setTree(new _HashMapTreeLinks());
    if ( newRef->getTree() == NULL ) {
        // Without memory (Turbo C++ 3.0) the bucket is a list again
        untreeify(bucketRef);
        newRef->setNext(bucketRef->getNext());
        bucketRef->setNext(newRef);
        return;
    }
    /// ARENA: root of the tree; valid in this function.
    _HashMapNode *rootRef = rootOf(bucketRef);
    /// ARENA: entry below which the new one goes; valid in this function.
    _HashMapNode *parentRef = rootRef;
    BOOLEAN isLeft = FALSE;
    /// ARENA: entry of the way down; valid in this function.
    _HashMapNode *currentRef = rootRef;
    while ( currentRef != NULL ) {
        parentRef = currentRef;
        isLeft = goesLeft(newRef, currentRef);
        currentRef = currentRef->getTree()->getChild(isLeft);
    }
    /// ARENA: entry after the parent in the list, or null; valid in this function.
    _HashMapNode *nextRef = parentRef->getNext();
    newRef->setNext(nextRef);
    parentRef->setNext(newRef);
    newRef->getTree()->setParent(parentRef);
    newRef->getTree()->setPrevious(parentRef);
    parentRef->getTree()->setChild(isLeft, newRef);
    if ( nextRef != NULL ) {
        nextRef->getTree()->setPrevious(newRef);
    }
    moveRootToFront(bucketRef, balanceInsertion(rootRef, newRef));
}

/**
Takes an entry out of the tree and of the list of its bucket, which becomes a
plain list when the tree is too small, as Java decides it by its shape. While
the map is traversed (not `isMovable`), it stays a tree and the entries of the
list keep their order.
*/
/// ARENA: `bucketRef`, `nodeRef`: first entry of the bucket and the one that goes out.
void
_HashMapTable::removeFromTree(_HashMapNode *&bucketRef, _HashMapNode *nodeRef, BOOLEAN isMovable)
{
    /// ARENA: root of the tree; valid in this function.
    _HashMapNode *rootRef = rootOf(bucketRef);
    /// ARENA: neighbors of the entry in the list, or null; valid in this function.
    _HashMapNode *nextRef = nodeRef->getNext();
    /// ARENA: as `nextRef`.
    _HashMapNode *previousRef = nodeRef->getTree()->getPrevious();
    if ( previousRef == NULL ) {
        bucketRef = nextRef;
    }
    else {
        previousRef->setNext(nextRef);
    }
    if ( nextRef != NULL ) {
        nextRef->getTree()->setPrevious(previousRef);
    }
    if ( bucketRef == NULL ) {
        return;
    }
    /// ARENA: left child of the root, or null; valid in this function.
    _HashMapNode *rootLeftRef = rootRef->getTree()->getChild(TRUE);
    if ( isMovable && (rootRef->getTree()->getChild(FALSE) == NULL || rootLeftRef == NULL ||
         rootLeftRef->getTree()->getChild(TRUE) == NULL) ) {
        untreeify(bucketRef);
        return;
    }

    /// BORROW: links of the removed entry; valid in this function; never deleted here.
    _HashMapTreeLinks *linksRef = nodeRef->getTree();
    /// ARENA: children of the entry, or null; valid in this function.
    _HashMapNode *leftRef = linksRef->getChild(TRUE);
    /// ARENA: as `leftRef`.
    _HashMapNode *rightRef = linksRef->getChild(FALSE);
    if ( leftRef != NULL && rightRef != NULL ) {
        // Changes places with the next entry of the order of the tree, which
        // has no left child
        /// ARENA: that next entry; valid in this block.
        _HashMapNode *followerRef = rightRef;
        while ( followerRef->getTree()->getChild(TRUE) != NULL ) {
            followerRef = followerRef->getTree()->getChild(TRUE);
        }
        const BOOLEAN followerIsRed = followerRef->getTree()->isRed();
        followerRef->getTree()->setRed(linksRef->isRed());
        linksRef->setRed(followerIsRed);
        /// ARENA: right child of the follower, or null; valid in this block.
        _HashMapNode *followerRightRef = followerRef->getTree()->getChild(FALSE);
        /// ARENA: parent of the follower; valid in this block.
        _HashMapNode *followerParentRef = followerRef->getTree()->getParent();
        replaceChild(rootRef, linksRef->getParent(), nodeRef, followerRef);
        if ( followerRef == rightRef ) {
            followerRef->getTree()->setChild(FALSE, nodeRef);
            linksRef->setParent(followerRef);
        }
        else {
            followerParentRef->getTree()->setChild(TRUE, nodeRef);
            linksRef->setParent(followerParentRef);
            followerRef->getTree()->setChild(FALSE, rightRef);
            rightRef->getTree()->setParent(followerRef);
        }
        followerRef->getTree()->setChild(TRUE, leftRef);
        leftRef->getTree()->setParent(followerRef);
        linksRef->setChild(TRUE, NULL);
        linksRef->setChild(FALSE, followerRightRef);
        if ( followerRightRef != NULL ) {
            followerRightRef->getTree()->setParent(nodeRef);
        }
        leftRef = NULL;
        rightRef = followerRightRef;
    }

    // Now with one child at most, which takes its place
    /// ARENA: that child, or null; valid in this function.
    _HashMapNode *childRef = leftRef != NULL ? leftRef : rightRef;
    if ( childRef != NULL ) {
        replaceChild(rootRef, linksRef->getParent(), nodeRef, childRef);
        if ( linksRef->getParent() == NULL ) {
            childRef->getTree()->setRed(FALSE);
        }
        if ( !linksRef->isRed() ) {
            rootRef = balanceDeletion(rootRef, childRef);
        }
    }
    else {
        // Balanced while the entry still marks the place that is left empty
        if ( !linksRef->isRed() ) {
            rootRef = balanceDeletion(rootRef, nodeRef);
        }
        replaceChild(rootRef, linksRef->getParent(), nodeRef, NULL);
    }
    if ( isMovable ) {
        moveRootToFront(bucketRef, rootRef);
    }
}

const _HashMapNode *
_HashMapTable::firstFrom(long index) const {
    while ( buckets != NULL && index < bucketCount ) {
        if ( buckets[index] != NULL ) {
            return buckets[index];
        }
        index++;
    }
    return NULL;
}

const _HashMapNode *
_HashMapTable::getFollowing(const _HashMapNode *nodeRef) const {
    if ( nodeRef->getNext() != NULL ) {
        return nodeRef->getNext();
    }
    return firstFrom((nodeRef->getHash() & (bucketCount - 1)) + 1);
}
