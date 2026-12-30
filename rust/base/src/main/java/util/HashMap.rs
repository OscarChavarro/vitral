use std::fmt;

use crate::java::lang::{IllegalArgumentException, Object};
use crate::java::util::{
    _EntryArena, _EntryIndex, _HashMapEntry, _HashMapTreeLinks, _Key, ArrayList, Map, Objects, Optional,
};

const DEFAULT_INITIAL_CAPACITY: i64 = 16;
const MAXIMUM_CAPACITY: i64 = 1 << 30;
// Entries of a bucket that turn it into a tree, and back into a list
const TREEIFY_THRESHOLD: i64 = 8;
const UNTREEIFY_THRESHOLD: i64 = 6;
// A smaller table is doubled instead of getting a tree
const MIN_TREEIFY_CAPACITY: i64 = 64;

/// Emulation of `java.util.HashMap` that follows the table of JDK 17: buckets
/// chosen by `Objects::hashCode` of the key (the class of a key must have
/// `equals` and `hashCode`), a power of two of them, doubled when the map is
/// filled over its load factor, and buckets with many entries turned into
/// red-black trees. So `keySet` and `values` give the order of a Java program
/// when the hash of the keys does not come from their address.
///
/// Rust port notes: the entries are in an arena, linked by their index. `iter` and
/// `for (key, value) in &map` give them in the order of `keySet`, without copies. The
/// methods that look for a key of type `String` also take a literal. The map can
/// not change while it is traversed, so it does not count its modifications.
pub struct HashMap<K, V> {
    entries: _EntryArena<_HashMapEntry<K, V>>,
    /// First entry of each bucket; without buckets until the first `put`.
    buckets: Vec<Option<_EntryIndex>>,
    elementCount: i64,
    /// Size that doubles the table; the first capacity while there is no table.
    threshold: i64,
    loadFactor: f32,
}

/// The hash of the key, with its high bits also in the low ones, which choose the
/// bucket.
fn spreadHash<K: Object>(key: &K) -> i32 {
    let hash = Objects::hashCode(key) as u32;
    (hash ^ (hash >> 16)) as i32
}

/// The smallest power of two that is not less than `capacity`.
fn tableSizeFor(capacity: i64) -> i64 {
    let mut size = 1;
    while size < capacity && size < MAXIMUM_CAPACITY {
        size *= 2;
    }
    size
}

/// Order of two keys with the same hash in a tree, or 0 for the classes without
/// one.
fn compareKeys<K: Object>(a: &K, b: &K) -> i32 {
    a._compareKeys(b).unwrap_or(0)
}

impl<K, V> HashMap<K, V> {
    pub const fn new() -> HashMap<K, V> {
        HashMap {
            entries: _EntryArena::new(),
            buckets: Vec::new(),
            elementCount: 0,
            threshold: 0,
            loadFactor: 0.75,
        }
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<HashMap<K, V>, IllegalArgumentException> {
        if initialCapacity < 0 {
            return Err(IllegalArgumentException::new(format!(
                "Illegal initial capacity: {initialCapacity}"
            )));
        }
        Ok(HashMap::_ofCapacity(initialCapacity))
    }

    /// As `new_long`, for a capacity that is not negative.
    pub fn _ofCapacity(initialCapacity: i64) -> HashMap<K, V> {
        let mut map = HashMap::new();
        map.threshold = tableSizeFor(initialCapacity);
        map
    }

    fn bucketCount(&self) -> i64 {
        self.buckets.len() as i64
    }

    /// Index of the bucket of a hash.
    fn bucketOf(&self, hash: i32) -> usize {
        (i64::from(hash) & (self.bucketCount() - 1)) as usize
    }

    /// First entry of the buckets from the given one on.
    fn firstEntryFrom(&self, index: usize) -> Option<_EntryIndex> {
        self.buckets.get(index..)?.iter().find_map(|&firstRef| firstRef)
    }

    /// As Java, the table keeps its capacity.
    pub fn clear(&mut self) {
        self.entries.clear();
        self.buckets.fill(None);
        self.elementCount = 0;
    }

    pub fn size(&self) -> i64 {
        self.elementCount
    }

    pub fn isEmpty(&self) -> bool {
        self.elementCount == 0
    }

    /// A copy of the keys, in the iteration order of Java's `keySet`.
    pub fn keySet(&self) -> ArrayList<K>
    where
        K: Clone,
    {
        self.iter().map(|(key, _)| key.clone()).collect()
    }

    /// A copy of the values, in the iteration order of Java's `values`.
    pub fn values(&self) -> ArrayList<V>
    where
        V: Clone,
    {
        self.iter().map(|(_, value)| value.clone()).collect()
    }

    pub fn iter(&self) -> _HashMapEntries<'_, K, V> {
        _HashMapEntries {
            mapRef: self,
            followingRef: self._getFirst(),
            remaining: self.elementCount as usize,
        }
    }

    pub fn iter_mut(&mut self) -> _HashMapEntries_mut<'_, K, V> {
        let order = self.order();
        self.entries.getAll_mut(&order).map(_HashMapEntry::_asPair_mut)
    }

    /// The entries in the order of iteration.
    fn order(&self) -> Vec<_EntryIndex> {
        std::iter::successors(self._getFirst(), |&entryRef| self._getFollowing(entryRef)).collect()
    }

    /// First entry of the order of iteration.
    pub fn _getFirst(&self) -> Option<_EntryIndex> {
        self.firstEntryFrom(0)
    }

    /// The entry after `entryRef` in the order of iteration.
    pub fn _getFollowing(&self, entryRef: _EntryIndex) -> Option<_EntryIndex> {
        let entry = &self.entries[entryRef];
        entry
            .getNext()
            .or_else(|| self.firstEntryFrom(self.bucketOf(entry.getHash()) + 1))
    }

    pub fn _getEntry(&self, entryRef: _EntryIndex) -> &_HashMapEntry<K, V> {
        &self.entries[entryRef]
    }

    /// Takes an entry of this map out of it: its key and its value. While the map is
    /// traversed, `isMovable` is false, so the other entries keep their order.
    pub fn _removeEntry(&mut self, entryRef: _EntryIndex, isMovable: bool) -> (K, V) {
        let entry = &self.entries[entryRef];
        let nextRef = entry.getNext();
        let isTree = entry.getTree().is_some();
        let bucket = self.bucketOf(entry.getHash());
        let mut currentRef = self.buckets[bucket];
        if let Some(firstRef) = currentRef.filter(|_| isTree) {
            self.buckets[bucket] = self.removeFromTree(firstRef, entryRef, isMovable);
        } else if currentRef == Some(entryRef) {
            self.buckets[bucket] = nextRef;
        } else {
            while let Some(previousRef) = currentRef {
                let previous = &mut self.entries[previousRef];
                currentRef = previous.getNext();
                if currentRef == Some(entryRef) {
                    previous.setNext(nextRef);
                    break;
                }
            }
        }
        self.elementCount -= 1;
        self.entries.remove(entryRef)._intoPair()
    }

    // Links of an entry of a tree

    fn links(&self, entryRef: _EntryIndex) -> &_HashMapTreeLinks {
        self.entries[entryRef].getTree().expect("The bucket is a tree")
    }

    fn links_mut(&mut self, entryRef: _EntryIndex) -> &mut _HashMapTreeLinks {
        self.entries[entryRef].getTree_mut().expect("The bucket is a tree")
    }

    fn isTree(&self, firstRef: Option<_EntryIndex>) -> bool {
        firstRef.is_some_and(|entryRef| self.entries[entryRef].getTree().is_some())
    }

    fn isRed(&self, entryRef: Option<_EntryIndex>) -> bool {
        entryRef.is_some_and(|entryRef| self.links(entryRef).isRed())
    }

    fn rootOf(&self, mut entryRef: _EntryIndex) -> _EntryIndex {
        while let Some(parentRef) = self.links(entryRef).getParent() {
            entryRef = parentRef;
        }
        entryRef
    }

    /// Puts `newRef`, or nothing, in the place that `oldRef` has below `parentRef`
    /// (`None`: at the root).
    fn replaceChild(
        &mut self,
        rootRef: &mut _EntryIndex,
        parentRef: Option<_EntryIndex>,
        oldRef: _EntryIndex,
        newRef: Option<_EntryIndex>,
    ) {
        if let Some(newRef) = newRef {
            self.links_mut(newRef).setParent(parentRef);
        }
        match parentRef {
            None => *rootRef = newRef.unwrap_or(*rootRef),
            Some(parentRef) => {
                let links = self.links_mut(parentRef);
                links.setChild(links.getChild(true) == Some(oldRef), newRef);
            }
        }
    }

    /// Rotates to the left (or to the right): the child of the other side takes the
    /// place of `entryRef`, which goes below it.
    fn rotate(&mut self, rootRef: &mut _EntryIndex, entryRef: _EntryIndex, isLeft: bool) {
        let childRef = self.childOf(entryRef, !isLeft);
        let innerRef = self.links(childRef).getChild(isLeft);
        self.links_mut(entryRef).setChild(!isLeft, innerRef);
        if let Some(innerRef) = innerRef {
            self.links_mut(innerRef).setParent(Some(entryRef));
        }
        let parentRef = self.links(entryRef).getParent();
        self.replaceChild(rootRef, parentRef, entryRef, Some(childRef));
        self.links_mut(childRef).setChild(isLeft, Some(entryRef));
        self.links_mut(entryRef).setParent(Some(childRef));
    }

    /// A child that exists by the rules of the colors.
    fn childOf(&self, entryRef: _EntryIndex, isLeft: bool) -> _EntryIndex {
        self.links(entryRef)
            .getChild(isLeft)
            .expect("The rotated entry has a child")
    }

    /// Restores the colors of the tree after `entryRef` was added as a leaf, and
    /// gives its root.
    fn balanceInsertion(&mut self, mut rootRef: _EntryIndex, mut entryRef: _EntryIndex) -> _EntryIndex {
        self.links_mut(entryRef).setRed(true);
        while let Some(mut parentRef) = self.links(entryRef).getParent().filter(|&up| self.isRed(Some(up))) {
            // The root is black, so a red entry has a parent
            let Some(grandRef) = self.links(parentRef).getParent() else {
                break;
            };
            let isLeft = self.links(grandRef).getChild(true) == Some(parentRef);
            let uncleRef = self.links(grandRef).getChild(!isLeft);
            if let Some(uncleRef) = uncleRef.filter(|&uncle| self.isRed(Some(uncle))) {
                self.links_mut(uncleRef).setRed(false);
                self.links_mut(parentRef).setRed(false);
                self.links_mut(grandRef).setRed(true);
                entryRef = grandRef;
                continue;
            }
            if self.links(parentRef).getChild(!isLeft) == Some(entryRef) {
                self.rotate(&mut rootRef, parentRef, isLeft);
                // The entry is now the parent of the one that was its parent
                std::mem::swap(&mut entryRef, &mut parentRef);
            }
            self.links_mut(parentRef).setRed(false);
            self.links_mut(grandRef).setRed(true);
            self.rotate(&mut rootRef, grandRef, !isLeft);
        }
        self.links_mut(rootRef).setRed(false);
        rootRef
    }

    /// Restores the colors of the tree when the paths through `entryRef` have a black
    /// entry less, and gives its root.
    fn balanceDeletion(&mut self, mut rootRef: _EntryIndex, mut entryRef: _EntryIndex) -> _EntryIndex {
        while entryRef != rootRef && !self.isRed(Some(entryRef)) {
            // Only the root has no parent
            let Some(parentRef) = self.links(entryRef).getParent() else {
                break;
            };
            let isLeft = self.links(parentRef).getChild(true) == Some(entryRef);
            let mut brotherRef = self.links(parentRef).getChild(!isLeft);
            if let Some(redRef) = brotherRef.filter(|&brother| self.isRed(Some(brother))) {
                self.links_mut(redRef).setRed(false);
                self.links_mut(parentRef).setRed(true);
                self.rotate(&mut rootRef, parentRef, isLeft);
                brotherRef = self.links(parentRef).getChild(!isLeft);
            }
            let Some(mut brotherRef) = brotherRef else {
                entryRef = parentRef;
                continue;
            };
            let nearRef = self.links(brotherRef).getChild(isLeft);
            let mut farRef = self.links(brotherRef).getChild(!isLeft);
            if !self.isRed(nearRef) && !self.isRed(farRef) {
                self.links_mut(brotherRef).setRed(true);
                entryRef = parentRef;
                continue;
            }
            if let Some(nearRef) = nearRef.filter(|_| !self.isRed(farRef)) {
                self.links_mut(nearRef).setRed(false);
                self.links_mut(brotherRef).setRed(true);
                self.rotate(&mut rootRef, brotherRef, !isLeft);
                brotherRef = self.childOf(parentRef, !isLeft);
                farRef = self.links(brotherRef).getChild(!isLeft);
            }
            let parentIsRed = self.links(parentRef).isRed();
            self.links_mut(brotherRef).setRed(parentIsRed);
            self.links_mut(parentRef).setRed(false);
            if let Some(farRef) = farRef {
                self.links_mut(farRef).setRed(false);
            }
            self.rotate(&mut rootRef, parentRef, isLeft);
            entryRef = rootRef;
        }
        self.links_mut(entryRef).setRed(false);
        rootRef
    }

    /// Makes the root of the tree the first entry of the bucket, and gives it.
    /// `firstRef`: first entry of the bucket until now.
    fn moveRootToFront(&mut self, firstRef: _EntryIndex, rootRef: _EntryIndex) -> _EntryIndex {
        if firstRef == rootRef {
            return rootRef;
        }
        let previousRef = self.links(rootRef).getPrevious();
        let nextRef = self.entries[rootRef].getNext();
        if let Some(previousRef) = previousRef {
            self.entries[previousRef].setNext(nextRef);
        }
        if let Some(nextRef) = nextRef {
            self.links_mut(nextRef).setPrevious(previousRef);
        }
        self.links_mut(firstRef).setPrevious(Some(rootRef));
        self.entries[rootRef].setNext(Some(firstRef));
        self.links_mut(rootRef).setPrevious(None);
        rootRef
    }

    fn untreeify(&mut self, firstRef: _EntryIndex) {
        let mut currentRef = Some(firstRef);
        while let Some(entryRef) = currentRef {
            let entry = &mut self.entries[entryRef];
            entry.setTree(None);
            currentRef = entry.getNext();
        }
    }

    /// Takes an entry out of the tree and of the list of its bucket, which becomes a
    /// plain list when the tree is too small, as Java decides it by its shape. Gives
    /// the first entry of the bucket; `firstRef` is the one until now. While the map is
    /// traversed (not `isMovable`), it stays a tree and the entries of the list keep their
    /// order.
    fn removeFromTree(
        &mut self,
        mut firstRef: _EntryIndex,
        entryRef: _EntryIndex,
        isMovable: bool,
    ) -> Option<_EntryIndex> {
        let mut rootRef = self.rootOf(firstRef);
        let nextRef = self.entries[entryRef].getNext();
        let previousRef = self.links(entryRef).getPrevious();
        match previousRef {
            None => firstRef = nextRef?,
            Some(previousRef) => self.entries[previousRef].setNext(nextRef),
        }
        if let Some(nextRef) = nextRef {
            self.links_mut(nextRef).setPrevious(previousRef);
        }
        let rootLeftRef = self.links(rootRef).getChild(true);
        if isMovable
            && (self.links(rootRef).getChild(false).is_none()
                || rootLeftRef.is_none_or(|rootLeftRef| self.links(rootLeftRef).getChild(true).is_none()))
        {
            self.untreeify(firstRef);
            return Some(firstRef);
        }

        let leftRef = self.links(entryRef).getChild(true);
        let rightRef = self.links(entryRef).getChild(false);
        let mut childRef = leftRef.or(rightRef);
        if let (Some(leftRef), Some(rightRef)) = (leftRef, rightRef) {
            childRef = self.exchangeWithFollower(&mut rootRef, entryRef, leftRef, rightRef);
        }

        // Now with one child at most, which takes its place
        let parentRef = self.links(entryRef).getParent();
        let isRed = self.links(entryRef).isRed();
        if let Some(childRef) = childRef {
            self.replaceChild(&mut rootRef, parentRef, entryRef, Some(childRef));
            if parentRef.is_none() {
                self.links_mut(childRef).setRed(false);
            }
            if !isRed {
                rootRef = self.balanceDeletion(rootRef, childRef);
            }
        } else {
            // Balanced while the entry still marks the place that is left empty
            if !isRed {
                rootRef = self.balanceDeletion(rootRef, entryRef);
            }
            let parentRef = self.links(entryRef).getParent();
            self.replaceChild(&mut rootRef, parentRef, entryRef, None);
        }
        Some(if isMovable {
            self.moveRootToFront(firstRef, rootRef)
        } else {
            firstRef
        })
    }

    /// An entry with two children changes places with the next one of the order of the
    /// tree, which has no left child. Gives the only child that the entry has then.
    fn exchangeWithFollower(
        &mut self,
        rootRef: &mut _EntryIndex,
        entryRef: _EntryIndex,
        leftRef: _EntryIndex,
        rightRef: _EntryIndex,
    ) -> Option<_EntryIndex> {
        let mut followerRef = rightRef;
        while let Some(childRef) = self.links(followerRef).getChild(true) {
            followerRef = childRef;
        }
        let followerIsRed = self.links(followerRef).isRed();
        let entryIsRed = self.links(entryRef).isRed();
        self.links_mut(followerRef).setRed(entryIsRed);
        self.links_mut(entryRef).setRed(followerIsRed);
        let followerRightRef = self.links(followerRef).getChild(false);
        let followerParentRef = self.links(followerRef).getParent();
        let parentRef = self.links(entryRef).getParent();
        self.replaceChild(rootRef, parentRef, entryRef, Some(followerRef));
        match followerParentRef.filter(|_| followerRef != rightRef) {
            None => {
                self.links_mut(followerRef).setChild(false, Some(entryRef));
                self.links_mut(entryRef).setParent(Some(followerRef));
            }
            Some(followerParentRef) => {
                self.links_mut(followerParentRef).setChild(true, Some(entryRef));
                self.links_mut(entryRef).setParent(Some(followerParentRef));
                self.links_mut(followerRef).setChild(false, Some(rightRef));
                self.links_mut(rightRef).setParent(Some(followerRef));
            }
        }
        self.links_mut(followerRef).setChild(true, Some(leftRef));
        self.links_mut(leftRef).setParent(Some(followerRef));
        self.links_mut(entryRef).setChild(true, None);
        self.links_mut(entryRef).setChild(false, followerRightRef);
        if let Some(followerRightRef) = followerRightRef {
            self.links_mut(followerRightRef).setParent(Some(entryRef));
        }
        followerRightRef
    }
}

impl<K: Object, V> HashMap<K, V> {
    /// Adds the entries of `other` to this map, still without a table.
    fn putAll(&mut self, other: &HashMap<K, V>)
    where
        K: Clone,
        V: Clone,
    {
        if other.elementCount == 0 {
            return;
        }
        self.threshold = tableSizeFor((other.elementCount as f32 / self.loadFactor + 1.0) as i64);
        for (key, value) in other {
            self.put(key.clone(), value.clone());
        }
    }

    /// Makes the first table, or one with twice the buckets. The entries of a bucket
    /// go to the bucket of the same index or to the new one at the old size further
    /// on, in the same order.
    fn resize(&mut self) {
        let oldCount = self.bucketCount();
        if oldCount >= MAXIMUM_CAPACITY {
            self.threshold = 0x7FFF_FFFF;
            return;
        }
        let mut newCount = oldCount * 2;
        if oldCount == 0 {
            newCount = DEFAULT_INITIAL_CAPACITY;
            if self.threshold > 0 {
                newCount = self.threshold;
            }
        }
        self.threshold = (newCount as f32 * self.loadFactor) as i64;

        let mut newBuckets = vec![None; newCount as usize];
        for i in 0..self.buckets.len() {
            if let Some(firstRef) = self.buckets[i] {
                self.splitTree(&mut newBuckets, i, firstRef);
            }
        }
        self.buckets = newBuckets;
    }

    /// Moves the entries of a bucket, list or tree, to its two buckets of the new
    /// table. `firstRef`: first entry of the bucket.
    fn splitTree(&mut self, newBuckets: &mut [Option<_EntryIndex>], index: usize, firstRef: _EntryIndex) {
        let wasTree = self.isTree(Some(firstRef));
        // First and last entries of the two lists
        let mut firstRefs = [None, None];
        let mut lastRefs: [Option<_EntryIndex>; 2] = [None, None];
        let mut counts: [i64; 2] = [0, 0];
        let mut currentRef = Some(firstRef);
        while let Some(entryRef) = currentRef {
            let entry = &mut self.entries[entryRef];
            currentRef = entry.getNext();
            let side = usize::from((i64::from(entry.getHash()) & self.buckets.len() as i64) != 0);
            entry.setNext(None);
            match lastRefs[side] {
                None => firstRefs[side] = Some(entryRef),
                Some(lastRef) => self.entries[lastRef].setNext(Some(entryRef)),
            }
            if wasTree {
                self.links_mut(entryRef).setPrevious(lastRefs[side]);
            }
            lastRefs[side] = Some(entryRef);
            counts[side] += 1;
        }
        for side in 0..2 {
            let bucket = &mut newBuckets[index + side * self.buckets.len()];
            *bucket = firstRefs[side];
            let Some(firstRef) = firstRefs[side].filter(|_| wasTree) else {
                continue;
            };
            if counts[side] <= UNTREEIFY_THRESHOLD {
                self.untreeify(firstRef);
            } else if firstRefs[1 - side].is_some() {
                // With all the entries on one side the tree is still right
                *bucket = Some(self.treeify(firstRef));
            }
        }
    }

    fn findEntry(&self, key: &K) -> Option<_EntryIndex> {
        if self.elementCount == 0 {
            return None;
        }
        let hash = spreadHash(key);
        let mut currentRef = self.buckets[self.bucketOf(hash)];
        if let Some(firstRef) = currentRef.filter(|_| self.isTree(currentRef)) {
            return self.findInTree(Some(self.rootOf(firstRef)), hash, key);
        }
        while let Some(entryRef) = currentRef {
            let entry = &self.entries[entryRef];
            if entry.getHash() == hash && Objects::equals(entry.getKey(), key) {
                return Some(entryRef);
            }
            currentRef = entry.getNext();
        }
        None
    }

    pub fn containsKey<Q: _Key<K> + ?Sized>(&self, key: &Q) -> bool {
        key._withKey(|key| self.findEntry(key)).is_some()
    }

    pub fn get<Q: _Key<K> + ?Sized>(&self, key: &Q) -> Option<&V> {
        let entryRef = key._withKey(|key| self.findEntry(key))?;
        Some(self.entries[entryRef].getValue())
    }

    pub fn get_mut<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Option<&mut V> {
        let entryRef = key._withKey(|key| self.findEntry(key))?;
        Some(self.entries[entryRef].getValue_mut())
    }

    pub fn getOrDefault<'a, Q: _Key<K> + ?Sized>(&'a self, key: &Q, defaultValue: &'a V) -> &'a V {
        self.get(key).unwrap_or(defaultValue)
    }

    /// The previous value of the key, empty when it had none (Java: null). A key that is
    /// present is not replaced by the given one.
    pub fn put(&mut self, key: K, value: V) -> Optional<V> {
        if self.buckets.is_empty() {
            self.resize();
        }
        let hash = spreadHash(&key);
        let bucket = self.bucketOf(hash);
        let firstRef = self.buckets[bucket];
        let treeRef = firstRef.filter(|_| self.isTree(firstRef));
        let mut foundRef = firstRef;
        let mut lastRef = None;
        let mut count = 0;
        if let Some(treeRef) = treeRef {
            foundRef = self.findInTree(Some(self.rootOf(treeRef)), hash, &key);
        } else {
            while let Some(entryRef) = foundRef {
                let entry = &self.entries[entryRef];
                if entry.getHash() == hash && Objects::equals(entry.getKey(), &key) {
                    break;
                }
                lastRef = foundRef;
                foundRef = entry.getNext();
                count += 1;
            }
        }
        if let Some(foundRef) = foundRef {
            return Optional::of(self.entries[foundRef].setValue(value));
        }

        let entryRef = self.entries.add(_HashMapEntry::new(hash, key, value));
        if let Some(treeRef) = treeRef {
            self.buckets[bucket] = Some(self.putInTree(treeRef, entryRef));
        } else {
            match lastRef {
                None => self.buckets[bucket] = Some(entryRef),
                Some(lastRef) => self.entries[lastRef].setNext(Some(entryRef)),
            }
            if count >= TREEIFY_THRESHOLD {
                if self.bucketCount() < MIN_TREEIFY_CAPACITY {
                    self.resize();
                } else if let Some(firstRef) = firstRef {
                    self.buckets[bucket] = Some(self.treeify(firstRef));
                }
            }
        }
        self.elementCount += 1;
        if self.elementCount > self.threshold {
            self.resize();
        }
        Optional::empty()
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn remove<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Optional<V> {
        let foundRef = key._withKey(|key| self.findEntry(key));
        Optional::ofNullable(foundRef.map(|entryRef| self._removeEntry(entryRef, true).1))
    }

    /// True if a new entry goes to the left of another one. Equal hashes of
    /// keys without order are told apart by their place, as Java does by identity.
    fn goesLeft(&self, newRef: _EntryIndex, entryRef: _EntryIndex) -> bool {
        let new = &self.entries[newRef];
        let entry = &self.entries[entryRef];
        if new.getHash() != entry.getHash() {
            return new.getHash() < entry.getHash();
        }
        let order = compareKeys(new.getKey(), entry.getKey());
        if order != 0 { order < 0 } else { newRef <= entryRef }
    }

    fn findInTree(&self, rootRef: Option<_EntryIndex>, hash: i32, key: &K) -> Option<_EntryIndex> {
        let mut currentRef = rootRef;
        while let Some(entryRef) = currentRef {
            let entry = &self.entries[entryRef];
            if hash != entry.getHash() {
                currentRef = self.links(entryRef).getChild(hash < entry.getHash());
                continue;
            }
            if Objects::equals(entry.getKey(), key) {
                return currentRef;
            }
            let order = compareKeys(key, entry.getKey());
            if order != 0 {
                currentRef = self.links(entryRef).getChild(order < 0);
                continue;
            }
            // Without an order it can be on any side
            let foundRef = self.findInTree(self.links(entryRef).getChild(false), hash, key);
            if foundRef.is_some() {
                return foundRef;
            }
            currentRef = self.links(entryRef).getChild(true);
        }
        None
    }

    /// Adds an entry as a leaf of a tree, still without balance. Gives its parent.
    fn addLeaf(&mut self, rootRef: _EntryIndex, newRef: _EntryIndex) -> _EntryIndex {
        let mut parentRef = rootRef;
        let mut isLeft = self.goesLeft(newRef, parentRef);
        while let Some(currentRef) = self.links(parentRef).getChild(isLeft) {
            parentRef = currentRef;
            isLeft = self.goesLeft(newRef, parentRef);
        }
        self.links_mut(newRef).setParent(Some(parentRef));
        self.links_mut(parentRef).setChild(isLeft, Some(newRef));
        parentRef
    }

    /// Makes the tree of the entries of a bucket, in the order of its list, from its
    /// first entry on. Gives the one that is the first then.
    fn treeify(&mut self, firstRef: _EntryIndex) -> _EntryIndex {
        self.entries[firstRef].setTree(Some(_HashMapTreeLinks::new()));
        let mut rootRef = firstRef;
        let mut previousRef = firstRef;
        while let Some(entryRef) = self.entries[previousRef].getNext() {
            self.entries[entryRef].setTree(Some(_HashMapTreeLinks::new()));
            self.links_mut(entryRef).setPrevious(Some(previousRef));
            previousRef = entryRef;
            self.addLeaf(rootRef, entryRef);
            rootRef = self.balanceInsertion(rootRef, entryRef);
        }
        self.moveRootToFront(firstRef, rootRef)
    }

    /// Adds an entry, whose key is not in the bucket, to a tree. In the list it goes
    /// after its parent. Gives the first entry of the bucket; `firstRef` is the one
    /// until now.
    fn putInTree(&mut self, firstRef: _EntryIndex, newRef: _EntryIndex) -> _EntryIndex {
        self.entries[newRef].setTree(Some(_HashMapTreeLinks::new()));
        let rootRef = self.rootOf(firstRef);
        let parentRef = self.addLeaf(rootRef, newRef);
        let nextRef = self.entries[parentRef].getNext();
        self.entries[newRef].setNext(nextRef);
        self.entries[parentRef].setNext(Some(newRef));
        self.links_mut(newRef).setPrevious(Some(parentRef));
        if let Some(nextRef) = nextRef {
            self.links_mut(nextRef).setPrevious(Some(newRef));
        }
        let rootRef = self.balanceInsertion(rootRef, newRef);
        self.moveRootToFront(firstRef, rootRef)
    }
}

impl<K: Object, V> Map<K, V> for HashMap<K, V> {
    fn size(&self) -> i64 {
        HashMap::size(self)
    }

    fn isEmpty(&self) -> bool {
        HashMap::isEmpty(self)
    }

    fn containsKey(&self, key: &K) -> bool {
        HashMap::containsKey(self, key)
    }

    fn get(&self, key: &K) -> Option<&V> {
        HashMap::get(self, key)
    }

    fn get_mut(&mut self, key: &K) -> Option<&mut V> {
        HashMap::get_mut(self, key)
    }

    fn put(&mut self, key: K, value: V) -> Optional<V> {
        HashMap::put(self, key, value)
    }

    fn remove(&mut self, key: &K) -> Optional<V> {
        HashMap::remove(self, key)
    }

    fn clear(&mut self) {
        HashMap::clear(self);
    }
}

impl<K, V> Default for HashMap<K, V> {
    fn default() -> Self {
        HashMap::new()
    }
}

/// The same map as `new HashMap(other)` in Java.
impl<K: Object + Clone, V: Clone> Clone for HashMap<K, V> {
    fn clone(&self) -> Self {
        let mut map = HashMap::new();
        map.putAll(self);
        map
    }
}

impl<K: fmt::Debug, V: fmt::Debug> fmt::Debug for HashMap<K, V> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_map().entries(self).finish()
    }
}

impl<K: Object, V> FromIterator<(K, V)> for HashMap<K, V> {
    fn from_iter<I: IntoIterator<Item = (K, V)>>(pairs: I) -> Self {
        let mut map = HashMap::new();
        for (key, value) in pairs {
            map.put(key, value);
        }
        map
    }
}

impl<K, V> IntoIterator for HashMap<K, V> {
    type Item = (K, V);
    type IntoIter = std::vec::IntoIter<(K, V)>;

    fn into_iter(mut self) -> Self::IntoIter {
        let order = self.order();
        let pairs: Vec<(K, V)> = order
            .into_iter()
            .map(|entryRef| self.entries.remove(entryRef)._intoPair())
            .collect();
        pairs.into_iter()
    }
}

impl<'a, K, V> IntoIterator for &'a HashMap<K, V> {
    type Item = (&'a K, &'a V);
    type IntoIter = _HashMapEntries<'a, K, V>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

impl<'a, K, V> IntoIterator for &'a mut HashMap<K, V> {
    type Item = (&'a K, &'a mut V);
    type IntoIter = _HashMapEntries_mut<'a, K, V>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter_mut()
    }
}

/// The keys and values of a `HashMap`, for the loops of Rust.
pub struct _HashMapEntries<'a, K, V> {
    mapRef: &'a HashMap<K, V>,
    followingRef: Option<_EntryIndex>,
    remaining: usize,
}

impl<'a, K, V> Iterator for _HashMapEntries<'a, K, V> {
    type Item = (&'a K, &'a V);

    fn next(&mut self) -> Option<Self::Item> {
        let currentRef = self.followingRef?;
        self.followingRef = self.mapRef._getFollowing(currentRef);
        self.remaining -= 1;
        let entry = self.mapRef._getEntry(currentRef);
        Some((entry.getKey(), entry.getValue()))
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.remaining, Some(self.remaining))
    }
}

impl<K, V> ExactSizeIterator for _HashMapEntries<'_, K, V> {}

impl<K, V> Clone for _HashMapEntries<'_, K, V> {
    fn clone(&self) -> Self {
        _HashMapEntries {
            mapRef: self.mapRef,
            followingRef: self.followingRef,
            remaining: self.remaining,
        }
    }
}

/// As `_HashMapEntries`, with values that can be changed.
pub type _HashMapEntries_mut<'a, K, V> = std::iter::Map<
    std::vec::IntoIter<&'a mut _HashMapEntry<K, V>>,
    fn(&'a mut _HashMapEntry<K, V>) -> (&'a K, &'a mut V),
>;
