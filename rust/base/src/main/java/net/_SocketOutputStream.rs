use std::io::Write;
use std::sync::Arc;

use crate::java::io::{_outputStreamMethods, IOException, OutputStream};
use crate::java::net::{_SocketDescriptor, SocketException};

/// The output stream of a `Socket` (internal to `Socket`, as the package-private
/// `java.net.SocketOutputStream` of the JDK).
///
/// Rust port note: it shares the connection with its `Socket`, as `_SocketInputStream`.
/// A write that fails gives `SocketException`, as in Java, because the streams only give
/// `IOException`; C++ throws a `RuntimeException`, with the same message.
pub struct _SocketOutputStream {
    descriptorRef: Arc<_SocketDescriptor>,
}

impl _SocketOutputStream {
    pub fn new(descriptorRef: Arc<_SocketDescriptor>) -> _SocketOutputStream {
        _SocketOutputStream { descriptorRef }
    }

    /// As in Java, writing to a connection closed by the other side is an exception.
    fn send(&self, bytes: &[u8]) -> Result<(), IOException> {
        if bytes.is_empty() {
            return Ok(());
        }
        match self.descriptorRef.get() {
            Some(stream) if (&*stream).write_all(bytes).is_ok() => Ok(()),
            _ => Err(SocketException::new("socket write error").into()),
        }
    }

    pub fn write(&self, value: i32) -> Result<(), IOException> {
        self.send(&[value as u8])
    }

    pub fn write_bytes(&self, buffer: &[u8], offset: i32, length: i32) -> Result<(), IOException> {
        self.send(&buffer[offset as usize..][..length as usize])
    }

    pub fn flush(&self) -> Result<(), IOException> {
        Ok(())
    }

    pub fn close(&self) -> Result<(), IOException> {
        self.descriptorRef.close();
        Ok(())
    }
}

impl OutputStream for _SocketOutputStream {
    _outputStreamMethods!();
}
