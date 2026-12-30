use crate::java::lang::IndexOutOfBoundsException;
use crate::java::util::Collection;

/// Emulation of `java.util.List`.
pub trait List<E>: Collection<E> {
    fn get(&self, index: i64) -> Result<&E, IndexOutOfBoundsException>;

    fn get_mut(&mut self, index: i64) -> Result<&mut E, IndexOutOfBoundsException>;

    /// Replaces an element and gives the previous one.
    fn set(&mut self, index: i64, element: E) -> Result<E, IndexOutOfBoundsException>;

    fn add(&mut self, element: E) -> bool;

    /// Takes the element at `index` out of the list.
    fn remove(&mut self, index: i64) -> Result<E, IndexOutOfBoundsException>;

    fn clear(&mut self);
}
