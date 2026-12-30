use crate::java::io::{DataOutput, IOException};
use crate::java::lang::{AutoCloseable, Object, String};

/// Emulation of `java.io.ObjectOutput`: a `DataOutput` that also writes objects. A
/// `String` has a method of its own, as the other objects can not be written.
pub trait ObjectOutput: DataOutput + AutoCloseable {
    fn writeObject(&mut self, text: &String) -> Result<(), IOException>;

    /// Writes a null. Gives `NotSerializableException` for an object.
    fn writeObject_Object(&mut self, object: Option<&dyn _ClassName>) -> Result<(), IOException>;

    fn flush(&mut self) -> Result<(), IOException>;
}

/// The name of the class of an object, for the message of `NotSerializableException`.
pub trait _ClassName {
    fn _className(&self) -> &'static str;
}

impl<T: Object> _ClassName for T {
    fn _className(&self) -> &'static str {
        std::any::type_name::<T>()
    }
}
