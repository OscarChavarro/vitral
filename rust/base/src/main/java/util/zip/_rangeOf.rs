use std::ops::Range;

use crate::java::lang::ArrayIndexOutOfBoundsException;

/// The range of `length` elements from `offset` of an array with `size` elements
/// (internal to this package). An error when they are not in it.
pub fn _rangeOf(size: usize, offset: i32, length: i32) -> Result<Range<usize>, ArrayIndexOutOfBoundsException> {
    match (usize::try_from(offset), usize::try_from(length)) {
        (Ok(begin), Ok(count)) if count <= size && begin <= size - count => Ok(begin..begin + count),
        _ => Err(ArrayIndexOutOfBoundsException::default()),
    }
}
