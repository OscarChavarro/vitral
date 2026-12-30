use crate::java::lang::Object;
use crate::java::util::ArrayList;

/// Emulation of `java.util.Collection`.
///
/// Rust port note: the methods that compare elements ask for the equality of
/// `Object`, so that a list of other elements can exist.
pub trait Collection<E> {
    fn size(&self) -> i64;

    fn isEmpty(&self) -> bool;

    fn contains(&self, element: &E) -> bool
    where
        E: Object;

    fn toArray(&self) -> ArrayList<E>
    where
        E: Clone;
}
