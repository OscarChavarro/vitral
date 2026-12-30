use std::fmt;

use crate::java::lang::{IllegalArgumentException, Object};
use crate::java::util::{
    _HashMapEntries, _HashSetIterator, _HashSetIterator_mut, _Key, ArrayList, Collection, HashMap, Objects, Set,
};

/// Emulation of `java.util.HashSet`: the keys of a `HashMap`, with its equality and
/// its order of iteration, which is the one of a Java program when the hash of the
/// elements does not come from their address.
///
/// Rust port notes: another collection is anything that a loop can traverse by
/// reference, as `&list` or `&set`. `iterator_mut` gives an iterator that can remove
/// elements.
pub struct HashSet<E> {
    map: HashMap<E, bool>,
}

fn capacityFor(count: i64) -> i64 {
    ((count as f32 / 0.75) as i64 + 1).max(16)
}

impl<E> HashSet<E> {
    pub const fn new() -> HashSet<E> {
        HashSet { map: HashMap::new() }
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<HashSet<E>, IllegalArgumentException> {
        Ok(HashSet {
            map: HashMap::new_long(initialCapacity)?,
        })
    }

    /// As Java `HashSet(Collection)`.
    pub fn new_Collection<'a, C>(collection: C) -> HashSet<E>
    where
        C: IntoIterator<Item = &'a E, IntoIter: ExactSizeIterator>,
        E: Object + Clone + 'a,
    {
        let elements = collection.into_iter();
        let mut set = HashSet {
            map: HashMap::_ofCapacity(capacityFor(elements.len() as i64)),
        };
        set.addAll(elements);
        set
    }

    /// As Java, the table keeps its capacity.
    pub fn clear(&mut self) {
        self.map.clear();
    }

    pub fn size(&self) -> i64 {
        self.map.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.map.isEmpty()
    }

    pub fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        self.map.keySet()
    }

    pub fn iterator(&self) -> _HashSetIterator<'_, E> {
        _HashSetIterator::new(&self.map)
    }

    pub fn iterator_mut(&mut self) -> _HashSetIterator_mut<'_, E> {
        _HashSetIterator_mut::new(&mut self.map)
    }

    pub fn iter(&self) -> _HashSetElements<'_, E> {
        self.map.iter().map(|(element, _)| element)
    }
}

impl<E: Object> HashSet<E> {
    pub fn contains<Q: _Key<E> + ?Sized>(&self, element: &Q) -> bool {
        self.map.containsKey(element)
    }

    /// True if the element was not present before.
    pub fn add(&mut self, element: E) -> bool {
        !self.map.put(element, true).isPresent()
    }

    /// True if the element was present.
    pub fn remove<Q: _Key<E> + ?Sized>(&mut self, element: &Q) -> bool {
        self.map.remove(element).isPresent()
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

    /// True when all the elements of the collection are in this set.
    pub fn containsAll<'a>(&self, collection: impl IntoIterator<Item = &'a E>) -> bool
    where
        E: 'a,
    {
        collection.into_iter().all(|element| self.contains(element))
    }
}

impl<E: Object> Object for HashSet<E> {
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

impl<E: Object> Collection<E> for HashSet<E> {
    fn size(&self) -> i64 {
        HashSet::size(self)
    }

    fn isEmpty(&self) -> bool {
        HashSet::isEmpty(self)
    }

    fn contains(&self, element: &E) -> bool {
        HashSet::contains(self, element)
    }

    fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        HashSet::toArray(self)
    }
}

impl<E: Object> Set<E> for HashSet<E> {
    fn add(&mut self, element: E) -> bool {
        HashSet::add(self, element)
    }

    fn remove(&mut self, element: &E) -> bool {
        HashSet::remove(self, element)
    }

    fn clear(&mut self) {
        HashSet::clear(self);
    }
}

impl<E> Default for HashSet<E> {
    fn default() -> Self {
        HashSet::new()
    }
}

impl<E: Object + Clone> Clone for HashSet<E> {
    fn clone(&self) -> Self {
        HashSet { map: self.map.clone() }
    }
}

impl<E: fmt::Debug> fmt::Debug for HashSet<E> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_set().entries(self).finish()
    }
}

impl<E: Object> FromIterator<E> for HashSet<E> {
    fn from_iter<I: IntoIterator<Item = E>>(elements: I) -> Self {
        let mut set = HashSet::new();
        for element in elements {
            set.add(element);
        }
        set
    }
}

impl<E> IntoIterator for HashSet<E> {
    type Item = E;
    type IntoIter = std::iter::Map<std::vec::IntoIter<(E, bool)>, fn((E, bool)) -> E>;

    fn into_iter(self) -> Self::IntoIter {
        self.map.into_iter().map(|(element, _)| element)
    }
}

impl<'a, E> IntoIterator for &'a HashSet<E> {
    type Item = &'a E;
    type IntoIter = _HashSetElements<'a, E>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

/// The elements of a `HashSet`, for the loops of Rust.
pub type _HashSetElements<'a, E> = std::iter::Map<_HashMapEntries<'a, E, bool>, fn((&'a E, &'a bool)) -> &'a E>;
