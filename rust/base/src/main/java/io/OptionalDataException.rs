use crate::java::io::{IOException, ObjectStreamException};
use crate::java::lang::{Exception, Throwable, ThrowableType};
use crate::throwable;

throwable!(
    /// Emulation of `java.io.OptionalDataException`: an object was asked for, and the
    /// stream has primitive values or no more data. It is made with `new_int` or
    /// `new_boolean`.
    OptionalDataException, "java.io.OptionalDataException", ObjectStreamException, IOException, Exception, Throwable
);

struct Detail {
    length: i32,
    eof: bool,
}

impl OptionalDataException {
    pub fn new_int(length: i32) -> OptionalDataException {
        OptionalDataException::withDetail(Detail { length, eof: false })
    }

    pub fn new_boolean(eof: bool) -> OptionalDataException {
        OptionalDataException::withDetail(Detail { length: 0, eof })
    }

    fn withDetail(detail: Detail) -> OptionalDataException {
        let mut exception = OptionalDataException::default();
        exception.0._setDetail(detail);
        exception
    }

    /// The bytes of primitive values that can be read now.
    pub fn getLength(&self) -> i32 {
        self._asThrowable()
            ._getDetail::<Detail>()
            .map_or(0, |detail| detail.length)
    }

    /// Whether there is no more data in this part of the stream.
    pub fn isEof(&self) -> bool {
        self._asThrowable()
            ._getDetail::<Detail>()
            .is_some_and(|detail| detail.eof)
    }
}
