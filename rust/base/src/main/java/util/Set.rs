use crate::java::util::Collection;

/// Emulation of `java.util.Set`: a collection without equal elements.
pub trait Set<E>: Collection<E> {
    /// True if the element was not present before.
    fn add(&mut self, element: E) -> bool;

    /// True if the element was present.
    fn remove(&mut self, element: &E) -> bool;

    fn clear(&mut self);
}
