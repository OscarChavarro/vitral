use crate::java::lang::{IllegalArgumentException, IndexOutOfBoundsException};
use crate::java::util::{ArrayList, Comparator, Objects};

/// Emulation of `java.util.Collections`: static operations on lists.
pub struct Collections;

impl Collections {
    /// Emulation of `Collections.swap(List, int, int)`: exchanges the elements
    /// at positions `i` and `j` of the list. An error when one of them is not in the
    /// list.
    pub fn swap<T>(list: &mut ArrayList<T>, i: i64, j: i64) -> Result<(), IndexOutOfBoundsException> {
        let first = Objects::checkIndex(i, list.size())?;
        let second = Objects::checkIndex(j, list.size())?;
        list._asMutSlice().swap(first as usize, second as usize);
        Ok(())
    }

    /// Emulation of `Collections.sort(List, Comparator)`: stable sort, see
    /// `ArrayList::sort`.
    pub fn sort<T>(list: &mut ArrayList<T>, comparator: impl Comparator<T>) {
        list.sort(comparator);
    }

    /// Emulation of `Collections.reverse(List)`.
    pub fn reverse<T>(list: &mut ArrayList<T>) {
        list._asMutSlice().reverse();
    }

    /// Emulation of `Collections.nCopies(int, T)`. The JDK list is immutable;
    /// here it is returned by value, so the caller gets its own copy, as
    /// `new ArrayList<>(Collections.nCopies(n, value))` in Java. An error when `n` is
    /// negative, as Java.
    pub fn nCopies<T: Clone>(n: i64, value: T) -> Result<ArrayList<T>, IllegalArgumentException> {
        if n < 0 {
            return Err(IllegalArgumentException::new(format!("List length = {n}")));
        }
        Ok(ArrayList::from(vec![value; n as usize]))
    }
}
