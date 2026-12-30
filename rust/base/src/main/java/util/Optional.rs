use crate::java::lang::Object;
use crate::java::util::{NoSuchElementException, Objects};

/// Emulation of `java.util.Optional`: a value or nothing. Its methods do not change
/// it; another one is assigned instead.
///
/// Rust port notes: it is the `Option` of Rust with the methods of Java, and each
/// one converts to the other with `into`. A value can not be null, so `of` has no
/// error and `ofNullable` takes an `Option`. The methods that give the value by copy
/// in C++ take it out of the optional.
#[derive(Clone, Debug, PartialEq)]
pub struct Optional<T> {
    value: Option<T>,
}

impl<T> Optional<T> {
    pub const fn empty() -> Optional<T> {
        Optional { value: None }
    }

    pub fn of(value: T) -> Optional<T> {
        Optional { value: Some(value) }
    }

    pub fn ofNullable(value: Option<T>) -> Optional<T> {
        Optional { value }
    }

    pub fn isPresent(&self) -> bool {
        self.value.is_some()
    }

    pub fn isEmpty(&self) -> bool {
        self.value.is_none()
    }

    /// An error when there is no value.
    pub fn get(&self) -> Result<&T, NoSuchElementException> {
        self.value
            .as_ref()
            .ok_or_else(|| NoSuchElementException::new("No value present"))
    }

    /// An error when there is no value.
    pub fn get_mut(&mut self) -> Result<&mut T, NoSuchElementException> {
        self.value
            .as_mut()
            .ok_or_else(|| NoSuchElementException::new("No value present"))
    }

    /// An error when there is no value.
    pub fn orElseThrow(&self) -> Result<&T, NoSuchElementException> {
        self.get()
    }

    pub fn orElse(self, other: T) -> T {
        self.value.unwrap_or(other)
    }

    /// `supplier`: called only without a value.
    pub fn orElseGet(self, supplier: impl FnOnce() -> T) -> T {
        self.value.unwrap_or_else(supplier)
    }

    pub fn ifPresent(&self, action: impl FnOnce(&T)) {
        if let Some(value) = &self.value {
            action(value);
        }
    }

    /// `emptyAction`: called without a value.
    pub fn ifPresentOrElse(&self, action: impl FnOnce(&T), emptyAction: impl FnOnce()) {
        match &self.value {
            Some(value) => action(value),
            None => emptyAction(),
        }
    }

    /// This value when the predicate is true for it, or an empty optional.
    pub fn filter(self, predicate: impl FnOnce(&T) -> bool) -> Optional<T> {
        Optional {
            value: self.value.filter(predicate),
        }
    }

    /// The result of the function for the value, or an empty optional without a
    /// value. A function whose result may be null gives an `Option`.
    pub fn map<R, O: Into<Option<R>>>(&self, mapper: impl FnOnce(&T) -> O) -> Optional<R> {
        Optional {
            value: self.value.as_ref().and_then(|value| mapper(value).into()),
        }
    }
}

impl<T: Object> Object for Optional<T> {
    fn equals(&self, other: &Self) -> bool {
        match (&self.value, &other.value) {
            (Some(a), Some(b)) => Objects::equals(a, b),
            (None, None) => true,
            _ => false,
        }
    }

    /// The hash of the value, or 0 when there is none.
    fn hashCode(&self) -> i32 {
        self.value.as_ref().map_or(0, Objects::hashCode)
    }
}

impl<T> Default for Optional<T> {
    fn default() -> Self {
        Optional::empty()
    }
}

impl<T> From<Option<T>> for Optional<T> {
    fn from(value: Option<T>) -> Self {
        Optional { value }
    }
}

impl<T> From<Optional<T>> for Option<T> {
    fn from(optional: Optional<T>) -> Self {
        optional.value
    }
}
