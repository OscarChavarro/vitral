use std::fmt;

use crate::java::lang::{Comparable, Object};
use crate::java::util::{
    _EntryIndex, _Key, _TreeMapEntries, _TreeSetIterator, ArrayList, Collection, NoSuchElementException, Set, TreeMap,
};

/// Emulation of `java.util.TreeSet`: the keys of a `TreeMap`, sorted with their natural
/// order (`compareTo`), and `iterator()` gives them in that order.
///
/// Rust port note: it has no `hashCode`, as in C++, so `equals` is a method of the set
/// and not of `Object`.
#[derive(Clone)]
pub struct TreeSet<T> {
    map: TreeMap<T, bool>,
}

impl<T> TreeSet<T> {
    pub const fn new() -> TreeSet<T> {
        TreeSet { map: TreeMap::new() }
    }

    pub fn clear(&mut self) {
        self.map.clear();
    }

    pub fn size(&self) -> i64 {
        self.map.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.map.isEmpty()
    }

    /// As Java `TreeSet.iterator`: the elements in ascending order.
    pub fn iterator(&self) -> _TreeSetIterator<'_, T> {
        _TreeSetIterator::new(self.map._getTree())
    }

    pub fn iter(&self) -> _TreeSetElements<'_, T> {
        self.map.iter().map(|(element, _)| element)
    }

    pub fn toArray(&self) -> ArrayList<T>
    where
        T: Clone,
    {
        self.iter().cloned().collect()
    }

    /// An error when the set is empty.
    pub fn first(&self) -> Result<&T, NoSuchElementException> {
        self.elementOf(self.map._getTree().getFirst())
    }

    /// An error when the set is empty.
    pub fn last(&self) -> Result<&T, NoSuchElementException> {
        self.elementOf(self.map._getTree().getLast())
    }

    fn elementOf(&self, entryRef: Option<_EntryIndex>) -> Result<&T, NoSuchElementException> {
        let entryRef = entryRef.ok_or_else(NoSuchElementException::default)?;
        Ok(self.map._getTree().getEntry(entryRef).getKey())
    }

    /// Adds an element that is greater than all the other ones, without comparing it
    /// (internal to `TreeMap`).
    pub fn _addLast(&mut self, element: T) {
        self.map._addLast(element, true);
    }
}

impl<T: Comparable> TreeSet<T> {
    pub fn contains<Q: _Key<T> + ?Sized>(&self, element: &Q) -> bool {
        self.map.containsKey(element)
    }

    /// True if the element was not present before.
    pub fn add(&mut self, element: T) -> bool {
        self.map.putIfAbsent(element, true).is_none()
    }

    /// True if the element was present.
    pub fn remove<Q: _Key<T> + ?Sized>(&mut self, element: &Q) -> bool {
        self.map.remove(element).isPresent()
    }

    /// True if both sets have the same elements (Java `Set.equals`).
    pub fn equals(&self, other: &TreeSet<T>) -> bool {
        self.size() == other.size()
            && self
                .iter()
                .zip(other)
                .all(|(a, b)| a.compareTo(b) >= 0 && b.compareTo(a) >= 0)
    }
}

impl<T: Comparable> Collection<T> for TreeSet<T> {
    fn size(&self) -> i64 {
        TreeSet::size(self)
    }

    fn isEmpty(&self) -> bool {
        TreeSet::isEmpty(self)
    }

    fn contains(&self, element: &T) -> bool
    where
        T: Object,
    {
        TreeSet::contains(self, element)
    }

    fn toArray(&self) -> ArrayList<T>
    where
        T: Clone,
    {
        TreeSet::toArray(self)
    }
}

impl<T: Comparable> Set<T> for TreeSet<T> {
    fn add(&mut self, element: T) -> bool {
        TreeSet::add(self, element)
    }

    fn remove(&mut self, element: &T) -> bool {
        TreeSet::remove(self, element)
    }

    fn clear(&mut self) {
        TreeSet::clear(self);
    }
}

impl<T> Default for TreeSet<T> {
    fn default() -> Self {
        TreeSet::new()
    }
}

impl<T: fmt::Debug> fmt::Debug for TreeSet<T> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_set().entries(self).finish()
    }
}

impl<T: Comparable> FromIterator<T> for TreeSet<T> {
    fn from_iter<I: IntoIterator<Item = T>>(elements: I) -> Self {
        let mut set = TreeSet::new();
        for element in elements {
            set.add(element);
        }
        set
    }
}

impl<T> IntoIterator for TreeSet<T> {
    type Item = T;
    type IntoIter = std::iter::Map<<TreeMap<T, bool> as IntoIterator>::IntoIter, fn((T, bool)) -> T>;

    fn into_iter(self) -> Self::IntoIter {
        self.map.into_iter().map(|(element, _)| element)
    }
}

impl<'a, T> IntoIterator for &'a TreeSet<T> {
    type Item = &'a T;
    type IntoIter = _TreeSetElements<'a, T>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

/// The elements of a `TreeSet`, for the loops of Rust.
pub type _TreeSetElements<'a, T> = std::iter::Map<_TreeMapEntries<'a, T, bool>, fn((&'a T, &'a bool)) -> &'a T>;
