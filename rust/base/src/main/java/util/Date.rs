use crate::java::lang::{Comparable, Object, System};

/// Emulation of `java.util.Date`: an instant, in milliseconds since the start of 1970
/// (UTC).
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Date {
    time: i64,
}

impl Date {
    /// The present instant.
    pub fn new() -> Date {
        Date::new_long(System::currentTimeMillis())
    }

    pub const fn new_long(time: i64) -> Date {
        Date { time }
    }

    pub fn getTime(&self) -> i64 {
        self.time
    }

    pub fn setTime(&mut self, time: i64) {
        self.time = time;
    }

    pub fn before(&self, other: &Date) -> bool {
        self.time < other.time
    }

    pub fn after(&self, other: &Date) -> bool {
        self.time > other.time
    }

    /// -1, 0 or 1 when this instant is before, equal to or after the other.
    pub fn compareTo(&self, other: &Date) -> i32 {
        self.time.compareTo(&other.time)
    }

    pub fn equals(&self, other: &Date) -> bool {
        self.time == other.time
    }

    pub fn hashCode(&self) -> i32 {
        self.time.hashCode()
    }
}

impl Object for Date {
    fn equals(&self, other: &Self) -> bool {
        Date::equals(self, other)
    }

    fn hashCode(&self) -> i32 {
        Date::hashCode(self)
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(Date::compareTo(self, other))
    }
}

impl Comparable for Date {
    fn compareTo(&self, other: &Self) -> i32 {
        Date::compareTo(self, other)
    }
}
