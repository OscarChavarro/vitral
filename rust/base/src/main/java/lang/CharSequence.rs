use crate::java::lang::{String, StringIndexOutOfBoundsException};

/// Emulation of `java.lang.CharSequence`: a readable sequence of characters.
pub trait CharSequence {
    fn length(&self) -> i32;

    fn charAt(&self, index: i32) -> u8;

    /// The characters from `start` to `end` (not included).
    fn subSequence(&self, start: i32, end: i32) -> Result<String, StringIndexOutOfBoundsException>;

    fn toString(&self) -> String;
}
