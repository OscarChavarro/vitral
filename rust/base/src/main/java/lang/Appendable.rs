use crate::java::io::{Closeable, Flushable};
use crate::java::lang::{Exception, String, StringBuilder};

/// Port of `java.lang.Appendable`, with `String` as the only `CharSequence`.
///
/// The operations return `IOException` when they fail, and
/// `append_int_int` also `IndexOutOfBoundsException` when the characters are not
/// in the text.
///
/// Rust port note: the methods with `_` are the `dynamic_cast` that `Formatter` does
/// in C++. A class that is also `Flushable` or `Closeable` defines them.
pub trait Appendable {
    fn append(&mut self, text: &String) -> Result<(), Exception>;

    /// Appends the characters of `text` from `start` to `end` (not included).
    fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception>;

    fn append_char(&mut self, ch: u8) -> Result<(), Exception>;

    fn _asStringBuilder(&self) -> Option<&StringBuilder> {
        None
    }

    fn _asFlushable(&mut self) -> Option<&mut dyn Flushable> {
        None
    }

    fn _asCloseable(&mut self) -> Option<&mut dyn Closeable> {
        None
    }
}

impl<T: Appendable + ?Sized> Appendable for &mut T {
    fn append(&mut self, text: &String) -> Result<(), Exception> {
        (**self).append(text)
    }

    fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception> {
        (**self).append_int_int(text, start, end)
    }

    fn append_char(&mut self, ch: u8) -> Result<(), Exception> {
        (**self).append_char(ch)
    }

    fn _asStringBuilder(&self) -> Option<&StringBuilder> {
        (**self)._asStringBuilder()
    }

    fn _asFlushable(&mut self) -> Option<&mut dyn Flushable> {
        (**self)._asFlushable()
    }

    fn _asCloseable(&mut self) -> Option<&mut dyn Closeable> {
        (**self)._asCloseable()
    }
}
