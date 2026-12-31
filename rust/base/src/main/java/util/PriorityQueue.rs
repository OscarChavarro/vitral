use std::fmt;

use crate::java::lang::{Comparable, IllegalArgumentException};
use crate::java::util::{Iterator, NoSuchElementException};

const DEFAULT_CAPACITY: usize = 11;

/// Emulation of `java.util.PriorityQueue`: a heap whose first element is the
/// smallest one in the natural order (`compareTo`).
///
/// Rust port note: `peek` and `poll` of an empty queue give `None`, which is the null
/// of Java (C++ gives the default value of the type).
#[derive(Clone)]
pub struct PriorityQueue<T> {
    /// Heap of the elements: the children of the one with the number `i`, from 1 on,
    /// are the ones with the numbers `2 * i` and `2 * i + 1`.
    data: Vec<T>,
}

impl<T> PriorityQueue<T> {
    pub fn new() -> PriorityQueue<T> {
        PriorityQueue {
            data: Vec::with_capacity(DEFAULT_CAPACITY),
        }
    }

    /// An error when `initialCapacity` is less than 1.
    pub fn new_int(initialCapacity: i32) -> Result<PriorityQueue<T>, IllegalArgumentException> {
        if initialCapacity < 1 {
            return Err(IllegalArgumentException::default());
        }
        Ok(PriorityQueue {
            data: Vec::with_capacity(initialCapacity as usize),
        })
    }

    /// The smallest element.
    pub fn peek(&self) -> Option<&T> {
        self.data.first()
    }

    pub fn size(&self) -> i32 {
        self.data.len() as i32
    }

    pub fn clear(&mut self) {
        self.data.clear();
    }

    /// As Java `PriorityQueue.iterator`: the elements in no particular order
    /// (the order of the heap).
    pub fn iterator(&self) -> _PriorityQueueIterator<'_, T> {
        _PriorityQueueIterator {
            queueRef: self,
            cursor: 0,
        }
    }

    /// As `iterator`, for the loops of Rust.
    pub fn iter(&self) -> std::slice::Iter<'_, T> {
        self.data.iter()
    }

    pub fn forEach(&self, action: impl FnMut(&T)) {
        self.data.iter().for_each(action);
    }

    /// A copy of the elements, in the order of the heap.
    pub fn toArray(&self) -> Vec<T>
    where
        T: Clone,
    {
        self.data.clone()
    }

    /// As `toArray`, in the first places of `target`, which is also the result.
    pub fn toArray_T<'a>(&self, target: &'a mut [T]) -> &'a mut [T]
    where
        T: Clone,
    {
        target[..self.data.len()].clone_from_slice(&self.data);
        target
    }
}

impl<T: Comparable> PriorityQueue<T> {
    /// Compares the elements with the numbers `i` and `j`, from 1 on.
    fn lessThan(&self, i: usize, j: usize) -> bool {
        self.data[i - 1].compareTo(&self.data[j - 1]) < 0
    }

    fn siftUp(&mut self, mut index: usize) {
        while index / 2 >= 1 && self.lessThan(index, index / 2) {
            self.data.swap(index - 1, index / 2 - 1);
            index /= 2;
        }
    }

    fn siftDown(&mut self, mut index: usize) {
        let currentSize = self.data.len();
        while index * 2 <= currentSize {
            let mut childIndex = index * 2;
            if childIndex < currentSize && self.lessThan(childIndex + 1, childIndex) {
                childIndex += 1;
            }
            if !self.lessThan(childIndex, index) {
                return;
            }
            self.data.swap(index - 1, childIndex - 1);
            index = childIndex;
        }
    }

    pub fn add(&mut self, elem: T) -> bool {
        self.data.push(elem);
        self.siftUp(self.data.len());
        true
    }

    pub fn offer(&mut self, elem: T) -> bool {
        self.add(elem)
    }

    /// Takes the smallest element out of the queue.
    pub fn poll(&mut self) -> Option<T> {
        if self.data.is_empty() {
            return None;
        }
        let top = self.data.swap_remove(0);
        self.siftDown(1);
        Some(top)
    }

    /// Removes the elements for which the predicate is true, and tells if there was
    /// one.
    pub fn removeIf(&mut self, mut p: impl FnMut(&T) -> bool) -> bool {
        let previousSize = self.data.len();
        self.data.retain(|element| !p(element));
        let removed = self.data.len() != previousSize;
        if removed {
            for i in (1..=self.data.len() / 2).rev() {
                self.siftDown(i);
            }
        }
        removed
    }

    /// The place of an element that the order does not tell apart from `elem`.
    fn indexOf(&self, elem: &T) -> Option<usize> {
        self.data
            .iter()
            .position(|element| element.compareTo(elem) >= 0 && elem.compareTo(element) >= 0)
    }

    pub fn contains(&self, elem: &T) -> bool {
        self.indexOf(elem).is_some()
    }

    /// Tells if there was such an element.
    pub fn remove(&mut self, elem: &T) -> bool {
        let Some(index) = self.indexOf(elem) else {
            return false;
        };
        self.data.swap_remove(index);
        if index < self.data.len() {
            // The last element goes to one side or to the other one
            self.siftDown(index + 1);
            self.siftUp(index + 1);
        }
        true
    }
}

impl<T> Default for PriorityQueue<T> {
    fn default() -> Self {
        PriorityQueue::new()
    }
}

impl<T: fmt::Debug> fmt::Debug for PriorityQueue<T> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.data.fmt(formatter)
    }
}

impl<T: Comparable> FromIterator<T> for PriorityQueue<T> {
    fn from_iter<I: IntoIterator<Item = T>>(elements: I) -> Self {
        let mut queue = PriorityQueue::new();
        for element in elements {
            queue.add(element);
        }
        queue
    }
}

impl<T> IntoIterator for PriorityQueue<T> {
    type Item = T;
    type IntoIter = std::vec::IntoIter<T>;

    fn into_iter(self) -> Self::IntoIter {
        self.data.into_iter()
    }
}

impl<'a, T> IntoIterator for &'a PriorityQueue<T> {
    type Item = &'a T;
    type IntoIter = std::slice::Iter<'a, T>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

/// The iterator of a `PriorityQueue`.
pub struct _PriorityQueueIterator<'a, T> {
    queueRef: &'a PriorityQueue<T>,
    cursor: usize,
}

impl<'a, T> Iterator<&'a T> for _PriorityQueueIterator<'a, T> {
    fn hasNext(&self) -> bool {
        self.cursor < self.queueRef.data.len()
    }

    fn next(&mut self) -> Result<&'a T, NoSuchElementException> {
        let element = self
            .queueRef
            .data
            .get(self.cursor)
            .ok_or_else(NoSuchElementException::default)?;
        self.cursor += 1;
        Ok(element)
    }
}
