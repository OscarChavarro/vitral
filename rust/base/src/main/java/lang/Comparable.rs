use std::cmp::Ordering;

use crate::java::lang::Double;

/// Emulation of `java.lang.Comparable`: the natural order of a class, which the
/// sorted collections and `sort` use.
///
/// Rust port note: the primitive types also have it. The one of `f32` and `f64` is the one
/// of Java `Double.compareTo`: -0.0 goes before 0.0 and NaN is the last one.
pub trait Comparable {
    /// A negative number, zero or a positive number when this object goes
    /// before, is equal to or goes after `other`.
    fn compareTo(&self, other: &Self) -> i32;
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
                /// Almost all the numbers are different, so they are compared first.
                fn compareTo(&self, other: &Self) -> i32 {
                    match self.partial_cmp(other) {
                        Some(Ordering::Less) => -1,
                        Some(Ordering::Greater) => 1,
                        _ => Double::compare(f64::from(*self), f64::from(*other)),
                    }
                }
            }
        )*
    };
}

comparableFloatingPoint!(f32, f64);
