#include "java/lang/Double.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/ArrayList.txx"
#include "java/util/HashMap.h"
namespace java {

template <class K, class V>
HashMap<K, V>::HashMap():
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    modificationCount(0),
    threshold(0),
    loadFactor(0.75F)
{
}

template <class K, class V>
HashMap<K, V>::HashMap(long initialCapacity):
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    modificationCount(0),
    threshold(0),
    loadFactor(0.75F)
{
    if ( initialCapacity < 0 ) {
        throw IllegalArgumentException(
            String("Illegal initial capacity: ") + String::valueOf(initialCapacity));
    }
    threshold = tableSizeFor(initialCapacity);
}

template <class K, class V>
HashMap<K, V>::HashMap(const HashMap &other):
    Map<K, V>(),
    buckets(nullptr),
    bucketCount(0),
    elementCount(0),
    modificationCount(0),
    threshold(0),
    loadFactor(0.75F)
{
    putAll(other);
}

template <class K, class V>
HashMap<K, V>::~HashMap() {
    clear();
    delete[] buckets;
}

/**
C++ port note: the same map as `new HashMap(other)` in Java.
*/
template <class K, class V>
HashMap<K, V> &
HashMap<K, V>::operator=(const HashMap &other) {
    if ( this == &other ) {
        return *this;
    }
    clear();
    delete[] buckets;
    buckets = nullptr;
    bucketCount = 0;
    threshold = 0;
    putAll(other);
    return *this;
}

/**
The hash of the key, with its high bits also in the low ones, which choose the
bucket.
*/
template <class K, class V>
inline int
HashMap<K, V>::spreadHash(const K &key) {
    const unsigned int hash = static_cast<unsigned int>(Objects::hashCode(key));
    return static_cast<int>(hash ^ (hash >> 16));
}

/**
The smallest power of two that is not less than `capacity`.
*/
template <class K, class V>
long
HashMap<K, V>::tableSizeFor(long capacity) {
    long size = 1;
    while ( size < capacity && size < MAXIMUM_CAPACITY ) {
        size *= 2;
    }
    return size;
}

/**
Adds the entries of `other` to this map, still without a table.
*/
template <class K, class V>
void
HashMap<K, V>::putAll(const HashMap &other) {
    if ( other.elementCount == 0 ) {
        return;
    }
    threshold = tableSizeFor(
        static_cast<long>(static_cast<float>(other.elementCount) / loadFactor + 1.0F));
    for ( long i = 0; i < other.bucketCount; i++ ) {
        /// ARENA: entry of a bucket of the other map, which owns it; valid in this loop.
        const Entry *currentRef = other.buckets[i];
        while ( currentRef != nullptr ) {
            put(currentRef->getKey(), currentRef->getValue());
            currentRef = currentRef->getNext();
        }
    }
}

/**
Makes the first table, or one with twice the buckets. The entries of a bucket
go to the bucket of the same index or to the new one at the old size further
on, in the same order.
*/
template <class K, class V>
void
HashMap<K, V>::resize() {
    const long oldCount = bucketCount;
    if ( oldCount >= MAXIMUM_CAPACITY ) {
        threshold = 0x7FFFFFFFL;
        return;
    }
    long newCount = oldCount * 2;
    if ( oldCount == 0 ) {
        newCount = DEFAULT_INITIAL_CAPACITY;
        if ( threshold > 0 ) {
            newCount = threshold;
        }
    }
    threshold = static_cast<long>(static_cast<float>(newCount) * loadFactor);

    /// OWN: handed to `buckets`.
    Entry **newBuckets = new Entry *[newCount];
    for ( long i = 0; i < newCount; i++ ) {
        newBuckets[i] = nullptr;
    }
    for ( long i = 0; i < oldCount; i++ ) {
        if ( buckets[i] != nullptr ) {
            splitTree(newBuckets, i);
        }
    }
    delete[] buckets;
    buckets = newBuckets;
    bucketCount = newCount;
}

/**
Moves the entries of a bucket, list or tree, to its two buckets of the new
table.
*/
/// BORROW: `newBucketsRef`: new table; valid during the call; never deleted here.
template <class K, class V>
void
HashMap<K, V>::splitTree(Entry **newBucketsRef, long index) {
    const bool wasTree = links(buckets[index]) != nullptr;
    /// ARENA: first and last entries of the two lists; owned by this map.
    Entry *firstRefs[2] = {nullptr, nullptr};
    /// ARENA: as `firstRefs`.
    Entry *lastRefs[2] = {nullptr, nullptr};
    long counts[2] = {0, 0};
    /// ARENA: entry of the bucket; owned by this map.
    Entry *currentRef = buckets[index];
    while ( currentRef != nullptr ) {
        /// ARENA: next entry of the old bucket; owned by this map.
        Entry *nextRef = currentRef->getNext();
        const int side = (static_cast<long>(currentRef->getHash()) & bucketCount) != 0 ? 1 : 0;
        currentRef->setNext(nullptr);
        if ( lastRefs[side] == nullptr ) {
            firstRefs[side] = currentRef;
        }
        else {
            lastRefs[side]->setNext(currentRef);
        }
        if ( wasTree ) {
            links(currentRef)->setPrevious(lastRefs[side]);
        }
        lastRefs[side] = currentRef;
        counts[side]++;
        currentRef = nextRef;
    }
    for ( int side = 0; side < 2; side++ ) {
        /// ARENA: bucket of the new table; valid in this loop.
        Entry *&bucketRef = newBucketsRef[index + side * bucketCount];
        bucketRef = firstRefs[side];
        if ( !wasTree || bucketRef == nullptr ) {
            continue;
        }
        if ( counts[side] <= UNTREEIFY_THRESHOLD ) {
            untreeify(bucketRef);
        }
        else if ( firstRefs[1 - side] != nullptr ) {
            // With all the entries on one side the tree is still right
            treeify(bucketRef);
        }
    }
}

template <class K, class V>
void
HashMap<K, V>::clear() {
    for ( long i = 0; i < bucketCount; i++ ) {
        /// OWN: entry of a bucket of this map; deleted in this loop.
        Entry *current = buckets[i];
        while ( current != nullptr ) {
            /// OWN: next entry of the bucket; deleted in the next turn of the loop.
            Entry *next = current->getNext();
            delete current;
            current = next;
        }
        buckets[i] = nullptr;
    }
    elementCount = 0;
    modificationCount++;
}

template <class K, class V>
long
HashMap<K, V>::size() const {
    return elementCount;
}

template <class K, class V>
bool
HashMap<K, V>::isEmpty() const {
    return elementCount == 0;
}

template <class K, class V>
_HashMapEntry<K, V> *
HashMap<K, V>::findEntry(const K &key) const {
    if ( elementCount == 0 ) {
        return nullptr;
    }
    const int hash = spreadHash(key);
    /// ARENA: entry of a bucket of this map; valid in this function.
    Entry *currentRef = buckets[static_cast<long>(hash) & (bucketCount - 1)];
    if ( currentRef != nullptr && links(currentRef) != nullptr ) {
        return findInTree(rootOf(currentRef), hash, key);
    }
    while ( currentRef != nullptr ) {
        if ( currentRef->getHash() == hash && Objects::equals(currentRef->getKey(), key) ) {
            return currentRef;
        }
        currentRef = currentRef->getNext();
    }
    return nullptr;
}

template <class K, class V>
bool
HashMap<K, V>::containsKey(const K &key) const {
    return findEntry(key) != nullptr;
}

template <class K, class V>
V *
HashMap<K, V>::get(const K &key) {
    /// ARENA: entry of this map; valid in this function.
    Entry *entryRef = findEntry(key);
    return entryRef == nullptr ? nullptr : &entryRef->getValue();
}

template <class K, class V>
const V *
HashMap<K, V>::get(const K &key) const {
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = findEntry(key);
    return entryRef == nullptr ? nullptr : &entryRef->getValue();
}

template <class K, class V>
V
HashMap<K, V>::getOrDefault(const K &key, const V &defaultValue) const {
    /// ARENA: entry of this map; valid in this function.
    const Entry *entryRef = findEntry(key);
    return entryRef == nullptr ? defaultValue : entryRef->getValue();
}

template <class K, class V>
Optional<V>
HashMap<K, V>::put(const K &key, const V &value) {
    if ( buckets == nullptr ) {
        resize();
    }
    const int hash = spreadHash(key);
    /// ARENA: bucket of the key; valid until `resize`.
    Entry *&bucketRef = buckets[static_cast<long>(hash) & (bucketCount - 1)];
    const bool isTree = bucketRef != nullptr && links(bucketRef) != nullptr;
    /// ARENA: entry with the key, or null; valid in this function.
    Entry *foundRef = nullptr;
    /// ARENA: last entry of the bucket, or null; valid in this function.
    Entry *lastRef = nullptr;
    long count = 0;
    if ( isTree ) {
        foundRef = findInTree(rootOf(bucketRef), hash, key);
    }
    else {
        foundRef = bucketRef;
        while ( foundRef != nullptr &&
                !(foundRef->getHash() == hash && Objects::equals(foundRef->getKey(), key)) ) {
            lastRef = foundRef;
            foundRef = foundRef->getNext();
            count++;
        }
    }
    if ( foundRef != nullptr ) {
        Optional<V> previous = Optional<V>::ofNullable(&foundRef->getValue());
        foundRef->setValue(value);
        return previous;
    }

    /// OWN: handed to its bucket in `buckets`; deleted in `HashMap::clear` or `HashMap::remove`.
    Entry *entry = new Entry(hash, key, value);
    if ( isTree ) {
        putInTree(bucketRef, entry);
    }
    else {
        if ( lastRef == nullptr ) {
            bucketRef = entry;
        }
        else {
            lastRef->setNext(entry);
        }
        if ( count >= TREEIFY_THRESHOLD ) {
            if ( bucketCount < MIN_TREEIFY_CAPACITY ) {
                resize();
            }
            else {
                treeify(bucketRef);
            }
        }
    }
    modificationCount++;
    elementCount++;
    if ( elementCount > threshold ) {
        resize();
    }
    return Optional<V>();
}

template <class K, class V>
Optional<V>
HashMap<K, V>::remove(const K &key) {
    /// ARENA: entry of this map, deleted by `removeEntry`; valid in this function until then.
    Entry *entryRef = findEntry(key);
    if ( entryRef == nullptr ) {
        return Optional<V>();
    }
    Optional<V> previous = Optional<V>::ofNullable(&entryRef->getValue());
    removeEntry(entryRef, true);
    return previous;
}

template <class K, class V>
void
HashMap<K, V>::_removeInIteration(const Entry *entryRef) {
    removeEntry(const_cast<Entry *>(entryRef), false);
}

template <class K, class V>
void
HashMap<K, V>::removeEntry(Entry *entry, bool isMovable) {
    /// ARENA: bucket of the key; valid in this function.
    Entry *&bucketRef = buckets[static_cast<long>(entry->getHash()) & (bucketCount - 1)];
    if ( links(entry) != nullptr ) {
        removeFromTree(bucketRef, entry, isMovable);
    }
    else if ( bucketRef == entry ) {
        bucketRef = entry->getNext();
    }
    else {
        /// ARENA: entry before the removed one; valid in this function.
        Entry *previousRef = bucketRef;
        while ( previousRef->getNext() != entry ) {
            previousRef = previousRef->getNext();
        }
        previousRef->setNext(entry->getNext());
    }
    delete entry;
    modificationCount++;
    elementCount--;
}

template <class K, class V>
const _HashMapEntry<K, V> *
HashMap<K, V>::firstEntryFrom(long index) const {
    while ( index < bucketCount && buckets[index] == nullptr ) {
        index++;
    }
    return index < bucketCount ? buckets[index] : nullptr;
}

template <class K, class V>
const _HashMapEntry<K, V> *
HashMap<K, V>::_getFollowing(const _HashMapEntry<K, V> *entryRef) const {
    return entryRef->getNext() != nullptr ? entryRef->getNext() :
        firstEntryFrom((static_cast<long>(entryRef->getHash()) & (bucketCount - 1)) + 1);
}

template <class K, class V>
ArrayList<K>
HashMap<K, V>::keySet() const {
    ArrayList<K> keys(elementCount);
    for ( long i = 0; i < bucketCount; i++ ) {
        /// ARENA: entry of a bucket of this map; valid in this loop.
        for ( const Entry *currentRef = buckets[i]; currentRef != nullptr; currentRef = currentRef->getNext() ) {
            keys.add(currentRef->getKey());
        }
    }
    return keys;
}

template <class K, class V>
ArrayList<V>
HashMap<K, V>::values() const {
    ArrayList<V> list(elementCount);
    for ( long i = 0; i < bucketCount; i++ ) {
        /// ARENA: entry of a bucket of this map; valid in this loop.
        for ( const Entry *currentRef = buckets[i]; currentRef != nullptr; currentRef = currentRef->getNext() ) {
            list.add(currentRef->getValue());
        }
    }
    return list;
}

// Order of two keys with the same hash in a tree: `compareTo` for the classes
// that have it, the one of the numbers, and none (0) for the other ones

template <class K, class V>
template <class T>
auto
HashMap<K, V>::compareKeys(const T &a, const T &b, int) -> decltype(static_cast<int>(a.compareTo(b))) {
    return a.compareTo(b);
}

template <class K, class V>
template <class T>
auto
HashMap<K, V>::compareKeys(const T &a, const T &b, long) -> decltype(static_cast<int>(a % b)) {
    return a < b ? -1 : (b < a ? 1 : 0);
}

template <class K, class V>
int
HashMap<K, V>::compareKeys(const float &a, const float &b, long) {
    return Double::compare(a, b);
}

template <class K, class V>
int
HashMap<K, V>::compareKeys(const double &a, const double &b, long) {
    return Double::compare(a, b);
}

template <class K, class V>
template <class T>
int
HashMap<K, V>::compareKeys(const T &, const T &, ...) {
    return 0;
}

template <class K, class V>
_HashMapEntry<K, V> *
HashMap<K, V>::rootOf(Entry *entryRef) {
    while ( links(entryRef)->getParent() != nullptr ) {
        entryRef = links(entryRef)->getParent();
    }
    return entryRef;
}

/**
@return true if a new entry goes to the left of another one. Equal hashes of
keys without order are told apart by address, as Java does by identity.
*/
template <class K, class V>
bool
HashMap<K, V>::goesLeft(int hash, const K &key, const Entry *newRef, const Entry *entryRef) {
    if ( hash != entryRef->getHash() ) {
        return hash < entryRef->getHash();
    }
    const int order = compareKeys(key, entryRef->getKey(), 0);
    return order != 0 ? order < 0 : reinterpret_cast<uintptr_t>(newRef) <= reinterpret_cast<uintptr_t>(entryRef);
}

template <class K, class V>
_HashMapEntry<K, V> *
HashMap<K, V>::findInTree(Entry *rootRef, int hash, const K &key) {
    /// ARENA: entry of the tree; valid in this function.
    Entry *currentRef = rootRef;
    while ( currentRef != nullptr ) {
        if ( hash != currentRef->getHash() ) {
            currentRef = links(currentRef)->getChild(hash < currentRef->getHash());
            continue;
        }
        if ( Objects::equals(currentRef->getKey(), key) ) {
            return currentRef;
        }
        const int order = compareKeys(key, currentRef->getKey(), 0);
        if ( order != 0 ) {
            currentRef = links(currentRef)->getChild(order < 0);
            continue;
        }
        // Without an order it can be on any side
        /// ARENA: entry found on the right side, or null; valid in this function.
        Entry *foundRef = findInTree(links(currentRef)->getChild(false), hash, key);
        if ( foundRef != nullptr ) {
            return foundRef;
        }
        currentRef = links(currentRef)->getChild(true);
    }
    return nullptr;
}

/**
Puts `newRef`, or nothing when it is null, in the place that `oldRef` has below
`parentRef` (null: at the root).
*/
template <class K, class V>
void
HashMap<K, V>::replaceChild(Entry *&rootRef, Entry *parentRef, Entry *oldRef, Entry *newRef) {
    if ( newRef != nullptr ) {
        links(newRef)->setParent(parentRef);
    }
    if ( parentRef == nullptr ) {
        rootRef = newRef;
    }
    else {
        links(parentRef)->setChild(links(parentRef)->getChild(true) == oldRef, newRef);
    }
}

/**
Rotates to the left (or to the right): the child of the other side takes the
place of `entryRef`, which goes below it.
*/
template <class K, class V>
void
HashMap<K, V>::rotate(Entry *&rootRef, Entry *entryRef, bool isLeft) {
    /// ARENA: child that goes up; valid in this function.
    Entry *childRef = links(entryRef)->getChild(!isLeft);
    /// ARENA: child of `childRef` that changes its parent, or null; valid in this function.
    Entry *innerRef = links(childRef)->getChild(isLeft);
    links(entryRef)->setChild(!isLeft, innerRef);
    if ( innerRef != nullptr ) {
        links(innerRef)->setParent(entryRef);
    }
    replaceChild(rootRef, links(entryRef)->getParent(), entryRef, childRef);
    links(childRef)->setChild(isLeft, entryRef);
    links(entryRef)->setParent(childRef);
}

/**
Restores the colors of the tree after `entryRef` was added as a leaf.
@return the root
*/
template <class K, class V>
_HashMapEntry<K, V> *
HashMap<K, V>::balanceInsertion(Entry *rootRef, Entry *entryRef) {
    links(entryRef)->setRed(true);
    while ( isRed(links(entryRef)->getParent()) ) {
        /// ARENA: parent of the entry, red; valid in this turn of the loop.
        Entry *parentRef = links(entryRef)->getParent();
        /// ARENA: parent of `parentRef`, as the root is black; valid in this turn of the loop.
        Entry *grandRef = links(parentRef)->getParent();
        const bool isLeft = links(grandRef)->getChild(true) == parentRef;
        /// ARENA: brother of `parentRef`, or null; valid in this turn of the loop.
        Entry *uncleRef = links(grandRef)->getChild(!isLeft);
        if ( isRed(uncleRef) ) {
            links(uncleRef)->setRed(false);
            links(parentRef)->setRed(false);
            links(grandRef)->setRed(true);
            entryRef = grandRef;
            continue;
        }
        if ( links(parentRef)->getChild(!isLeft) == entryRef ) {
            rotate(rootRef, parentRef, isLeft);
            entryRef = parentRef;
            parentRef = links(entryRef)->getParent();
        }
        links(parentRef)->setRed(false);
        links(grandRef)->setRed(true);
        rotate(rootRef, grandRef, !isLeft);
    }
    links(rootRef)->setRed(false);
    return rootRef;
}

/**
Restores the colors of the tree when the paths through `entryRef` have a black
entry less.
@return the root
*/
template <class K, class V>
_HashMapEntry<K, V> *
HashMap<K, V>::balanceDeletion(Entry *rootRef, Entry *entryRef) {
    while ( entryRef != rootRef && !isRed(entryRef) ) {
        /// ARENA: parent of the entry; valid in this turn of the loop.
        Entry *parentRef = links(entryRef)->getParent();
        const bool isLeft = links(parentRef)->getChild(true) == entryRef;
        /// ARENA: brother of the entry, or null; valid in this turn of the loop.
        Entry *brotherRef = links(parentRef)->getChild(!isLeft);
        if ( isRed(brotherRef) ) {
            links(brotherRef)->setRed(false);
            links(parentRef)->setRed(true);
            rotate(rootRef, parentRef, isLeft);
            brotherRef = links(parentRef)->getChild(!isLeft);
        }
        if ( brotherRef == nullptr ) {
            entryRef = parentRef;
            continue;
        }
        /// ARENA: child of the brother on the side of the entry, or null; valid in this turn.
        Entry *nearRef = links(brotherRef)->getChild(isLeft);
        /// ARENA: the other child of the brother, or null; valid in this turn.
        Entry *farRef = links(brotherRef)->getChild(!isLeft);
        if ( !isRed(nearRef) && !isRed(farRef) ) {
            links(brotherRef)->setRed(true);
            entryRef = parentRef;
            continue;
        }
        if ( !isRed(farRef) ) {
            links(nearRef)->setRed(false);
            links(brotherRef)->setRed(true);
            rotate(rootRef, brotherRef, !isLeft);
            brotherRef = links(parentRef)->getChild(!isLeft);
            farRef = links(brotherRef)->getChild(!isLeft);
        }
        links(brotherRef)->setRed(links(parentRef)->isRed());
        links(parentRef)->setRed(false);
        if ( farRef != nullptr ) {
            links(farRef)->setRed(false);
        }
        rotate(rootRef, parentRef, isLeft);
        entryRef = rootRef;
    }
    links(entryRef)->setRed(false);
    return rootRef;
}

/**
Makes the root of the tree the first entry of the bucket.
*/
template <class K, class V>
void
HashMap<K, V>::moveRootToFront(Entry *&bucketRef, Entry *rootRef) {
    /// ARENA: first entry of the bucket until now; valid in this function.
    Entry *firstRef = bucketRef;
    if ( firstRef == rootRef ) {
        return;
    }
    /// ARENA: entry before the root in the list; valid in this function.
    Entry *previousRef = links(rootRef)->getPrevious();
    /// ARENA: entry after the root in the list, or null; valid in this function.
    Entry *nextRef = rootRef->getNext();
    previousRef->setNext(nextRef);
    if ( nextRef != nullptr ) {
        links(nextRef)->setPrevious(previousRef);
    }
    links(firstRef)->setPrevious(rootRef);
    rootRef->setNext(firstRef);
    links(rootRef)->setPrevious(nullptr);
    bucketRef = rootRef;
}

/**
Makes the tree of the entries of a bucket, in the order of its list.
*/
template <class K, class V>
void
HashMap<K, V>::treeify(Entry *&bucketRef) {
    /// ARENA: root of the tree; valid in this function.
    Entry *rootRef = nullptr;
    /// ARENA: entry before `entryRef` in the list, or null; valid in this function.
    Entry *previousRef = nullptr;
    /// ARENA: entry of the bucket; valid in this loop.
    for ( Entry *entryRef = bucketRef; entryRef != nullptr; entryRef = entryRef->getNext() ) {
        entryRef->setTree(new Links());
        links(entryRef)->setPrevious(previousRef);
        previousRef = entryRef;
        /// ARENA: entry below which the new one goes, or null; valid in this turn of the loop.
        Entry *parentRef = nullptr;
        bool isLeft = false;
        /// ARENA: entry of the way down; valid in this loop.
        for ( Entry *currentRef = rootRef; currentRef != nullptr;
              currentRef = links(currentRef)->getChild(isLeft) ) {
            parentRef = currentRef;
            isLeft = goesLeft(entryRef->getHash(), entryRef->getKey(), entryRef, currentRef);
        }
        if ( parentRef == nullptr ) {
            rootRef = entryRef;
            continue;
        }
        links(entryRef)->setParent(parentRef);
        links(parentRef)->setChild(isLeft, entryRef);
        rootRef = balanceInsertion(rootRef, entryRef);
    }
    moveRootToFront(bucketRef, rootRef);
}

template <class K, class V>
void
HashMap<K, V>::untreeify(Entry *firstRef) {
    while ( firstRef != nullptr ) {
        firstRef->setTree(nullptr);
        firstRef = firstRef->getNext();
    }
}

/**
Adds an entry, whose key is not in the bucket, to a tree. In the list it goes
after its parent.
*/
template <class K, class V>
void
HashMap<K, V>::putInTree(Entry *&bucketRef, Entry *newRef) {
    newRef->setTree(new Links());
    /// ARENA: root of the tree; valid in this function.
    Entry *rootRef = rootOf(bucketRef);
    /// ARENA: entry below which the new one goes; valid in this function.
    Entry *parentRef = nullptr;
    bool isLeft = false;
    /// ARENA: entry of the way down; valid in this loop.
    for ( Entry *currentRef = rootRef; currentRef != nullptr;
          currentRef = links(currentRef)->getChild(isLeft) ) {
        parentRef = currentRef;
        isLeft = goesLeft(newRef->getHash(), newRef->getKey(), newRef, currentRef);
    }
    /// ARENA: entry after the parent in the list, or null; valid in this function.
    Entry *nextRef = parentRef->getNext();
    newRef->setNext(nextRef);
    parentRef->setNext(newRef);
    links(newRef)->setParent(parentRef);
    links(newRef)->setPrevious(parentRef);
    links(parentRef)->setChild(isLeft, newRef);
    if ( nextRef != nullptr ) {
        links(nextRef)->setPrevious(newRef);
    }
    moveRootToFront(bucketRef, balanceInsertion(rootRef, newRef));
}

/**
Takes an entry out of the tree and of the list of its bucket, which becomes a
plain list when the tree is too small, as Java decides it by its shape. While
the map is traversed (not `isMovable`), it stays a tree and the entries of the
list keep their order.
*/
template <class K, class V>
void
HashMap<K, V>::removeFromTree(Entry *&bucketRef, Entry *entryRef, bool isMovable) {
    /// ARENA: root of the tree; valid in this function.
    Entry *rootRef = rootOf(bucketRef);
    /// ARENA: neighbors of the entry in the list, or null; valid in this function.
    Entry *nextRef = entryRef->getNext();
    /// ARENA: as `nextRef`.
    Entry *previousRef = links(entryRef)->getPrevious();
    if ( previousRef == nullptr ) {
        bucketRef = nextRef;
    }
    else {
        previousRef->setNext(nextRef);
    }
    if ( nextRef != nullptr ) {
        links(nextRef)->setPrevious(previousRef);
    }
    if ( bucketRef == nullptr ) {
        return;
    }
    /// ARENA: left child of the root, or null; valid in this function.
    Entry *rootLeftRef = links(rootRef)->getChild(true);
    if ( isMovable && (links(rootRef)->getChild(false) == nullptr || rootLeftRef == nullptr ||
         links(rootLeftRef)->getChild(true) == nullptr) ) {
        untreeify(bucketRef);
        return;
    }

    /// BORROW: links of the removed entry; valid in this function; never deleted here.
    Links *linksRef = links(entryRef);
    /// ARENA: children of the entry, or null; valid in this function.
    Entry *leftRef = linksRef->getChild(true);
    /// ARENA: as `leftRef`.
    Entry *rightRef = linksRef->getChild(false);
    if ( leftRef != nullptr && rightRef != nullptr ) {
        // Changes places with the next entry of the order of the tree, which
        // has no left child
        /// ARENA: that next entry; valid in this block.
        Entry *followerRef = rightRef;
        while ( links(followerRef)->getChild(true) != nullptr ) {
            followerRef = links(followerRef)->getChild(true);
        }
        const bool followerIsRed = links(followerRef)->isRed();
        links(followerRef)->setRed(linksRef->isRed());
        linksRef->setRed(followerIsRed);
        /// ARENA: right child of the follower, or null; valid in this block.
        Entry *followerRightRef = links(followerRef)->getChild(false);
        /// ARENA: parent of the follower; valid in this block.
        Entry *followerParentRef = links(followerRef)->getParent();
        replaceChild(rootRef, linksRef->getParent(), entryRef, followerRef);
        if ( followerRef == rightRef ) {
            links(followerRef)->setChild(false, entryRef);
            linksRef->setParent(followerRef);
        }
        else {
            links(followerParentRef)->setChild(true, entryRef);
            linksRef->setParent(followerParentRef);
            links(followerRef)->setChild(false, rightRef);
            links(rightRef)->setParent(followerRef);
        }
        links(followerRef)->setChild(true, leftRef);
        links(leftRef)->setParent(followerRef);
        linksRef->setChild(true, nullptr);
        linksRef->setChild(false, followerRightRef);
        if ( followerRightRef != nullptr ) {
            links(followerRightRef)->setParent(entryRef);
        }
        leftRef = nullptr;
        rightRef = followerRightRef;
    }

    // Now with one child at most, which takes its place
    /// ARENA: that child, or null; valid in this function.
    Entry *childRef = leftRef != nullptr ? leftRef : rightRef;
    if ( childRef != nullptr ) {
        replaceChild(rootRef, linksRef->getParent(), entryRef, childRef);
        if ( linksRef->getParent() == nullptr ) {
            links(childRef)->setRed(false);
        }
        if ( !linksRef->isRed() ) {
            rootRef = balanceDeletion(rootRef, childRef);
        }
    }
    else {
        // Balanced while the entry still marks the place that is left empty
        if ( !linksRef->isRed() ) {
            rootRef = balanceDeletion(rootRef, entryRef);
        }
        replaceChild(rootRef, linksRef->getParent(), entryRef, nullptr);
    }
    if ( isMovable ) {
        moveRootToFront(bucketRef, rootRef);
    }
}

}
