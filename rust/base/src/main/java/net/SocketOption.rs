use std::marker::PhantomData;

use crate::java::lang::String;

/// Emulation of `java.net.SocketOption`: an option of a socket, whose value is of type
/// `T`. As in Java, the standard ones are the constants of `StandardSocketOptions`, and an
/// option is only equal to itself.
pub struct SocketOption<T> {
    textRef: &'static str,
    valueType: PhantomData<fn() -> T>,
}

impl<T> SocketOption<T> {
    pub const fn new(name: &'static str) -> SocketOption<T> {
        SocketOption {
            textRef: name,
            valueType: PhantomData,
        }
    }

    pub fn name(&self) -> String {
        String::from(self.textRef)
    }
}
