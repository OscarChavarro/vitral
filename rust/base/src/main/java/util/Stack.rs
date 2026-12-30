use std::fmt;

use crate::java::lang::{ArrayIndexOutOfBoundsException, IndexOutOfBoundsException, Object};
use crate::java::util::{_ArrayListIterator, ArrayList, Collection, EmptyStackException, List, Objects};

/// Emulation of `java.util.Stack`: a list whose last element is the top.
///
/// Rust port note: as in C++, it has an `ArrayList` inside (Java: it extends
/// `Vector`).
#[derive(Clone)]
pub struct Stack<E> {
    elements: ArrayList<E>,
}

fn outOfRange(index: i64) -> ArrayIndexOutOfBoundsException {
    ArrayIndexOutOfBoundsException::new(format!("Array index out of range: {index}"))
}

impl<E> Stack<E> {
    pub fn new() -> Stack<E> {
        Stack {
            elements: ArrayList::new(),
        }
    }

    pub fn size(&self) -> i64 {
        self.elements.size()
    }

    pub fn isEmpty(&self) -> bool {
        self.elements.isEmpty()
    }

    pub fn contains(&self, element: &E) -> bool
    where
        E: Object,
    {
        self.elements.contains(element)
    }

    pub fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        self.elements.clone()
    }

    /// An error when the index is not in the stack, as all the methods with an index.
    pub fn get(&self, index: i64) -> Result<&E, ArrayIndexOutOfBoundsException> {
        self.elements.get(index).map_err(|_| outOfRange(index))
    }

    pub fn get_mut(&mut self, index: i64) -> Result<&mut E, ArrayIndexOutOfBoundsException> {
        self.elements.get_mut(index).map_err(|_| outOfRange(index))
    }

    pub fn set(&mut self, index: i64, element: E) -> Result<E, ArrayIndexOutOfBoundsException> {
        self.elements.set(index, element).map_err(|_| outOfRange(index))
    }

    pub fn add(&mut self, element: E) -> bool {
        self.elements.add(element)
    }

    pub fn remove(&mut self, index: i64) -> Result<E, ArrayIndexOutOfBoundsException> {
        self.elements.remove(index).map_err(|_| outOfRange(index))
    }

    pub fn clear(&mut self) {
        self.elements.clear();
    }

    /// The elements from the bottom to the top.
    pub fn iterator(&self) -> _ArrayListIterator<'_, E> {
        self.elements.iterator()
    }

    pub fn iter(&self) -> std::slice::Iter<'_, E> {
        self.elements.iter()
    }

    /// Adds the element at the top, and gives it.
    pub fn push(&mut self, element: E) -> &E {
        self.elements.add(element);
        &self.elements[self.elements.size() - 1]
    }

    /// Removes the element of the top. An error when the stack is empty.
    pub fn pop(&mut self) -> Result<E, EmptyStackException> {
        let top = self.elements.size() - 1;
        self.elements.remove(top).map_err(|_| EmptyStackException::default())
    }

    /// The element of the top. An error when the stack is empty.
    pub fn peek(&self) -> Result<&E, EmptyStackException> {
        let top = self.elements.size() - 1;
        self.elements.get(top).map_err(|_| EmptyStackException::default())
    }

    pub fn peek_mut(&mut self) -> Result<&mut E, EmptyStackException> {
        let top = self.elements.size() - 1;
        self.elements.get_mut(top).map_err(|_| EmptyStackException::default())
    }

    pub fn empty(&self) -> bool {
        self.elements.isEmpty()
    }

    /// The distance from the top (1 is the top) of the nearest element equal to the
    /// given one, or -1.
    pub fn search(&self, element: &E) -> i64
    where
        E: Object,
    {
        self.elements
            .iter()
            .rev()
            .position(|other| Objects::equals(other, element))
            .map_or(-1, |index| index as i64 + 1)
    }
}

impl<E> Collection<E> for Stack<E> {
    fn size(&self) -> i64 {
        Stack::size(self)
    }

    fn isEmpty(&self) -> bool {
        Stack::isEmpty(self)
    }

    fn contains(&self, element: &E) -> bool
    where
        E: Object,
    {
        Stack::contains(self, element)
    }

    fn toArray(&self) -> ArrayList<E>
    where
        E: Clone,
    {
        Stack::toArray(self)
    }
}

impl<E> List<E> for Stack<E> {
    fn get(&self, index: i64) -> Result<&E, IndexOutOfBoundsException> {
        Ok(Stack::get(self, index)?)
    }

    fn get_mut(&mut self, index: i64) -> Result<&mut E, IndexOutOfBoundsException> {
        Ok(Stack::get_mut(self, index)?)
    }

    fn set(&mut self, index: i64, element: E) -> Result<E, IndexOutOfBoundsException> {
        Ok(Stack::set(self, index, element)?)
    }

    fn add(&mut self, element: E) -> bool {
        Stack::add(self, element)
    }

    fn remove(&mut self, index: i64) -> Result<E, IndexOutOfBoundsException> {
        Ok(Stack::remove(self, index)?)
    }

    fn clear(&mut self) {
        Stack::clear(self);
    }
}

impl<E> Default for Stack<E> {
    fn default() -> Self {
        Stack::new()
    }
}

impl<E: fmt::Debug> fmt::Debug for Stack<E> {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        self.elements.fmt(formatter)
    }
}

impl<E> FromIterator<E> for Stack<E> {
    fn from_iter<I: IntoIterator<Item = E>>(elements: I) -> Self {
        Stack {
            elements: elements.into_iter().collect(),
        }
    }
}

impl<E> IntoIterator for Stack<E> {
    type Item = E;
    type IntoIter = std::vec::IntoIter<E>;

    fn into_iter(self) -> Self::IntoIter {
        self.elements.into_iter()
    }
}

impl<'a, E> IntoIterator for &'a Stack<E> {
    type Item = &'a E;
    type IntoIter = std::slice::Iter<'a, E>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}
