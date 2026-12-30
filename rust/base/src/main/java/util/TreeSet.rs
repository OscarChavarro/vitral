use std::fmt;

use crate::java::lang::{Comparable, Object};
use crate::java::util::{_ArrayListIterator, _Key, ArrayList, Collection, NoSuchElementException, Set};

/// Emulation of `java.util.TreeSet`: the elements are kept sorted with their
/// natural order (`compareTo`), and `iterator()` gives them in that order.
///
/// Rust port note: it has no `hashCode`, as in C++, so `equals` is a method of the set
/// and not of `Object`.
#[derive(Clone)]
pub struct TreeSet<T> {
    elements: ArrayList<T>,
}

impl<T> TreeSet<T> {
    pub fn new() -> TreeSet<T> {
        TreeSet {
            elements: ArrayList::new(),
        }
    }

    pub fn clear(&mut self) {
        self.elements.clear();
    }

    pub fn size(&self) -> i64 {
        self.elements.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.elements.size() == 0
    }

    /// As Java `TreeSet.iterator`: the elements in ascending order.
    pub fn iterator(&self) -> _ArrayListIterator<'_, T> {
        self.elements.iterator()
    }

    pub fn iter(&self) -> std::slice::Iter<'_, T> {
        self.elements.iter()
    }

    pub fn toArray(&self) -> ArrayList<T>
    where
        T: Clone,
    {
        self.elements.clone()
    }

    /// An error when the set is empty.
    pub fn first(&self) -> Result<&T, NoSuchElementException> {
        self.elements
            ._asSlice()
            .first()
            .ok_or_else(NoSuchElementException::default)
    }

    /// An error when the set is empty.
    pub fn last(&self) -> Result<&T, NoSuchElementException> {
        self.elements
            ._asSlice()
            .last()
            .ok_or_else(NoSuchElementException::default)
    }
}

impl<T: Comparable> TreeSet<T> {
    /// The index of the first element that is not less than `element`.
    fn lowerBound(&self, element: &T) -> i64 {
        let mut low = 0;
        let mut high = self.elements.size();
        while low < high {
            let middle = low + (high - low) / 2;
            if self.elements[middle].compareTo(element) < 0 {
                low = middle + 1;
            } else {
                high = middle;
            }
        }
        low
    }

    /// The index where the element is, or the one where it goes as an error.
    fn search(&self, element: &T) -> Result<i64, i64> {
        let index = self.lowerBound(element);
        if index < self.elements.size() && element.compareTo(&self.elements[index]) >= 0 {
            return Ok(index);
        }
        Err(index)
    }

    pub fn contains<Q: _Key<T> + ?Sized>(&self, element: &Q) -> bool {
        element._withKey(|element| self.search(element)).is_ok()
    }

    /// True if the element was not present before.
    pub fn add(&mut self, element: T) -> bool {
        match self.search(&element) {
            Ok(_) => false,
            Err(index) => self.elements.add_long(index, element).is_ok(),
        }
    }

    /// True if the element was present.
    pub fn remove<Q: _Key<T> + ?Sized>(&mut self, element: &Q) -> bool {
        match element._withKey(|element| self.search(element)) {
            Ok(index) => self.elements.remove(index).is_ok(),
            Err(_) => false,
        }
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
    type IntoIter = std::vec::IntoIter<T>;

    fn into_iter(self) -> Self::IntoIter {
        self.elements.into_iter()
    }
}

impl<'a, T> IntoIterator for &'a TreeSet<T> {
    type Item = &'a T;
    type IntoIter = std::slice::Iter<'a, T>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}
