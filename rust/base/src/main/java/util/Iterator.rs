use crate::java::lang::UnsupportedOperationException;
use crate::java::util::NoSuchElementException;

/// Emulation of `java.util.Iterator`. The iterators of the collections give
/// references: they are `Iterator<&E>`.
///
/// Rust port note: a loop over a collection uses its `iter`, which is the iterator
/// of Rust; this one is the result of its `iterator`. No type implements both, as
/// both have a method `next`.
pub trait Iterator<E> {
    fn hasNext(&self) -> bool;

    fn next(&mut self) -> Result<E, NoSuchElementException>;

    /// As in Java, not supported unless the iterator defines it.
    fn remove(&mut self) -> Result<(), UnsupportedOperationException> {
        Err(UnsupportedOperationException::new("remove"))
    }
}
