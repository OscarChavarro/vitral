use std::io::{ErrorKind, Read};
use std::sync::Arc;

use crate::java::io::{_inputStreamMethods, IOException, InputStream};
use crate::java::net::{_SocketDescriptor, SocketTimeoutException};

/// The input stream of a `Socket` (internal to `Socket`, as the package-private
/// `java.net.SocketInputStream` of the JDK).
///
/// Rust port note: it shares the connection with its `Socket`. Closing it closes the
/// socket, as in Java; in C++ it only closes the descriptor.
pub struct _SocketInputStream {
    descriptorRef: Arc<_SocketDescriptor>,
}

impl _SocketInputStream {
    pub fn new(descriptorRef: Arc<_SocketDescriptor>) -> _SocketInputStream {
        _SocketInputStream { descriptorRef }
    }

    /// The next bytes: again after a signal, and -1 at the end of the stream, after an
    /// error, or when the socket is closed. Gives `SocketTimeoutException` when the time
    /// of `Socket::setSoTimeout` ends.
    fn receive(&self, bytes: &mut [u8]) -> Result<i32, IOException> {
        let Some(stream) = self.descriptorRef.get() else {
            return Ok(-1);
        };
        loop {
            match (&*stream).read(bytes) {
                Ok(count) if count > 0 => return Ok(count as i32),
                Ok(_) => return Ok(-1),
                Err(error) => match error.kind() {
                    ErrorKind::Interrupted => {}
                    ErrorKind::WouldBlock | ErrorKind::TimedOut => {
                        return Err(SocketTimeoutException::new("Read timed out").into());
                    }
                    _ => return Ok(-1),
                },
            }
        }
    }

    pub fn read(&self) -> Result<i32, IOException> {
        let mut byte = [0];
        let count = self.receive(&mut byte)?;
        Ok(if count <= 0 { -1 } else { i32::from(byte[0]) })
    }

    pub fn read_bytes(&self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self.receive(&mut buffer[offset as usize..][..length as usize])
    }

    pub fn close(&self) -> Result<(), IOException> {
        self.descriptorRef.close();
        Ok(())
    }
}

impl InputStream for _SocketInputStream {
    _inputStreamMethods!();
}
