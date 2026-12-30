use crate::java::util::{_EntryIndex, _HashMapTreeLinks};

/// An entry of a `HashMap` bucket (internal to `HashMap`).
pub struct _HashMapEntry<K, V> {
    hash: i32,
    key: K,
    value: V,
    /// Next entry of the same bucket.
    nextRef: Option<_EntryIndex>,
    /// Place in the tree of the bucket, or `None` when the bucket is a plain list.
    tree: Option<Box<_HashMapTreeLinks>>,
}

impl<K, V> _HashMapEntry<K, V> {
    pub fn new(hash: i32, key: K, value: V) -> _HashMapEntry<K, V> {
        _HashMapEntry {
            hash,
            key,
            value,
            nextRef: None,
            tree: None,
        }
    }

    pub fn getHash(&self) -> i32 {
        self.hash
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

    pub fn getNext(&self) -> Option<_EntryIndex> {
        self.nextRef
    }

    pub fn setNext(&mut self, valueRef: Option<_EntryIndex>) {
        self.nextRef = valueRef;
    }

    pub fn getTree(&self) -> Option<&_HashMapTreeLinks> {
        self.tree.as_deref()
    }

    pub fn getTree_mut(&mut self) -> Option<&mut _HashMapTreeLinks> {
        self.tree.as_deref_mut()
    }

    pub fn setTree(&mut self, tree: Option<_HashMapTreeLinks>) {
        self.tree = tree.map(Box::new);
    }

    pub fn _asPair_mut(&mut self) -> (&K, &mut V) {
        (&self.key, &mut self.value)
    }

    pub fn _intoPair(self) -> (K, V) {
        (self.key, self.value)
    }
}
