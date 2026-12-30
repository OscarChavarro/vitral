use std::cmp::Ordering;

use crate::java::lang::Double;

/// Emulation of `java.lang.Comparable`: the natural order of a class, which the
/// sorted collections and `sort` use.
///
/// Rust port note: the primitive types also have it (in C++ their order is
/// `operator<`).
pub trait Comparable {
    /// A negative number, zero or a positive number when this object goes
    /// before, is equal to or goes after `other`.
    fn compareTo(&self, other: &Self) -> i32;

    /// Internal to `Arrays.sort`: true when this object goes before `other`. The
    /// numbers `f32` and `f64` go there as in Java `Double.compareTo`.
    fn _isBefore(&self, other: &Self) -> bool {
        self.compareTo(other) < 0
    }
}

macro_rules! comparablePrimitive {
    ($($type:ty),*) => {
        $(
            impl Comparable for $type {
                fn compareTo(&self, other: &Self) -> i32 {
                    if self < other {
                        -1
                    } else {
                        i32::from(other < self)
                    }
                }
            }
        )*
    };
}

comparablePrimitive!(bool, i8, u8, i16, u16, i32, u32, i64, u64, isize, usize);

macro_rules! comparableFloatingPoint {
    ($($type:ty),*) => {
        $(
            impl Comparable for $type {
                fn compareTo(&self, other: &Self) -> i32 {
                    if self < other {
                        -1
                    } else {
                        i32::from(other < self)
                    }
                }

                /// Almost all the numbers are different, so they are compared first.
                fn _isBefore(&self, other: &Self) -> bool {
                    match self.partial_cmp(other) {
                        Some(Ordering::Less) => true,
                        Some(Ordering::Greater) => false,
                        _ => Double::compare(f64::from(*self), f64::from(*other)) < 0,
                    }
                }
            }
        )*
    };
}

comparableFloatingPoint!(f32, f64);
