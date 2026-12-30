use std::fmt;

use crate::java::util::{Iterator, NoSuchElementException};

const MIN_INITIAL_CAPACITY: i64 = 16;

/// Emulation of `java.util.ArrayDeque`: a queue with two ends in a circular array,
/// whose length is a power of two.
///
/// Rust port note: `peekFirst`, `peekLast`, `pollFirst` and `pollLast` of an empty
/// deque give `None`, which is the null of Java (C++ gives the default value of the
/// type).
#[derive(Clone)]
pub struct ArrayDeque<E> {
    /// The places without element are `None`; there is always one at least.
    elements: Vec<Option<E>>,
    head: i64,
    tail: i64,
}

impl<E> ArrayDeque<E> {
    pub fn new() -> ArrayDeque<E> {
        ArrayDeque::allocate(MIN_INITIAL_CAPACITY)
    }

    /// `numElements`: elements that fit without a larger array.
    pub fn new_long(numElements: i64) -> ArrayDeque<E> {
        let mut initialCapacity = MIN_INITIAL_CAPACITY;
        while initialCapacity < numElements + 1 {
            initialCapacity <<= 1;
        }
        ArrayDeque::allocate(initialCapacity)
    }

    fn allocate(numElements: i64) -> ArrayDeque<E> {
        ArrayDeque {
            elements: std::iter::repeat_with(|| None).take(numElements as usize).collect(),
            head: 0,
            tail: 0,
        }
    }

    fn mask(&self) -> i64 {
        self.elements.len() as i64 - 1
    }

    fn doubleCapacity(&mut self) {
        let n = self.elements.len();
        self.elements.rotate_left(self.head as usize);
        self.elements.resize_with(n << 1, || None);
        self.head = 0;
        self.tail = n as i64;
    }

    // Capacity operations

    pub fn size(&self) -> i64 {
        (self.tail - self.head) & self.mask()
    }

    pub fn isEmpty(&self) -> bool {
        self.head == self.tail
    }

    pub fn clear(&mut self) {
        self.elements.fill_with(|| None);
        self.head = 0;
        self.tail = 0;
    }

    // Add operations

    pub fn addFirst(&mut self, e: E) {
        self.head = (self.head - 1) & self.mask();
        self.elements[self.head as usize] = Some(e);
        if self.head == self.tail {
            self.doubleCapacity();
        }
    }

    pub fn addLast(&mut self, e: E) {
        self.elements[self.tail as usize] = Some(e);
        self.tail = (self.tail + 1) & self.mask();
        if self.tail == self.head {
            self.doubleCapacity();
        }
    }

    pub fn push(&mut self, e: E) {
        self.addFirst(e);
    }

    // Remove operations: an error when the deque is empty

    pub fn removeFirst(&mut self) -> Result<E, NoSuchElementException> {
        self.pollFirst().ok_or_else(NoSuchElementException::default)
    }

    pub fn removeLast(&mut self) -> Result<E, NoSuchElementException> {
        self.pollLast().ok_or_else(NoSuchElementException::default)
    }

    pub fn pop(&mut self) -> Result<E, NoSuchElementException> {
        self.removeFirst()
    }

    // Peek operations

    pub fn peekFirst(&self) -> Option<&E> {
        self.elements[self.head as usize].as_ref()
    }

    pub fn peekLast(&self) -> Option<&E> {
        self.elements[((self.tail - 1) & self.mask()) as usize].as_ref()
    }

    // Poll operations

    pub fn pollFirst(&mut self) -> Option<E> {
        let element = self.elements[self.head as usize].take()?;
        self.head = (self.head + 1) & self.mask();
        Some(element)
    }

    pub fn pollLast(&mut self) -> Option<E> {
        let last = (self.tail - 1) & self.mask();
        let element = self.elements[last as usize].take()?;
        self.tail = last;
        Some(element)
    }

    /// As Java `ArrayDeque.iterator`: from the first (head) to the last element.
    pub fn iterator(&self) -> _ArrayDequeIterator<'_, E> {
        _ArrayDequeIterator {
            dequeRef: self,
            cursor: 0,
        }
    }

    /// As `iterator`, for the loops of Rust.
    pub fn iter(&self) -> _ArrayDequeElements<'_, E> {
        let (end, start) = self.elements.split_at(self.head as usize);
        start.iter().chain(end).flatten()
    }
}

impl<E> Default for ArrayDeque<E> {
    fn default() -> Self {
        ArrayDeque::new()
    }
}

impl<E: fmt::Debug> fmt::Debug for ArrayDeque<E> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        formatter.debug_list().entries(self).finish()
    }
}

impl<E> FromIterator<E> for ArrayDeque<E> {
    fn from_iter<I: IntoIterator<Item = E>>(elements: I) -> Self {
        let mut deque = ArrayDeque::new();
        for element in elements {
            deque.addLast(element);
        }
        deque
    }
}

impl<E> IntoIterator for ArrayDeque<E> {
    type Item = E;
    type IntoIter = std::iter::Flatten<std::vec::IntoIter<Option<E>>>;

    fn into_iter(mut self) -> Self::IntoIter {
        self.elements.rotate_left(self.head as usize);
        self.elements.into_iter().flatten()
    }
}

impl<'a, E> IntoIterator for &'a ArrayDeque<E> {
    type Item = &'a E;
    type IntoIter = _ArrayDequeElements<'a, E>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

/// The elements of an `ArrayDeque`, for the loops of Rust.
pub type _ArrayDequeElements<'a, E> =
    std::iter::Flatten<std::iter::Chain<std::slice::Iter<'a, Option<E>>, std::slice::Iter<'a, Option<E>>>>;

/// The iterator of an `ArrayDeque`.
pub struct _ArrayDequeIterator<'a, E> {
    dequeRef: &'a ArrayDeque<E>,
    cursor: i64,
}

impl<'a, E> Iterator<&'a E> for _ArrayDequeIterator<'a, E> {
    fn hasNext(&self) -> bool {
        self.cursor < self.dequeRef.size()
    }

    fn next(&mut self) -> Result<&'a E, NoSuchElementException> {
        if !self.hasNext() {
            return Err(NoSuchElementException::default());
        }
        let index = (self.dequeRef.head + self.cursor) & self.dequeRef.mask();
        self.cursor += 1;
        self.dequeRef.elements[index as usize]
            .as_ref()
            .ok_or_else(NoSuchElementException::default)
    }
}
