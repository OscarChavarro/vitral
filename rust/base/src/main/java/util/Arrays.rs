use crate::java::lang::{ArrayIndexOutOfBoundsException, Comparable, IllegalArgumentException, RuntimeException};
use crate::java::util::{Comparator, TimSort};

/// A smaller range is sorted by insertion, as in the JDK.
const INSERTION_SORT_THRESHOLD: usize = 44;

/// Emulation of `java.util.Arrays`: static operations on arrays.
///
/// Rust port note: an array is a slice, which knows its length, so also an index over
/// the end is an error, as in Java (C++ can not find it).
pub struct Arrays;

/// The elements of the range. An error `IllegalArgumentException` when `fromIndex >
/// toIndex`, and `ArrayIndexOutOfBoundsException` when one of them is not in the
/// array.
fn checkRange<T>(array: &mut [T], fromIndex: i64, toIndex: i64) -> Result<&mut [T], RuntimeException> {
    if fromIndex > toIndex {
        return Err(IllegalArgumentException::new(format!("fromIndex({fromIndex}) > toIndex({toIndex})")).into());
    }
    if fromIndex < 0 || toIndex > array.len() as i64 {
        let index = if fromIndex < 0 { fromIndex } else { toIndex };
        return Err(ArrayIndexOutOfBoundsException::new(format!("Array index out of range: {index}")).into());
    }
    Ok(&mut array[fromIndex as usize..toIndex as usize])
}

fn insertionSort<T: Comparable>(elements: &mut [T]) {
    for i in 1..elements.len() {
        let mut j = i;
        while j > 0 && elements[i].compareTo(&elements[j - 1]) < 0 {
            j -= 1;
        }
        elements[j..=i].rotate_right(1);
    }
}

/// A stable merge: the first half goes to the buffer, and an element of the second
/// one goes before only when it is strictly smaller.
///
/// The elements are exchanged with the ones of the buffer, whose content does not
/// matter, so none is copied.
fn mergeSort<T: Comparable>(elements: &mut [T], buffer: &mut [T]) {
    let count = elements.len();
    if count < INSERTION_SORT_THRESHOLD {
        insertionSort(elements);
        return;
    }
    let middle = count / 2;
    mergeSort(&mut elements[..middle], buffer);
    mergeSort(&mut elements[middle..], buffer);
    if elements[middle].compareTo(&elements[middle - 1]) >= 0 {
        return;
    }
    elements[..middle].swap_with_slice(&mut buffer[..middle]);
    let mut left = 0;
    let mut right = middle;
    let mut target = 0;
    while left < middle && right < count {
        if elements[right].compareTo(&buffer[left]) < 0 {
            elements.swap(target, right);
            right += 1;
        } else {
            std::mem::swap(&mut elements[target], &mut buffer[left]);
            left += 1;
        }
        target += 1;
    }
    let remaining = middle - left;
    elements[target..target + remaining].swap_with_slice(&mut buffer[left..middle]);
}

impl Arrays {
    /// Sorts the elements from `fromIndex` to `toIndex`, without the last one, in
    /// ascending order: the primitive types by their value, with -0.0 before 0.0
    /// and NaN at the end, as Java `Double.compareTo`; the objects with their
    /// `compareTo`, and the equal ones keep their order.
    ///
    /// Errors: `IllegalArgumentException` when `fromIndex > toIndex`, and
    /// `ArrayIndexOutOfBoundsException` when one of them is not in the array.
    pub fn sort<T: Comparable + Clone>(array: &mut [T], fromIndex: i64, toIndex: i64) -> Result<(), RuntimeException> {
        let elements = checkRange(array, fromIndex, toIndex)?;
        if elements.len() < INSERTION_SORT_THRESHOLD {
            insertionSort(elements);
        } else {
            let mut buffer = elements[..elements.len() / 2].to_vec();
            mergeSort(elements, &mut buffer);
        }
        Ok(())
    }

    /// As `sort`, with the order of `comparator`, as the one of `ArrayList::sort`.
    /// Stable, as in Java. Also an `IllegalArgumentException` when the comparator is
    /// not consistent and it makes the merge impossible.
    pub fn sort_Comparator<T>(
        array: &mut [T],
        fromIndex: i64,
        toIndex: i64,
        comparator: impl Comparator<T>,
    ) -> Result<(), RuntimeException> {
        Ok(TimSort::sort(checkRange(array, fromIndex, toIndex)?, &comparator)?)
    }

    /// `sort` with a null comparator, which is the natural order.
    pub fn sort_null<T: Comparable + Clone>(
        array: &mut [T],
        fromIndex: i64,
        toIndex: i64,
    ) -> Result<(), RuntimeException> {
        Arrays::sort(array, fromIndex, toIndex)
    }

    /// The same errors as `sort`.
    pub fn fill<T: Clone>(array: &mut [T], fromIndex: i64, toIndex: i64, value: T) -> Result<(), RuntimeException> {
        checkRange(array, fromIndex, toIndex)?.fill(value);
        Ok(())
    }
}
