use std::fmt;
use std::ops::{Index, IndexMut};

use crate::java::lang::{Comparable, IllegalArgumentException, IndexOutOfBoundsException, Object};
use crate::java::util::{
    _NaturalOrderComparator, Collection, Comparator, Iterator, List, NoSuchElementException, Objects, TimSort,
};

/// Emulation of `java.util.ArrayList`.
///
/// Rust port notes: `list[i]` is the element of the C++ `get` that panics when the
/// index is not in the list, and `get` gives the exception as an error. `iter`,
/// `for x in &list` and `collect` work as with a `Vec`.
pub struct ArrayList<T> {
    Data: Vec<T>,
    maxSize: i64,
    defaultCapacity: bool,
}

impl<T> ArrayList<T> {
    /// As Java's `ArrayList`: no storage until the first `add`, then capacity 10.
    pub fn new() -> ArrayList<T> {
        ArrayList {
            Data: Vec::new(),
            maxSize: 0,
            defaultCapacity: true,
        }
    }

    /// An error when `initialCapacity` is negative.
    pub fn new_long(initialCapacity: i64) -> Result<ArrayList<T>, IllegalArgumentException> {
        if initialCapacity < 0 {
            return Err(IllegalArgumentException::new(format!(
                "Illegal Capacity: {initialCapacity}"
            )));
        }
        Ok(ArrayList {
            Data: Vec::with_capacity(initialCapacity as usize),
            maxSize: initialCapacity,
            defaultCapacity: false,
        })
    }

    /// The elements in the order of the iterator of a collection.
    pub fn new_Iterator<'a>(mut iterator: impl Iterator<&'a T>) -> ArrayList<T>
    where
        T: Clone + 'a,
    {
        let mut list = ArrayList::new();
        while let Ok(element) = iterator.next() {
            list.add(element.clone());
        }
        list
    }

    /// As `java.util.ArrayList`: grows by half of the capacity, so that adding n
    /// elements takes O(n) time, and at least to `minCapacity`.
    fn newCapacity(&self, minCapacity: i64) -> i64 {
        if self.maxSize == 0 && self.defaultCapacity {
            return minCapacity.max(10);
        }
        minCapacity.max(self.maxSize + self.maxSize / 2)
    }

    fn grow(&mut self, minCapacity: i64) {
        self.maxSize = self.newCapacity(minCapacity);
        self.Data.reserve_exact(self.maxSize as usize - self.Data.len());
    }

    pub fn iterator(&self) -> _ArrayListIterator<'_, T> {
        _ArrayListIterator { list: self, cursor: 0 }
    }

    pub fn iter(&self) -> std::slice::Iter<'_, T> {
        self.Data.iter()
    }

    pub fn iter_mut(&mut self) -> std::slice::IterMut<'_, T> {
        self.Data.iter_mut()
    }

    pub fn _asSlice(&self) -> &[T] {
        &self.Data
    }

    pub fn _asMutSlice(&mut self) -> &mut [T] {
        &mut self.Data
    }

    pub fn size(&self) -> i64 {
        self.Data.len() as i64
    }

    pub fn isEmpty(&self) -> bool {
        self.Data.is_empty()
    }

    pub fn get(&self, i: i64) -> Result<&T, IndexOutOfBoundsException> {
        Ok(&self.Data[Objects::checkIndex(i, self.size())? as usize])
    }

    pub fn get_mut(&mut self, i: i64) -> Result<&mut T, IndexOutOfBoundsException> {
        let index = Objects::checkIndex(i, self.size())?;
        Ok(&mut self.Data[index as usize])
    }

    pub fn add(&mut self, elem: T) -> bool {
        if self.size() >= self.maxSize {
            self.grow(self.size() + 1);
        }
        self.Data.push(elem);
        true
    }

    pub fn ensureCapacity(&mut self, minCapacity: i64) {
        if minCapacity > self.maxSize {
            self.grow(minCapacity);
        }
    }

    fn checkPosition(&self, pos: i64) -> Result<(), IndexOutOfBoundsException> {
        if pos < 0 || pos > self.size() {
            return Err(IndexOutOfBoundsException::new(format!(
                "Index: {pos}, Size: {}",
                self.size()
            )));
        }
        Ok(())
    }

    /// As `java.util.List.add(int, E)`: inserts `elem` at `pos` and shifts the
    /// elements from `pos` on one place to the right. `pos == size()` appends. The
    /// list does not change when `pos` is not in it.
    pub fn add_long(&mut self, pos: i64, elem: T) -> Result<(), IndexOutOfBoundsException> {
        self.checkPosition(pos)?;
        if self.size() >= self.maxSize {
            self.grow(self.size() + 1);
        }
        self.Data.insert(pos as usize, elem);
        Ok(())
    }

    /// As `java.util.List.remove(int)`: removes the element at `pos` and shifts the
    /// following ones one place to the left. The list does not change when `pos`
    /// is not in it.
    pub fn remove(&mut self, pos: i64) -> Result<T, IndexOutOfBoundsException> {
        let index = Objects::checkIndex(pos, self.size())?;
        Ok(self.Data.remove(index as usize))
    }

    /// As `java.util.List.remove(Object)`: removes the first element equal to
    /// `data`, and tells if there was one.
    pub fn remove_T(&mut self, data: &T) -> bool
    where
        T: Object,
    {
        let index = self.indexOf(data);
        if index < 0 {
            return false;
        }
        self.Data.remove(index as usize);
        true
    }

    /// Replaces the element at `pos` and gives the previous one.
    pub fn set(&mut self, pos: i64, elem: T) -> Result<T, IndexOutOfBoundsException> {
        Ok(std::mem::replace(self.get_mut(pos)?, elem))
    }

    pub fn clear(&mut self) {
        self.Data.clear();
    }

    pub fn indexOf(&self, elem: &T) -> i64
    where
        T: Object,
    {
        self.Data
            .iter()
            .position(|element| Objects::equals(element, elem))
            .map_or(-1, |index| index as i64)
    }

    pub fn contains(&self, elem: &T) -> bool
    where
        T: Object,
    {
        self.indexOf(elem) >= 0
    }

    pub fn toArray(&self) -> ArrayList<T>
    where
        T: Clone,
    {
        self.clone()
    }

    /// Tells if the list changed. A list is added to itself with
    /// `addAll(&list.clone())`.
    pub fn addAll(&mut self, other: &ArrayList<T>) -> bool
    where
        T: Clone,
    {
        if other.isEmpty() {
            return false;
        }
        self.ensureCapacity(self.size() + other.size());
        self.Data.extend_from_slice(&other.Data);
        true
    }

    /// Inserts the elements of `other` at `pos`.
    pub fn addAll_long(&mut self, pos: i64, other: &ArrayList<T>) -> Result<bool, IndexOutOfBoundsException>
    where
        T: Clone,
    {
        self.checkPosition(pos)?;
        if other.isEmpty() {
            return Ok(false);
        }
        self.ensureCapacity(self.size() + other.size());
        let index = pos as usize;
        self.Data.splice(index..index, other.Data.iter().cloned());
        Ok(true)
    }

    /// A stable sort, with the order of `comparator`. It panics when the comparator is
    /// not consistent and it makes the sort impossible, which is an
    /// `IllegalArgumentException` in Java.
    pub fn sort(&mut self, comparator: impl Comparator<T>) {
        if let Err(problem) = TimSort::sort(&mut self.Data, &comparator) {
            panic!("{problem}");
        }
    }

    /// `sort(null)`: a stable sort with the natural order of the elements.
    pub fn sort_null(&mut self)
    where
        T: Comparable,
    {
        self.sort(_NaturalOrderComparator::new());
    }
}

impl<T: Object> Object for ArrayList<T> {
    fn equals(&self, other: &Self) -> bool {
        self.Data.len() == other.Data.len() && self.Data.iter().zip(&other.Data).all(|(a, b)| Objects::equals(a, b))
    }

    /// As `java.util.List.hashCode`.
    fn hashCode(&self) -> i32 {
        self.Data.iter().fold(1, |hash: i32, element| {
            hash.wrapping_mul(31).wrapping_add(Objects::hashCode(element))
        })
    }
}

impl<T> Collection<T> for ArrayList<T> {
    fn size(&self) -> i64 {
        ArrayList::size(self)
    }

    fn isEmpty(&self) -> bool {
        ArrayList::isEmpty(self)
    }

    fn contains(&self, element: &T) -> bool
    where
        T: Object,
    {
        ArrayList::contains(self, element)
    }

    fn toArray(&self) -> ArrayList<T>
    where
        T: Clone,
    {
        self.clone()
    }
}

impl<T> List<T> for ArrayList<T> {
    fn get(&self, index: i64) -> Result<&T, IndexOutOfBoundsException> {
        ArrayList::get(self, index)
    }

    fn get_mut(&mut self, index: i64) -> Result<&mut T, IndexOutOfBoundsException> {
        ArrayList::get_mut(self, index)
    }

    fn set(&mut self, index: i64, element: T) -> Result<T, IndexOutOfBoundsException> {
        ArrayList::set(self, index, element)
    }

    fn add(&mut self, element: T) -> bool {
        ArrayList::add(self, element)
    }

    fn remove(&mut self, index: i64) -> Result<T, IndexOutOfBoundsException> {
        ArrayList::remove(self, index)
    }

    fn clear(&mut self) {
        ArrayList::clear(self);
    }
}

impl<T> Default for ArrayList<T> {
    fn default() -> Self {
        ArrayList::new()
    }
}

impl<T: Clone> Clone for ArrayList<T> {
    fn clone(&self) -> Self {
        ArrayList {
            Data: self.Data.clone(),
            maxSize: self.size(),
            defaultCapacity: false,
        }
    }
}

impl<T: fmt::Debug> fmt::Debug for ArrayList<T> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.Data.fmt(formatter)
    }
}

impl<T> From<Vec<T>> for ArrayList<T> {
    fn from(elements: Vec<T>) -> Self {
        ArrayList {
            maxSize: elements.len() as i64,
            Data: elements,
            defaultCapacity: false,
        }
    }
}

impl<T> FromIterator<T> for ArrayList<T> {
    fn from_iter<I: IntoIterator<Item = T>>(elements: I) -> Self {
        ArrayList::from(elements.into_iter().collect::<Vec<T>>())
    }
}

impl<T> IntoIterator for ArrayList<T> {
    type Item = T;
    type IntoIter = std::vec::IntoIter<T>;

    fn into_iter(self) -> Self::IntoIter {
        self.Data.into_iter()
    }
}

impl<'a, T> IntoIterator for &'a ArrayList<T> {
    type Item = &'a T;
    type IntoIter = std::slice::Iter<'a, T>;

    fn into_iter(self) -> Self::IntoIter {
        self.Data.iter()
    }
}

impl<'a, T> IntoIterator for &'a mut ArrayList<T> {
    type Item = &'a mut T;
    type IntoIter = std::slice::IterMut<'a, T>;

    fn into_iter(self) -> Self::IntoIter {
        self.Data.iter_mut()
    }
}

impl<T> Index<i64> for ArrayList<T> {
    type Output = T;

    fn index(&self, i: i64) -> &T {
        &self.Data[i as usize]
    }
}

impl<T> IndexMut<i64> for ArrayList<T> {
    fn index_mut(&mut self, i: i64) -> &mut T {
        &mut self.Data[i as usize]
    }
}

/// The iterator of an `ArrayList`.
pub struct _ArrayListIterator<'a, T> {
    list: &'a ArrayList<T>,
    cursor: i64,
}

impl<'a, T> Iterator<&'a T> for _ArrayListIterator<'a, T> {
    fn hasNext(&self) -> bool {
        self.cursor < self.list.size()
    }

    fn next(&mut self) -> Result<&'a T, NoSuchElementException> {
        let element = self
            .list
            .Data
            .get(self.cursor as usize)
            .ok_or_else(NoSuchElementException::default)?;
        self.cursor += 1;
        Ok(element)
    }
}
