use std::marker::PhantomData;

use crate::java::lang::Comparable;

/// Emulation of `java.util.Comparator`: a total order over the elements of a
/// collection. A closure that returns an `i32` with the same convention, or a
/// `bool` that tells if the first argument goes before the second one, is also a
/// comparator.
pub trait Comparator<T: ?Sized> {
    /// A negative number, zero or a positive number when `a` goes before, is
    /// equivalent to or goes after `b`.
    fn compare(&self, a: &T, b: &T) -> i32;

    /// Internal to the sorts: `compare(a, b) < 0`.
    fn _goesBefore(&self, a: &T, b: &T) -> bool {
        self.compare(a, b) < 0
    }
}

/// The result of a closure used as a comparator.
pub trait _Comparison: Sized {
    fn _isNegative(&self) -> bool;

    /// `reversed`: the result for the arguments in the other order.
    fn _toInt(self, reversed: impl FnOnce() -> Self) -> i32;
}

impl _Comparison for i32 {
    fn _isNegative(&self) -> bool {
        *self < 0
    }

    fn _toInt(self, _reversed: impl FnOnce() -> Self) -> i32 {
        self
    }
}

impl _Comparison for bool {
    fn _isNegative(&self) -> bool {
        *self
    }

    /// Only the other order tells an equivalent argument apart from one that goes
    /// after.
    fn _toInt(self, reversed: impl FnOnce() -> Self) -> i32 {
        if self { -1 } else { i32::from(reversed()) }
    }
}

impl<T: ?Sized, R: _Comparison, F: Fn(&T, &T) -> R> Comparator<T> for F {
    fn compare(&self, a: &T, b: &T) -> i32 {
        self(a, b)._toInt(|| self(b, a))
    }

    fn _goesBefore(&self, a: &T, b: &T) -> bool {
        self(a, b)._isNegative()
    }
}

/// Emulation of `java.util.Comparator.naturalOrder()` (internal to the
/// collections, used by `sort_null`).
pub struct _NaturalOrderComparator<T: ?Sized>(PhantomData<fn(&T)>);

impl<T: ?Sized> _NaturalOrderComparator<T> {
    pub fn new() -> Self {
        Self(PhantomData)
    }
}

impl<T: ?Sized> Clone for _NaturalOrderComparator<T> {
    fn clone(&self) -> Self {
        Self::new()
    }
}

impl<T: Comparable + ?Sized> Comparator<T> for _NaturalOrderComparator<T> {
    fn compare(&self, a: &T, b: &T) -> i32 {
        a.compareTo(b).signum()
    }
}
