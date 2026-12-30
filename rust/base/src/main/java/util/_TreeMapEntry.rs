use crate::java::util::_TreeMapNode;

/// An entry of a `TreeMap` (internal to `TreeMap`).
pub struct _TreeMapEntry<K, V> {
    node: _TreeMapNode,
    key: K,
    value: V,
}

impl<K, V> _TreeMapEntry<K, V> {
    pub fn new(key: K, value: V) -> _TreeMapEntry<K, V> {
        _TreeMapEntry {
            node: _TreeMapNode::default(),
            key,
            value,
        }
    }

    pub fn getNode(&self) -> &_TreeMapNode {
        &self.node
    }

    pub fn getNode_mut(&mut self) -> &mut _TreeMapNode {
        &mut self.node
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

    pub fn _asPair_mut(&mut self) -> (&K, &mut V) {
        (&self.key, &mut self.value)
    }

    pub fn _intoPair(self) -> (K, V) {
        (self.key, self.value)
    }
}
