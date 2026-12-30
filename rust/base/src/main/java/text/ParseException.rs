use crate::java::lang::{Exception, Throwable, ThrowableType};
use crate::throwable;

throwable!(
    /// Emulation of `java.text.ParseException`. It is made with `new_int`.
    ParseException, "java.text.ParseException", Exception, Throwable
);

impl ParseException {
    /// `errorOffset`: the place of the text where the error is.
    pub fn new_int(message: impl AsRef<[u8]>, errorOffset: i32) -> ParseException {
        let mut exception = ParseException::new(message);
        exception.0._setDetail(errorOffset);
        exception
    }

    /// The place of the text where the error is.
    pub fn getErrorOffset(&self) -> i32 {
        self._asThrowable()._getDetail::<i32>().copied().unwrap_or(0)
    }
}
