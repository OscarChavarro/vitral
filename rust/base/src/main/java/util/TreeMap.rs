use std::fmt;

use crate::java::lang::Comparable;
use crate::java::util::{_Key, _TreeMapEntry, ArrayList, Map, Optional, TreeSet};

/// Emulation of `java.util.TreeMap`: the entries are kept sorted by key, using
/// the natural order of the keys (`compareTo`); `keySet()` and `values()` give them in
/// that order.
///
/// Rust port notes: the entries are in the list itself, and not each one apart.
/// `for (key, value) in &map` gives them in order, without copies. The methods that look
/// for a key of type `String` also take a literal. A map whose values may be null is a
/// `TreeMap<K, Option<T>>`, with `putIfAbsent_Option`.
#[derive(Clone)]
pub struct TreeMap<K, V> {
    entries: ArrayList<_TreeMapEntry<K, V>>,
}

impl<K, V> TreeMap<K, V> {
    pub fn new() -> TreeMap<K, V> {
        TreeMap {
            entries: ArrayList::new(),
        }
    }

    pub fn clear(&mut self) {
        self.entries.clear();
    }

    pub fn size(&self) -> i64 {
        self.entries.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.entries.size() == 0
    }

    /// As Java `TreeMap.values`: the values in the order of their keys.
    /// Deviation: a copy of the values (Java gives a view of the map).
    pub fn values(&self) -> ArrayList<V>
    where
        V: Clone,
    {
        self.iter().map(|(_, value)| value.clone()).collect()
    }

    pub fn iter(&self) -> _TreeMapEntries<'_, K, V> {
        self.entries.iter().map(_TreeMapEntry::_asPair)
    }

    pub fn iter_mut(&mut self) -> _TreeMapEntries_mut<'_, K, V> {
        self.entries.iter_mut().map(_TreeMapEntry::_asPair_mut)
    }
}

impl<K: Comparable, V> TreeMap<K, V> {
    /// The index of the first entry whose key is not less than `key`.
    fn lowerBound(&self, key: &K) -> i64 {
        let mut low = 0;
        let mut high = self.entries.size();
        while low < high {
            let middle = low + (high - low) / 2;
            if self.entries[middle].getKey().compareTo(key) < 0 {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        low
    }

    /// The index of the entry with the key, or the one where it goes as an error.
    fn search(&self, key: &K) -> Result<i64, i64> {
        let index = self.lowerBound(key);
        if index < self.entries.size() && key.compareTo(self.entries[index].getKey()) >= 0 {
            return Ok(index);
        }
        Err(index)
    }

    /// Adds an entry at the index that `search` gave.
    fn addEntry(&mut self, index: i64, key: K, value: V) {
        self.entries
            .add_long(index, _TreeMapEntry::new(key, value))
            .expect("The index is in the list");
    }

    pub fn containsKey<Q: _Key<K> + ?Sized>(&self, key: &Q) -> bool {
        key._withKey(|key| self.search(key)).is_ok()
    }

    /// The value of the key, or `None` when the key is not present.
    pub fn get<Q: _Key<K> + ?Sized>(&self, key: &Q) -> Option<&V> {
        let index = key._withKey(|key| self.search(key)).ok()?;
        Some(self.entries[index].getValue())
    }

    pub fn get_mut<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Option<&mut V> {
        let index = key._withKey(|key| self.search(key)).ok()?;
        Some(self.entries[index].getValue_mut())
    }

    pub fn getOrDefault<'a, Q: _Key<K> + ?Sized>(&'a self, key: &Q, defaultValue: &'a V) -> &'a V {
        self.get(key).unwrap_or(defaultValue)
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn put(&mut self, key: K, value: V) -> Optional<V> {
        match self.search(&key) {
            Ok(index) => Optional::of(self.entries[index].setValue(value)),
            Err(index) => {
                self.addEntry(index, key, value);
                Optional::empty()
            }
        }
    }

    /// As Java `TreeMap.putIfAbsent`: when the key is not present, puts the given
    /// value. Gives the value that the key had, or `None` when the given value was
    /// put.
    pub fn putIfAbsent(&mut self, key: K, value: V) -> Option<&mut V> {
        match self.search(&key) {
            Ok(index) => Some(self.entries[index].getValue_mut()),
            Err(index) => {
                self.addEntry(index, key, value);
                None
            }
        }
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn remove<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Optional<V> {
        let index = key._withKey(|key| self.search(key));
        let entry = index.ok().and_then(|index| self.entries.remove(index).ok());
        Optional::ofNullable(entry.map(|entry| entry._intoPair().1))
    }

    /// As Java `TreeMap.keySet`: the keys in ascending order. Deviation: a copy
    /// of the keys (Java gives a view of the map).
    pub fn keySet(&self) -> TreeSet<K>
    where
        K: Clone,
    {
        self.iter().map(|(key, _)| key.clone()).collect()
    }
}

impl<K: Comparable, T> TreeMap<K, Option<T>> {
    /// As `putIfAbsent`, that also replaces a value that is null.
    pub fn putIfAbsent_Option(&mut self, key: K, value: Option<T>) -> Option<&mut T> {
        match self.search(&key) {
            Ok(index) => {
                let entry = &mut self.entries[index];
                if entry.getValue().is_none() {
                    entry.setValue(value);
                    return None;
                }
                entry.getValue_mut().as_mut()
            }
            Err(index) => {
                self.addEntry(index, key, value);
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
        self.entries.into_iter().map(_TreeMapEntry::_intoPair)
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
pub type _TreeMapEntries<'a, K, V> =
    std::iter::Map<std::slice::Iter<'a, _TreeMapEntry<K, V>>, fn(&'a _TreeMapEntry<K, V>) -> (&'a K, &'a V)>;

/// As `_TreeMapEntries`, with values that can be changed.
pub type _TreeMapEntries_mut<'a, K, V> =
    std::iter::Map<std::slice::IterMut<'a, _TreeMapEntry<K, V>>, fn(&'a mut _TreeMapEntry<K, V>) -> (&'a K, &'a mut V)>;
