use crate::java::lang::{IndexOutOfBoundsException, Object};

/// Emulation of `java.util.Objects`. The rules of each type are in the trait
/// `Object`.
pub struct Objects;

impl Objects {
    pub fn equals<T: Object + ?Sized>(a: &T, b: &T) -> bool {
        a.equals(b)
    }

    pub fn hashCode<T: Object + ?Sized>(a: &T) -> i32 {
        a.hashCode()
    }

    /// As Java `Objects.checkIndex`: `index`, or an error when `index < 0` or
    /// `index >= length`.
    pub fn checkIndex(index: i64, length: i64) -> Result<i64, IndexOutOfBoundsException> {
        // One comparison: a negative index is a very large unsigned one
        if index as u64 >= length as u64 {
            return Err(outOfBounds(index, length));
        }
        Ok(index)
    }
}

#[cold]
fn outOfBounds(index: i64, length: i64) -> IndexOutOfBoundsException {
    IndexOutOfBoundsException::new(format!("Index {index} out of bounds for length {length}"))
}
