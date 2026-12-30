use std::fmt;

use crate::java::lang::{IllegalArgumentException, Object};
use crate::java::util::{
    _Key, _LinkedHashElements, _LinkedHashIterator, _LinkedHashIterator_mut, _LinkedHashKeyOf, _LinkedHashTable,
    ArrayList, Collection, Objects, Set,
};

/// Emulation of `java.util.LinkedHashSet`: a hash table whose elements are given
/// in the order in which they were first added; adding an element that is present
/// does not change its place. The class of an element must have `equals` and
/// `hashCode`, as in `HashMap`.
///
/// Rust port notes: another collection is anything that a loop can traverse by
/// reference, as `&list` or `&set`. `iterator_mut` gives an iterator that can remove
/// elements.
pub struct LinkedHashSet<E> {
    table: _LinkedHashTable<E, bool>,
}

impl<E> LinkedHashSet<E> {
    pub const fn new() -> LinkedHashSet<E> {
        LinkedHashSet {
            table: _LinkedHashTable::new(),
        }
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<LinkedHashSet<E>, IllegalArgumentException> {
        Ok(LinkedHashSet {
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

    /// As Java `LinkedHashSet.iterator`: the elements in the order of insertion.
    pub fn iterator(&self) -> _LinkedHashIterator<'_, E, bool, _LinkedHashKeyOf> {
        _LinkedHashIterator::new(&self.table)
    }

    pub fn iterator_mut(&mut self) -> _LinkedHashIterator_mut<'_, E, bool, _LinkedHashKeyOf> {
        _LinkedHashIterator_mut::new(&mut self.table)
    }

    pub fn iter(&self) -> _LinkedHashElements<'_, E, bool, _LinkedHashKeyOf> {
        _LinkedHashElements::new(&self.table)
    }

    pub fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        self.iter().cloned().collect()
    }
}

impl<E: Object> LinkedHashSet<E> {
    pub fn contains<Q: _Key<E> + ?Sized>(&self, element: &Q) -> bool {
        element._withKey(|element| self.table.find(element)).is_some()
    }

    /// True when all the elements of the collection are in this set.
    pub fn containsAll<'a>(&self, collection: impl IntoIterator<Item = &'a E>) -> bool
    where
        E: 'a,
    {
        collection.into_iter().all(|element| self.contains(element))
    }

    /// True if the element was not present before.
    pub fn add(&mut self, element: E) -> bool {
        self.table.findOrAdd(element, false).1.is_none()
    }

    /// Tells if this set changed.
    pub fn addAll<'a>(&mut self, collection: impl IntoIterator<Item = &'a E>) -> bool
    where
        E: Clone + 'a,
    {
        let previousSize = self.size();
        for element in collection {
            self.add(element.clone());
        }
        self.size() != previousSize
    }

    /// True if the element was present.
    pub fn remove<Q: _Key<E> + ?Sized>(&mut self, element: &Q) -> bool {
        let foundRef = element._withKey(|element| self.table.find(element));
        foundRef.map(|entryRef| self.table.removeEntry(entryRef)).is_some()
    }
}

impl<E: Object> Object for LinkedHashSet<E> {
    /// As Java `Set.equals`: the same elements, in any order.
    fn equals(&self, other: &Self) -> bool {
        self.size() == other.size() && self.containsAll(other)
    }

    /// As Java `Set.hashCode`: the sum of the ones of the elements.
    fn hashCode(&self) -> i32 {
        self.iter()
            .fold(0, |hash: i32, element| hash.wrapping_add(Objects::hashCode(element)))
    }
}

impl<E: Object> Collection<E> for LinkedHashSet<E> {
    fn size(&self) -> i64 {
        LinkedHashSet::size(self)
    }

    fn isEmpty(&self) -> bool {
        LinkedHashSet::isEmpty(self)
    }

    fn contains(&self, element: &E) -> bool {
        LinkedHashSet::contains(self, element)
    }

    fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        LinkedHashSet::toArray(self)
    }
}

impl<E: Object> Set<E> for LinkedHashSet<E> {
    fn add(&mut self, element: E) -> bool {
        LinkedHashSet::add(self, element)
    }

    fn remove(&mut self, element: &E) -> bool {
        LinkedHashSet::remove(self, element)
    }

    fn clear(&mut self) {
        LinkedHashSet::clear(self);
    }
}

impl<E> Default for LinkedHashSet<E> {
    fn default() -> Self {
        LinkedHashSet::new()
    }
}

impl<E: Object + Clone> Clone for LinkedHashSet<E> {
    fn clone(&self) -> Self {
        LinkedHashSet {
            table: self.table.clone(),
        }
    }
}

impl<E: fmt::Debug> fmt::Debug for LinkedHashSet<E> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_set().entries(self).finish()
    }
}

impl<E: Object> FromIterator<E> for LinkedHashSet<E> {
    fn from_iter<I: IntoIterator<Item = E>>(elements: I) -> Self {
        let mut set = LinkedHashSet::new();
        for element in elements {
            set.add(element);
        }
        set
    }
}

impl<E> IntoIterator for LinkedHashSet<E> {
    type Item = E;
    type IntoIter = std::iter::Map<std::vec::IntoIter<(E, bool)>, fn((E, bool)) -> E>;

    fn into_iter(self) -> Self::IntoIter {
        self.table.intoPairs().map(|(element, _)| element)
    }
}

impl<'a, E> IntoIterator for &'a LinkedHashSet<E> {
    type Item = &'a E;
    type IntoIter = _LinkedHashElements<'a, E, bool, _LinkedHashKeyOf>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}
