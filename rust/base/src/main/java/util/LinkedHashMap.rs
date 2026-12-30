use std::fmt;

use crate::java::lang::{IllegalArgumentException, Object};
use crate::java::util::{
    _Key, _LinkedHashElements, _LinkedHashElements_mut, _LinkedHashEntryOf, _LinkedHashKeyOf, _LinkedHashMapEntry,
    _LinkedHashPairOf, _LinkedHashTable, _LinkedHashValueOf, _LinkedHashView, _LinkedHashView_mut, Map, Objects,
    Optional,
};

/// Emulation of `java.util.LinkedHashMap`: a hash table whose entries are given
/// in the order in which their keys were first inserted; putting a key that is
/// present does not change its place. The class of a key must have `equals` and
/// `hashCode`, as in `HashMap`. The order of access of Java (`removeEldestEntry`) is
/// not here.
///
/// Rust port notes: `for (key, value) in &map` is a loop over the entries. A map
/// whose values may be null is a `LinkedHashMap<K, Option<T>>`, with
/// `putIfAbsent_Option` and `computeIfAbsent_Option`. The iterators of `entrySet_mut`,
/// `keySet_mut` and `values_mut` can remove entries. The map can not change while it
/// is traversed nor inside of the function of `computeIfAbsent`, so there is no
/// `ConcurrentModificationException`.
pub struct LinkedHashMap<K, V> {
    table: _LinkedHashTable<K, V>,
}

impl<K, V> LinkedHashMap<K, V> {
    pub const fn new() -> LinkedHashMap<K, V> {
        LinkedHashMap {
            table: _LinkedHashTable::new(),
        }
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<LinkedHashMap<K, V>, IllegalArgumentException> {
        Ok(LinkedHashMap {
            table: _LinkedHashTable::new_long(initialCapacity)?,
        })
    }

    /// As Java, the table keeps its capacity.
    pub fn clear(&mut self) {
        self.table.clear();
    }

    pub fn size(&self) -> i64 {
        self.table.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.table.size() == 0
    }

    /// The entries, in the order of insertion: a view of the map, as in Java.
    pub fn entrySet(&self) -> _LinkedHashView<'_, K, V, _LinkedHashEntryOf> {
        _LinkedHashView::new(&self.table)
    }

    pub fn entrySet_mut(&mut self) -> _LinkedHashView_mut<'_, K, V, _LinkedHashEntryOf> {
        _LinkedHashView_mut::new(&mut self.table)
    }

    /// The keys, in the order of insertion: a view of the map, as in Java.
    pub fn keySet(&self) -> _LinkedHashView<'_, K, V, _LinkedHashKeyOf> {
        _LinkedHashView::new(&self.table)
    }

    pub fn keySet_mut(&mut self) -> _LinkedHashView_mut<'_, K, V, _LinkedHashKeyOf> {
        _LinkedHashView_mut::new(&mut self.table)
    }

    /// The values, in the order of insertion of their keys: a view of the map, as in
    /// Java.
    pub fn values(&self) -> _LinkedHashView<'_, K, V, _LinkedHashValueOf> {
        _LinkedHashView::new(&self.table)
    }

    pub fn values_mut(&mut self) -> _LinkedHashView_mut<'_, K, V, _LinkedHashValueOf> {
        _LinkedHashView_mut::new(&mut self.table)
    }

    pub fn iter(&self) -> _LinkedHashElements<'_, K, V, _LinkedHashPairOf> {
        _LinkedHashElements::new(&self.table)
    }

    pub fn iter_mut(&mut self) -> _LinkedHashElements_mut<'_, K, V, _LinkedHashPairOf> {
        _LinkedHashView_mut::<K, V, _LinkedHashPairOf>::new(&mut self.table).into_iter()
    }
}

impl<K: Object, V> LinkedHashMap<K, V> {
    pub fn containsKey<Q: _Key<K> + ?Sized>(&self, key: &Q) -> bool {
        key._withKey(|key| self.table.find(key)).is_some()
    }

    pub fn get<Q: _Key<K> + ?Sized>(&self, key: &Q) -> Option<&V> {
        let entryRef = key._withKey(|key| self.table.find(key))?;
        Some(self.table.getEntry(entryRef).getValue())
    }

    pub fn get_mut<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Option<&mut V> {
        let entryRef = key._withKey(|key| self.table.find(key))?;
        Some(self.table.getEntry_mut(entryRef).getValue_mut())
    }

    pub fn getOrDefault<'a, Q: _Key<K> + ?Sized>(&'a self, key: &Q, defaultValue: &'a V) -> &'a V {
        self.get(key).unwrap_or(defaultValue)
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn put(&mut self, key: K, value: V) -> Optional<V> {
        let (entryRef, returned) = self.table.findOrAdd(key, value);
        Optional::ofNullable(returned.map(|value| self.table.getEntry_mut(entryRef).setValue(value)))
    }

    /// Puts the value only when the key is not present. Gives the value that the key
    /// has and keeps, or `None` when the given one was put (Java: the previous value,
    /// or null).
    pub fn putIfAbsent(&mut self, key: K, value: V) -> Option<&mut V> {
        let (entryRef, returned) = self.table.findOrAdd(key, value);
        returned?;
        Some(self.table.getEntry_mut(entryRef).getValue_mut())
    }

    /// The value of the key. When it is not present, it is put with the value that
    /// `mappingFunction` gives for it.
    pub fn computeIfAbsent(&mut self, key: K, mappingFunction: impl FnOnce(&K) -> V) -> &mut V {
        let entryRef = match self.table.find(&key) {
            Some(entryRef) => entryRef,
            None => {
                let value = mappingFunction(&key);
                self.table.findOrAdd(key, value).0
            }
        };
        self.table.getEntry_mut(entryRef).getValue_mut()
    }

    pub fn putAll(&mut self, other: &LinkedHashMap<K, V>)
    where
        K: Clone,
        V: Clone,
    {
        for (key, value) in other {
            self.put(key.clone(), value.clone());
        }
    }

    /// The previous value of the key, empty when it had none (Java: null).
    pub fn remove<Q: _Key<K> + ?Sized>(&mut self, key: &Q) -> Optional<V> {
        let foundRef = key._withKey(|key| self.table.find(key));
        Optional::ofNullable(foundRef.map(|entryRef| self.table.removeEntry(entryRef).1))
    }
}

impl<K: Object, T> LinkedHashMap<K, Option<T>> {
    /// As `putIfAbsent`, that also replaces a value that is null.
    pub fn putIfAbsent_Option(&mut self, key: K, value: Option<T>) -> Option<&mut T> {
        let (entryRef, returned) = self.table.findOrAdd(key, value);
        let value = returned?;
        let entry = self.table.getEntry_mut(entryRef);
        if entry.getValue().is_none() {
            entry.setValue(value);
            return None;
        }
        entry.getValue_mut().as_mut()
    }

    /// As `computeIfAbsent`, that also replaces a value that is null. When the
    /// function gives null, nothing is put.
    pub fn computeIfAbsent_Option(&mut self, key: K, mappingFunction: impl FnOnce(&K) -> Option<T>) -> Option<&mut T> {
        let foundRef = self.table.find(&key);
        if let Some(entryRef) = foundRef.filter(|&entryRef| self.table.getEntry(entryRef).getValue().is_some()) {
            return self.table.getEntry_mut(entryRef).getValue_mut().as_mut();
        }
        let value = Some(mappingFunction(&key)?);
        let entryRef = match foundRef {
            None => self.table.findOrAdd(key, value).0,
            Some(entryRef) => {
                self.table.getEntry_mut(entryRef).setValue(value);
                entryRef
            }
        };
        self.table.getEntry_mut(entryRef).getValue_mut().as_mut()
    }
}

impl<K: Object, V: Object> Object for LinkedHashMap<K, V> {
    /// As Java `Map.equals`: the same keys, with equal values, in any order.
    fn equals(&self, other: &Self) -> bool {
        self.size() == other.size()
            && self.iter().all(|(key, value)| {
                other
                    .get(key)
                    .is_some_and(|otherValue| Objects::equals(value, otherValue))
            })
    }

    /// As Java `Map.hashCode`: the sum of the ones of the entries.
    fn hashCode(&self) -> i32 {
        self.entrySet()
            .iter()
            .fold(0, |hash: i32, entry| hash.wrapping_add(entry.hashCode()))
    }
}

impl<K: Object, V> Map<K, V> for LinkedHashMap<K, V> {
    fn size(&self) -> i64 {
        LinkedHashMap::size(self)
    }

    fn isEmpty(&self) -> bool {
        LinkedHashMap::isEmpty(self)
    }

    fn containsKey(&self, key: &K) -> bool {
        LinkedHashMap::containsKey(self, key)
    }

    fn get(&self, key: &K) -> Option<&V> {
        LinkedHashMap::get(self, key)
    }

    fn get_mut(&mut self, key: &K) -> Option<&mut V> {
        LinkedHashMap::get_mut(self, key)
    }

    fn put(&mut self, key: K, value: V) -> Optional<V> {
        LinkedHashMap::put(self, key, value)
    }

    fn remove(&mut self, key: &K) -> Optional<V> {
        LinkedHashMap::remove(self, key)
    }

    fn clear(&mut self) {
        LinkedHashMap::clear(self);
    }
}

impl<K, V> Default for LinkedHashMap<K, V> {
    fn default() -> Self {
        LinkedHashMap::new()
    }
}

impl<K: Object + Clone, V: Clone> Clone for LinkedHashMap<K, V> {
    fn clone(&self) -> Self {
        LinkedHashMap {
            table: self.table.clone(),
        }
    }
}

impl<K: fmt::Debug, V: fmt::Debug> fmt::Debug for LinkedHashMap<K, V> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_map().entries(self).finish()
    }
}

impl<K: Object, V> FromIterator<(K, V)> for LinkedHashMap<K, V> {
    fn from_iter<I: IntoIterator<Item = (K, V)>>(pairs: I) -> Self {
        let mut map = LinkedHashMap::new();
        for (key, value) in pairs {
            map.put(key, value);
        }
        map
    }
}

impl<K, V> IntoIterator for LinkedHashMap<K, V> {
    type Item = (K, V);
    type IntoIter = std::vec::IntoIter<(K, V)>;

    fn into_iter(self) -> Self::IntoIter {
        self.table.intoPairs()
    }
}

impl<'a, K, V> IntoIterator for &'a LinkedHashMap<K, V> {
    type Item = (&'a K, &'a V);
    type IntoIter = _LinkedHashElements<'a, K, V, _LinkedHashPairOf>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

impl<'a, K, V> IntoIterator for &'a mut LinkedHashMap<K, V> {
    type Item = (&'a K, &'a mut V);
    type IntoIter = std::iter::Map<
        std::vec::IntoIter<&'a mut _LinkedHashMapEntry<K, V>>,
        fn(&'a mut _LinkedHashMapEntry<K, V>) -> (&'a K, &'a mut V),
    >;

    fn into_iter(self) -> Self::IntoIter {
        self.iter_mut()
    }
}
