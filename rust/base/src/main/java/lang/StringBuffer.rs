use std::sync::{Mutex, MutexGuard, PoisonError};

use crate::java::lang::{
    _Appended, Appendable, CharSequence, Exception, IndexOutOfBoundsException, String, StringBuilder,
    StringIndexOutOfBoundsException,
};

/// Emulation of `java.lang.StringBuffer`: a `StringBuilder` that several threads can
/// use at the same time, as each method runs alone.
///
/// Rust port note: the lock of C++ is the `Mutex` that has the builder.
#[derive(Default)]
pub struct StringBuffer {
    builder: Mutex<StringBuilder>,
}

impl StringBuffer {
    pub fn new() -> StringBuffer {
        StringBuffer {
            builder: Mutex::new(StringBuilder::new()),
        }
    }

    pub fn new_String(text: impl AsRef<[u8]>) -> StringBuffer {
        StringBuffer {
            builder: Mutex::new(StringBuilder::new_String(text)),
        }
    }

    fn lock(&self) -> MutexGuard<'_, StringBuilder> {
        self.builder.lock().unwrap_or_else(PoisonError::into_inner)
    }

    pub fn length(&self) -> i32 {
        self.lock().length()
    }

    /// An error when the index is not in the text.
    pub fn charAt(&self, index: i32) -> Result<u8, StringIndexOutOfBoundsException> {
        let builder = self.lock();
        let count = builder.length();
        if index < 0 || index >= count {
            return Err(StringIndexOutOfBoundsException::new(format!(
                "index {index}, length {count}"
            )));
        }
        Ok(builder.charAt(index))
    }

    pub fn subSequence(&self, start: i32, end: i32) -> Result<String, StringIndexOutOfBoundsException> {
        // The copy is taken with the lock, and its range is checked without it
        StringBuilder::new_String(self.toString()).subSequence(start, end)
    }

    /// An error when `newLength` is negative.
    pub fn setLength(&self, newLength: i32) -> Result<(), StringIndexOutOfBoundsException> {
        self.lock()
            .setLength(newLength)
            .map_err(|_| StringIndexOutOfBoundsException::new_int(newLength))
    }

    /// Appends a text, a character, a number (a `double` as Java writes it) or a
    /// `boolean`.
    pub fn append(&self, value: impl _Appended) -> &StringBuffer {
        self.lock().append(value);
        self
    }

    /// Appends the characters of `text` from `start` to `end` (not included).
    pub fn append_int_int(
        &self,
        text: &String,
        start: i32,
        end: i32,
    ) -> Result<&StringBuffer, IndexOutOfBoundsException> {
        self.lock().append_int_int(text, start, end)?;
        Ok(self)
    }

    pub fn toString(&self) -> String {
        self.lock().toString()
    }
}

impl CharSequence for StringBuffer {
    fn length(&self) -> i32 {
        StringBuffer::length(self)
    }

    /// Panics when the index is not in the text, as this method has no error.
    fn charAt(&self, index: i32) -> u8 {
        StringBuffer::charAt(self, index).unwrap_or_else(|problem| panic!("{problem}"))
    }

    fn subSequence(&self, start: i32, end: i32) -> Result<String, StringIndexOutOfBoundsException> {
        StringBuffer::subSequence(self, start, end)
    }

    fn toString(&self) -> String {
        StringBuffer::toString(self)
    }
}

impl Appendable for StringBuffer {
    fn append(&mut self, text: &String) -> Result<(), Exception> {
        StringBuffer::append(self, text);
        Ok(())
    }

    fn append_int_int(&mut self, text: &String, start: i32, end: i32) -> Result<(), Exception> {
        StringBuffer::append_int_int(self, text, start, end)?;
        Ok(())
    }

    fn append_char(&mut self, ch: u8) -> Result<(), Exception> {
        StringBuffer::append(self, ch);
        Ok(())
    }
}
