use std::fmt;

use crate::java::lang::Comparable;
use crate::java::util::{_EntryIndex, _Key, _RedBlackTree, _TreeMapEntry, ArrayList, Map, Optional, TreeSet};

/// Emulation of `java.util.TreeMap`: a red-black tree whose entries are sorted by key,
/// using the natural order of the keys (`compareTo`); `keySet()` and `values()` give them
/// in that order.
///
/// Rust port notes: `for (key, value) in &map` gives the entries in order, without
/// copies. The methods that look for a key of type `String` also take a literal. A map
/// whose values may be null is a `TreeMap<K, Option<T>>`, with `putIfAbsent_Option`.
pub struct TreeMap<K, V> {
    tree: _RedBlackTree<K, V>,
}

/// The empty place where a key goes: the entry above it, and its side.
type Place = (Option<_EntryIndex>, bool);

impl<K, V> TreeMap<K, V> {
    pub const fn new() -> TreeMap<K, V> {
        TreeMap {
            tree: _RedBlackTree::new(),
        }
    }

    pub fn clear(&mut self) {
        self.tree.clear();
    }

    pub fn size(&self) -> i64 {
        self.tree.getElementCount()
    }

    pub fn isEmpty(&self) -> bool {
        self.tree.getElementCount() == 0
    }

    /// As Java `TreeMap.values`: the values in the order of their keys.
    /// Deviation: a copy of the values (Java gives a view of the map).
    pub fn values(&self) -> ArrayList<V>
    where
        V: Clone,
    {
        self.iter().map(|(_, value)| value.clone()).collect()
    }

    /// As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    /// of the keys (Java gives a view of the map).
    pub fn keySet(&self) -> TreeSet<K>
    where
        K: Clone,
    {
        let mut keys = TreeSet::new();
        for (key, _) in self {
            keys._addLast(key.clone());
        }
        keys
    }

    pub fn iter(&self) -> _TreeMapEntries<'_, K, V> {
        _TreeMapEntries {
            treeRef: &self.tree,
            followingRef: self.tree.getFirst(),
            remaining: self.tree.getElementCount() as usize,
        }
    }

    pub fn iter_mut(&mut self) -> _TreeMapEntries_mut<'_, K, V> {
        self.tree.getAll_mut().map(_TreeMapEntry::_asPair_mut)
    }

    /// The tree (internal to `TreeSet`).
    pub fn _getTree(&self) -> &_RedBlackTree<K, V> {
        &self.tree
    }

    /// Adds a key that is greater than all the other ones, without comparing it
    /// (internal to `TreeSet`).
    pub fn _addLast(&mut self, key: K, value: V) {
        self.tree
            .add(_TreeMapEntry::new(key, value), self.tree.getLast(), false);
    }
}

impl<K: Comparable, V> TreeMap<K, V> {
    /// The entry with the key, or the place where it goes as an error.
    fn search(&self, key: &K) -> Result<_EntryIndex, Place> {
        // The first entry whose key is not less than `key`
        let mut candidateRef = None;
        let mut place = (None, false);
        let mut currentRef = self.tree.getRoot();
        while let Some(entryRef) = currentRef {
            let entry = self.tree.getEntry(entryRef);
            let isLeft = entry.getKey().compareTo(key) >= 0;
            if isLeft {
                candidateRef = currentRef;
            }
            place = (currentRef, isLeft);
            currentRef = entry.getNode().getChild(isLeft);
        }
        candidateRef
            .filter(|&entryRef| key.compareTo(self.tree.getEntry(entryRef).getKey()) >= 0)
            .ok_or(place)
    }

    /// Adds an entry in the place that `search` gave.
    fn addEntry(&mut self, (parentRef, isLeft): Place, key: K, value: V) {
        self.tree.add(_TreeMapEntry::new(key, value), parentRef, isLeft);
    }

    pub fn containsKey<Q: _Key<K> + ?Sized>(&self, key: &Q) -> bool {
        key._withKey(|key| self.search(key)).is_ok()
    }

    /// The value of the key, or `None` when the key is not present.
    pub fn get<Q: _Key<K> + ?Sized>(&self, key: &Q) -> Option<&V> {
        let entryRef = key._withKey(|key| self.search(key)).ok()?;
        Some(self.tree.getEntry(entryRef).getValue())
    }

    pub fn get_mut<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Option<&mut V> {
        let entryRef = key._withKey(|key| self.search(key)).ok()?;
        Some(self.tree.getEntry_mut(entryRef).getValue_mut())
    }

    pub fn getOrDefault<'a, Q: _Key<K> + ?Sized>(&'a self, key: &Q, defaultValue: &'a V) -> &'a V {
        self.get(key).unwrap_or(defaultValue)
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn put(&mut self, key: K, value: V) -> Optional<V> {
        match self.search(&key) {
            Ok(entryRef) => Optional::of(self.tree.getEntry_mut(entryRef).setValue(value)),
            Err(place) => {
                self.addEntry(place, key, value);
                Optional::empty()
            }
        }
    }

    /// As Java `TreeMap.putIfAbsent`: when the key is not present, puts the given
    /// value. Gives the value that the key had, or `None` when the given value was
    /// put.
    pub fn putIfAbsent(&mut self, key: K, value: V) -> Option<&mut V> {
        match self.search(&key) {
            Ok(entryRef) => Some(self.tree.getEntry_mut(entryRef).getValue_mut()),
            Err(place) => {
                self.addEntry(place, key, value);
                None
            }
        }
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn remove<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Optional<V> {
        match key._withKey(|key| self.search(key)) {
            Ok(entryRef) => Optional::of(self.tree.remove(entryRef)._intoPair().1),
            Err(_) => Optional::empty(),
        }
    }
}

impl<K: Comparable, T> TreeMap<K, Option<T>> {
    /// As `putIfAbsent`, that also replaces a value that is null.
    pub fn putIfAbsent_Option(&mut self, key: K, value: Option<T>) -> Option<&mut T> {
        match self.search(&key) {
            Ok(entryRef) => {
                let entry = self.tree.getEntry_mut(entryRef);
                if entry.getValue().is_none() {
                    entry.setValue(value);
                    return None;
                }
                entry.getValue_mut().as_mut()
            }
            Err(place) => {
                self.addEntry(place, key, value);
                None
            }
        }
    }
}

impl<K: Comparable, V> Map<K, V> for TreeMap<K, V> {
    fn size(&self) -> i64 {
        TreeMap::size(self)
    }

    fn isEmpty(&self) -> bool {
        TreeMap::isEmpty(self)
    }

    fn containsKey(&self, key: &K) -> bool {
        TreeMap::containsKey(self, key)
    }

    fn get(&self, key: &K) -> Option<&V> {
        TreeMap::get(self, key)
    }

    fn get_mut(&mut self, key: &K) -> Option<&mut V> {
        TreeMap::get_mut(self, key)
    }

    fn put(&mut self, key: K, value: V) -> Optional<V> {
        TreeMap::put(self, key, value)
    }

    fn remove(&mut self, key: &K) -> Optional<V> {
        TreeMap::remove(self, key)
    }

    fn clear(&mut self) {
        TreeMap::clear(self);
    }
}

impl<K, V> Default for TreeMap<K, V> {
    fn default() -> Self {
        TreeMap::new()
    }
}

impl<K: Clone, V: Clone> Clone for TreeMap<K, V> {
    fn clone(&self) -> Self {
        let mut map = TreeMap::new();
        for (key, value) in self {
            map._addLast(key.clone(), value.clone());
        }
        map
    }
}

impl<K: fmt::Debug, V: fmt::Debug> fmt::Debug for TreeMap<K, V> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_map().entries(self).finish()
    }
}

impl<K: Comparable, V> FromIterator<(K, V)> for TreeMap<K, V> {
    fn from_iter<I: IntoIterator<Item = (K, V)>>(pairs: I) -> Self {
        let mut map = TreeMap::new();
        for (key, value) in pairs {
            map.put(key, value);
        }
        map
    }
}

impl<K, V> IntoIterator for TreeMap<K, V> {
    type Item = (K, V);
    type IntoIter = std::iter::Map<std::vec::IntoIter<_TreeMapEntry<K, V>>, fn(_TreeMapEntry<K, V>) -> (K, V)>;

    fn into_iter(self) -> Self::IntoIter {
        self.tree.intoEntries().into_iter().map(_TreeMapEntry::_intoPair)
    }
}

impl<'a, K, V> IntoIterator for &'a TreeMap<K, V> {
    type Item = (&'a K, &'a V);
    type IntoIter = _TreeMapEntries<'a, K, V>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

impl<'a, K, V> IntoIterator for &'a mut TreeMap<K, V> {
    type Item = (&'a K, &'a mut V);
    type IntoIter = _TreeMapEntries_mut<'a, K, V>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter_mut()
    }
}

/// The keys and values of a `TreeMap`, for the loops of Rust.
pub struct _TreeMapEntries<'a, K, V> {
    treeRef: &'a _RedBlackTree<K, V>,
    followingRef: Option<_EntryIndex>,
    remaining: usize,
}

impl<'a, K, V> Iterator for _TreeMapEntries<'a, K, V> {
    type Item = (&'a K, &'a V);

    fn next(&mut self) -> Option<Self::Item> {
        let currentRef = self.followingRef?;
        self.followingRef = self.treeRef.getFollowing(currentRef);
        self.remaining -= 1;
        let entry = self.treeRef.getEntry(currentRef);
        Some((entry.getKey(), entry.getValue()))
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.remaining, Some(self.remaining))
    }
}

impl<K, V> ExactSizeIterator for _TreeMapEntries<'_, K, V> {}

impl<K, V> Clone for _TreeMapEntries<'_, K, V> {
    fn clone(&self) -> Self {
        _TreeMapEntries {
            treeRef: self.treeRef,
            followingRef: self.followingRef,
            remaining: self.remaining,
        }
    }
}

/// As `_TreeMapEntries`, with values that can be changed.
pub type _TreeMapEntries_mut<'a, K, V> = std::iter::Map<
    std::vec::IntoIter<&'a mut _TreeMapEntry<K, V>>,
    fn(&'a mut _TreeMapEntry<K, V>) -> (&'a K, &'a mut V),
>;
