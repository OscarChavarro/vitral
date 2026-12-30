use std::marker::PhantomData;

use crate::java::util::{
    _LinkedHashElements, _LinkedHashIterator, _LinkedHashIterator_mut, _LinkedHashMapEntry, _LinkedHashTable,
};

/// What a collection over a `_LinkedHashTable` gives of an entry (internal to it),
/// when it is only read and when it can be changed.
pub trait _LinkedHashViewOf<K, V> {
    type Result<'a>
    where
        K: 'a,
        V: 'a;

    type Result_mut<'a>
    where
        K: 'a,
        V: 'a;

    fn of(entry: &_LinkedHashMapEntry<K, V>) -> Self::Result<'_>;

    fn of_mut(entry: &mut _LinkedHashMapEntry<K, V>) -> Self::Result_mut<'_>;
}

macro_rules! linkedHashViewOf {
    ($(#[$comment:meta])* $name:ident, $lifetime:lifetime, $K:ident, $V:ident,
     $result:ty, $function:expr, $result_mut:ty, $function_mut:expr) => {
        $(#[$comment])*
        pub struct $name;

        impl<$K, $V> _LinkedHashViewOf<$K, $V> for $name {
            type Result<$lifetime>
                = $result
            where
                $K: $lifetime,
                $V: $lifetime;

            type Result_mut<$lifetime>
                = $result_mut
            where
                $K: $lifetime,
                $V: $lifetime;

            fn of(entry: &_LinkedHashMapEntry<$K, $V>) -> Self::Result<'_> {
                $function(entry)
            }

            fn of_mut(entry: &mut _LinkedHashMapEntry<$K, $V>) -> Self::Result_mut<'_> {
                $function_mut(entry)
            }
        }
    };
}

linkedHashViewOf!(
    /// What `LinkedHashMap.entrySet` gives of an entry (internal to it).
    _LinkedHashEntryOf, 'a, K, V,
    &'a _LinkedHashMapEntry<K, V>, std::convert::identity,
    &'a mut _LinkedHashMapEntry<K, V>, std::convert::identity
);

linkedHashViewOf!(
    /// What `LinkedHashMap.keySet` and `LinkedHashSet` give of an entry (internal to
    /// them).
    _LinkedHashKeyOf, 'a, K, V,
    &'a K, _LinkedHashMapEntry::getKey,
    &'a K, _LinkedHashMapEntry::getKey
);

linkedHashViewOf!(
    /// What `LinkedHashMap.values` gives of an entry (internal to it).
    _LinkedHashValueOf, 'a, K, V,
    &'a V, _LinkedHashMapEntry::getValue,
    &'a mut V, _LinkedHashMapEntry::getValue_mut
);

linkedHashViewOf!(
    /// What the loop over a `LinkedHashMap` gives of an entry: its key and its value.
    _LinkedHashPairOf, 'a, K, V,
    (&'a K, &'a V), |entry| (_LinkedHashMapEntry::getKey(entry), _LinkedHashMapEntry::getValue(entry)),
    (&'a K, &'a mut V), _LinkedHashMapEntry::_asPair_mut
);

/// A collection over the entries of a `LinkedHashMap`, as the ones of Java: a view
/// of the map and not a copy (internal to it).
pub struct _LinkedHashView<'a, K, V, View> {
    tableRef: &'a _LinkedHashTable<K, V>,
    view: PhantomData<View>,
}

impl<'a, K, V, View> _LinkedHashView<'a, K, V, View> {
    pub fn new(tableRef: &'a _LinkedHashTable<K, V>) -> Self {
        _LinkedHashView {
            tableRef,
            view: PhantomData,
        }
    }

    pub fn size(&self) -> i64 {
        self.tableRef.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.tableRef.size() == 0
    }

    pub fn iterator(&self) -> _LinkedHashIterator<'a, K, V, View> {
        _LinkedHashIterator::new(self.tableRef)
    }

    pub fn iter(&self) -> _LinkedHashElements<'a, K, V, View> {
        _LinkedHashElements::new(self.tableRef)
    }
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> IntoIterator for _LinkedHashView<'a, K, V, View> {
    type Item = View::Result<'a>;
    type IntoIter = _LinkedHashElements<'a, K, V, View>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

/// As `_LinkedHashView`, for a loop that changes the entries or that removes some of
/// them with its `iterator`.
pub struct _LinkedHashView_mut<'a, K, V, View> {
    tableRef: &'a mut _LinkedHashTable<K, V>,
    view: PhantomData<View>,
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> _LinkedHashView_mut<'a, K, V, View> {
    pub fn new(tableRef: &'a mut _LinkedHashTable<K, V>) -> Self {
        _LinkedHashView_mut {
            tableRef,
            view: PhantomData,
        }
    }

    pub fn iterator(self) -> _LinkedHashIterator_mut<'a, K, V, View> {
        _LinkedHashIterator_mut::new(self.tableRef)
    }
}

impl<'a, K, V, View: _LinkedHashViewOf<K, V>> IntoIterator for _LinkedHashView_mut<'a, K, V, View> {
    type Item = View::Result_mut<'a>;
    type IntoIter = _LinkedHashElements_mut<'a, K, V, View>;

    fn into_iter(self) -> Self::IntoIter {
        self.tableRef.getEntries_mut().map(View::of_mut)
    }
}

/// The elements of a `_LinkedHashView_mut`, for the loops of Rust.
pub type _LinkedHashElements_mut<'a, K, V, View> = std::iter::Map<
    std::vec::IntoIter<&'a mut _LinkedHashMapEntry<K, V>>,
    fn(&'a mut _LinkedHashMapEntry<K, V>) -> <View as _LinkedHashViewOf<K, V>>::Result_mut<'a>,
>;
