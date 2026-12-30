use crate::java::lang::System;

/// Emulation of the static helpers of `java.lang.Boolean`.
pub struct Boolean;

impl Boolean {
    /// True if the system property `name` (see `System::setProperty`) exists and
    /// is "true", ignoring case.
    pub fn getBoolean(name: impl AsRef<[u8]>) -> bool {
        System::getProperty(name).equalsIgnoreCase("true")
    }
}
