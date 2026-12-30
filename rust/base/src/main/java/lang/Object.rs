use std::rc::Rc;
use std::sync::Arc;

use crate::java::lang::{Comparable, Double, Float};

/// Emulation of `java.lang.Object`: the equality and the hash that the
/// collections use for their elements and keys.
///
/// Rust port note: in C++ these are the overloads of `Objects::equals` and
/// `Objects::hashCode`. As there, an object of a class that does not
/// declare `equals` is only equal to itself, the shared pointers are compared by
/// identity (a reference of Java without `equals`), and the numbers as the Java
/// class that boxes them. A class used as a key must declare both methods.
/// `dispose` is the `Drop` of Rust.
pub trait Object {
    fn equals(&self, other: &Self) -> bool {
        std::ptr::eq(self, other)
    }

    fn hashCode(&self) -> i32 {
        _identityHashCode((self as *const Self).cast::<()>() as usize)
    }

    /// Internal to `HashMap`: the order of the keys with the same hash, or `None`
    /// for the types without one.
    fn _compareKeys(&self, _other: &Self) -> Option<i32> {
        None
    }
}

/// An identity hash, from an address. The lowest bits, equal in all the
/// addresses, are dropped.
fn _identityHashCode(address: usize) -> i32 {
    ((address >> 4) as i64).hashCode()
}

macro_rules! boxedInteger {
    ($($type:ty),*) => {
        $(
            impl Object for $type {
                fn equals(&self, other: &Self) -> bool {
                    self == other
                }

                fn hashCode(&self) -> i32 {
                    *self as i32
                }

                fn _compareKeys(&self, other: &Self) -> Option<i32> {
                    Some(self.compareTo(other))
                }
            }
        )*
    };
}

boxedInteger!(i8, u8, i16, u16, i32, u32);

macro_rules! boxedLong {
    ($($type:ty),*) => {
        $(
            impl Object for $type {
                fn equals(&self, other: &Self) -> bool {
                    self == other
                }

                fn hashCode(&self) -> i32 {
                    let value = *self as u64;
                    (value ^ (value >> 32)) as i32
                }

                fn _compareKeys(&self, other: &Self) -> Option<i32> {
                    Some(self.compareTo(other))
                }
            }
        )*
    };
}

boxedLong!(i64, u64, isize, usize);

impl Object for bool {
    fn equals(&self, other: &Self) -> bool {
        self == other
    }

    fn hashCode(&self) -> i32 {
        if *self { 1231 } else { 1237 }
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(self.compareTo(other))
    }
}

impl Object for f32 {
    /// As Java `Float.equals`: NaN is equal to NaN, and 0.0 is not equal to -0.0.
    fn equals(&self, other: &Self) -> bool {
        Float::floatToIntBits(*self) == Float::floatToIntBits(*other)
    }

    fn hashCode(&self) -> i32 {
        Float::floatToIntBits(*self)
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(Double::compare(f64::from(*self), f64::from(*other)))
    }
}

impl Object for f64 {
    /// As Java `Double.equals`: NaN is equal to NaN, and 0.0 is not equal to -0.0.
    fn equals(&self, other: &Self) -> bool {
        Double::doubleToLongBits(*self) == Double::doubleToLongBits(*other)
    }

    fn hashCode(&self) -> i32 {
        Double::doubleToLongBits(*self).hashCode()
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(Double::compare(*self, *other))
    }
}

impl<T: ?Sized> Object for Rc<T> {
    fn equals(&self, other: &Self) -> bool {
        Rc::ptr_eq(self, other)
    }

    fn hashCode(&self) -> i32 {
        _identityHashCode(Rc::as_ptr(self).cast::<()>() as usize)
    }
}

impl<T: ?Sized> Object for Arc<T> {
    fn equals(&self, other: &Self) -> bool {
        Arc::ptr_eq(self, other)
    }

    fn hashCode(&self) -> i32 {
        _identityHashCode(Arc::as_ptr(self).cast::<()>() as usize)
    }
}
