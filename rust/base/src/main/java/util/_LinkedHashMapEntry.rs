use crate::java::lang::Object;
use crate::java::util::{_EntryIndex, Map_Entry, Objects};

/// An entry of a `LinkedHashMap`, as Java `Map.Entry` (internal: given by
/// `LinkedHashMap.entrySet()`).
pub struct _LinkedHashMapEntry<K, V> {
    key: K,
    value: V,
    /// Next entry of the same bucket.
    nextRef: Option<_EntryIndex>,
    /// Previous entry in the order of insertion.
    beforeRef: Option<_EntryIndex>,
    /// Next entry in the order of insertion.
    afterRef: Option<_EntryIndex>,
    hash: i32,
}

impl<K, V> _LinkedHashMapEntry<K, V> {
    pub fn new(key: K, value: V, hash: i32) -> _LinkedHashMapEntry<K, V> {
        _LinkedHashMapEntry {
            key,
            value,
            nextRef: None,
            beforeRef: None,
            afterRef: None,
            hash,
        }
    }

    pub fn getKey(&self) -> &K {
        &self.key
    }

    pub fn getValue(&self) -> &V {
        &self.value
    }

    pub fn getValue_mut(&mut self) -> &mut V {
        &mut self.value
    }

    /// Gives the previous value.
    pub fn setValue(&mut self, value: V) -> V {
        std::mem::replace(&mut self.value, value)
    }

    // Of the table: not part of Java `Map.Entry`

    pub fn _getHash(&self) -> i32 {
        self.hash
    }

    pub fn _getNext(&self) -> Option<_EntryIndex> {
        self.nextRef
    }

    pub fn _setNext(&mut self, valueRef: Option<_EntryIndex>) {
        self.nextRef = valueRef;
    }

    pub fn _getBefore(&self) -> Option<_EntryIndex> {
        self.beforeRef
    }

    pub fn _setBefore(&mut self, valueRef: Option<_EntryIndex>) {
        self.beforeRef = valueRef;
    }

    pub fn _getAfter(&self) -> Option<_EntryIndex> {
        self.afterRef
    }

    pub fn _setAfter(&mut self, valueRef: Option<_EntryIndex>) {
        self.afterRef = valueRef;
    }

    pub fn _asPair_mut(&mut self) -> (&K, &mut V) {
        (&self.key, &mut self.value)
    }

    pub fn _intoPair(self) -> (K, V) {
        (self.key, self.value)
    }
}

impl<K, V> Map_Entry<K, V> for _LinkedHashMapEntry<K, V> {
    fn getKey(&self) -> &K {
        _LinkedHashMapEntry::getKey(self)
    }

    fn getValue(&self) -> &V {
        _LinkedHashMapEntry::getValue(self)
    }

    fn getValue_mut(&mut self) -> &mut V {
        _LinkedHashMapEntry::getValue_mut(self)
    }

    fn setValue(&mut self, value: V) -> V {
        _LinkedHashMapEntry::setValue(self, value)
    }
}

impl<K: Object, V: Object> Object for _LinkedHashMapEntry<K, V> {
    fn equals(&self, other: &Self) -> bool {
        Objects::equals(&self.key, &other.key) && Objects::equals(&self.value, &other.value)
    }

    fn hashCode(&self) -> i32 {
        Objects::hashCode(&self.key) ^ Objects::hashCode(&self.value)
    }
}
