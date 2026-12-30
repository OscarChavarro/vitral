use crate::java::lang::{Exception, IndexOutOfBoundsException, RuntimeException, Throwable};
use crate::throwable;

throwable!(
    /// Emulation of `java.lang.StringIndexOutOfBoundsException`: an index or a range
    /// is not in a text.
    StringIndexOutOfBoundsException, "java.lang.StringIndexOutOfBoundsException", IndexOutOfBoundsException, RuntimeException, Exception, Throwable
);

impl StringIndexOutOfBoundsException {
    pub fn new_int(index: i32) -> StringIndexOutOfBoundsException {
        StringIndexOutOfBoundsException::new(format!("String index out of range: {index}"))
    }
}
