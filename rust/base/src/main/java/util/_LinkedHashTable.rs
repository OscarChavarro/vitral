use crate::java::lang::{IllegalArgumentException, Object};
use crate::java::util::{_EntryArena, _EntryIndex, _LinkedHashMapEntry, Objects};

const MINIMUM_BUCKETS: i64 = 16;
const MAXIMUM_CAPACITY: i64 = 1 << 30;

/// The table of `LinkedHashMap` and `LinkedHashSet` (internal to them): buckets
/// as in Java `HashMap` (a power of two of them, doubled when the map is filled
/// over its load factor, 0.75), and the entries linked in the order of
/// insertion, which is the one of their iteration. So the order inside of a
/// bucket is not seen, and a new entry goes at its start.
///
/// A table that never had keys has no memory. Deviation: a bucket with many entries
/// is not turned into a tree.
pub struct _LinkedHashTable<K, V> {
    entries: _EntryArena<_LinkedHashMapEntry<K, V>>,
    /// First entry of each bucket; without buckets until the first key.
    buckets: Vec<Option<_EntryIndex>>,
    bucketCount: i64,
    elementCount: i64,
    /// First entry in the order of insertion.
    firstRef: Option<_EntryIndex>,
    /// Last entry in the order of insertion.
    lastRef: Option<_EntryIndex>,
}

fn spreadHash<K: Object>(key: &K) -> i32 {
    let hash = Objects::hashCode(key) as u32;
    (hash ^ (hash >> 16)) as i32
}

fn tableSizeFor(capacity: i64) -> Result<i64, IllegalArgumentException> {
    if capacity < 0 {
        return Err(IllegalArgumentException::new(format!(
            "Illegal initial capacity: {capacity}"
        )));
    }
    let mut size = 1;
    while size < capacity && size < MAXIMUM_CAPACITY {
        size *= 2;
    }
    Ok(size)
}

impl<K, V> _LinkedHashTable<K, V> {
    pub const fn new() -> _LinkedHashTable<K, V> {
        _LinkedHashTable::withBuckets(MINIMUM_BUCKETS)
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<_LinkedHashTable<K, V>, IllegalArgumentException> {
        Ok(_LinkedHashTable::withBuckets(tableSizeFor(initialCapacity)?))
    }

    const fn withBuckets(bucketCount: i64) -> _LinkedHashTable<K, V> {
        _LinkedHashTable {
            entries: _EntryArena::new(),
            buckets: Vec::new(),
            bucketCount,
            elementCount: 0,
            firstRef: None,
            lastRef: None,
        }
    }

    /// Index of the bucket of a hash.
    fn bucketOf(&self, hash: i32) -> usize {
        (i64::from(hash) & (self.bucketCount - 1)) as usize
    }

    fn rehash(&mut self) {
        self.bucketCount *= 2;
        self.buckets = vec![None; self.bucketCount as usize];
        let mut currentRef = self.firstRef;
        while let Some(entryRef) = currentRef {
            self.addToBucket(entryRef);
            currentRef = self.entries[entryRef]._getAfter();
        }
    }

    /// The entry goes at the start of its bucket.
    fn addToBucket(&mut self, entryRef: _EntryIndex) {
        let bucket = self.bucketOf(self.entries[entryRef]._getHash());
        self.entries[entryRef]._setNext(self.buckets[bucket]);
        self.buckets[bucket] = Some(entryRef);
    }

    pub fn size(&self) -> i64 {
        self.elementCount
    }

    /// First entry in the order of insertion.
    pub fn getFirst(&self) -> Option<_EntryIndex> {
        self.firstRef
    }

    pub fn getEntry(&self, entryRef: _EntryIndex) -> &_LinkedHashMapEntry<K, V> {
        &self.entries[entryRef]
    }

    pub fn getEntry_mut(&mut self, entryRef: _EntryIndex) -> &mut _LinkedHashMapEntry<K, V> {
        &mut self.entries[entryRef]
    }

    /// All the entries, in the order of insertion.
    pub fn getEntries_mut(&mut self) -> std::vec::IntoIter<&mut _LinkedHashMapEntry<K, V>> {
        let order = self.order();
        self.entries.getAll_mut(&order)
    }

    fn order(&self) -> Vec<_EntryIndex> {
        std::iter::successors(self.firstRef, |&entryRef| self.entries[entryRef]._getAfter()).collect()
    }

    /// The keys and the values, in the order of insertion.
    pub fn intoPairs(mut self) -> std::vec::IntoIter<(K, V)> {
        let order = self.order();
        let pairs: Vec<(K, V)> = order
            .into_iter()
            .map(|entryRef| self.entries.remove(entryRef)._intoPair())
            .collect();
        pairs.into_iter()
    }

    /// Takes an entry of this table out of it: its key and its value.
    pub fn removeEntry(&mut self, entryRef: _EntryIndex) -> (K, V) {
        let entry = &self.entries[entryRef];
        let nextRef = entry._getNext();
        let beforeRef = entry._getBefore();
        let afterRef = entry._getAfter();
        let bucket = self.bucketOf(entry._getHash());
        let mut currentRef = self.buckets[bucket];
        if currentRef == Some(entryRef) {
            self.buckets[bucket] = nextRef;
        } else {
            while let Some(previousRef) = currentRef {
                let previous = &mut self.entries[previousRef];
                currentRef = previous._getNext();
                if currentRef == Some(entryRef) {
                    previous._setNext(nextRef);
                    break;
                }
            }
        }
        match beforeRef {
            None => self.firstRef = afterRef,
            Some(beforeRef) => self.entries[beforeRef]._setAfter(afterRef),
        }
        match afterRef {
            None => self.lastRef = beforeRef,
            Some(afterRef) => self.entries[afterRef]._setBefore(beforeRef),
        }
        self.elementCount -= 1;
        self.entries.remove(entryRef)._intoPair()
    }

    /// As Java, the table keeps its capacity.
    pub fn clear(&mut self) {
        if self.elementCount == 0 {
            return;
        }
        self.entries.clear();
        self.buckets.fill(None);
        self.firstRef = None;
        self.lastRef = None;
        self.elementCount = 0;
    }
}

impl<K: Object, V> _LinkedHashTable<K, V> {
    fn findWithHash(&self, key: &K, hash: i32) -> Option<_EntryIndex> {
        let mut currentRef = self.buckets[self.bucketOf(hash)];
        while let Some(entryRef) = currentRef {
            let entry = &self.entries[entryRef];
            if entry._getHash() == hash && Objects::equals(entry.getKey(), key) {
                return currentRef;
            }
            currentRef = entry._getNext();
        }
        None
    }

    /// The entry with the key.
    pub fn find(&self, key: &K) -> Option<_EntryIndex> {
        if self.elementCount == 0 {
            return None;
        }
        self.findWithHash(key, spreadHash(key))
    }

    /// The entry of the key, which is added with the value when it is not in the
    /// table. If it was, `value` is given back.
    pub fn findOrAdd(&mut self, key: K, value: V) -> (_EntryIndex, Option<V>) {
        let hash = spreadHash(&key);
        if self.elementCount != 0
            && let Some(foundRef) = self.findWithHash(&key, hash)
        {
            return (foundRef, Some(value));
        }
        if self.buckets.is_empty() {
            self.buckets = vec![None; self.bucketCount as usize];
        }
        let entryRef = self.entries.add(_LinkedHashMapEntry::new(key, value, hash));
        self.entries[entryRef]._setBefore(self.lastRef);
        match self.lastRef {
            None => self.firstRef = Some(entryRef),
            Some(lastRef) => self.entries[lastRef]._setAfter(Some(entryRef)),
        }
        self.lastRef = Some(entryRef);
        self.addToBucket(entryRef);
        self.elementCount += 1;
        if self.elementCount > self.bucketCount - self.bucketCount / 4 && self.bucketCount < MAXIMUM_CAPACITY {
            self.rehash();
        }
        (entryRef, None)
    }
}

impl<K, V> Default for _LinkedHashTable<K, V> {
    fn default() -> Self {
        _LinkedHashTable::new()
    }
}

impl<K: Object + Clone, V: Clone> Clone for _LinkedHashTable<K, V> {
    fn clone(&self) -> Self {
        let mut table = _LinkedHashTable::withBuckets(self.bucketCount);
        let mut currentRef = self.firstRef;
        while let Some(entryRef) = currentRef {
            let entry = &self.entries[entryRef];
            table.findOrAdd(entry.getKey().clone(), entry.getValue().clone());
            currentRef = entry._getAfter();
        }
        table
    }
}
