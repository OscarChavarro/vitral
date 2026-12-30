use std::net::{Shutdown, TcpStream};
use std::sync::Arc;
use std::time::Duration;

use crate::java::net::{_SocketDescriptor, _SocketInputStream, _SocketOutputStream};

/// Emulation of `java.net.Socket`: a TCP connection.
///
/// As in C++, the constructor gives a closed socket when there is no connection (Java
/// throws `ConnectException` or `UnknownHostException`).
///
/// Rust port note: the methods take `&self`, so a thread can read while another one
/// writes, changes the time limit or closes the socket, which ends the operations that
/// wait. The streams are objects that share the connection, and not references to parts of
/// the socket: they can be given to another stream or to another thread. The connection is
/// closed when the socket is dropped, also for its streams.
pub struct Socket {
    descriptorRef: Arc<_SocketDescriptor>,
}

impl Socket {
    pub fn new(host: impl AsRef<[u8]>, port: i32) -> Socket {
        Socket::_new(Socket::connectToHost(host.as_ref(), port))
    }

    /// A socket over a connection, as the ones that `ServerSocket::accept` gives (Java
    /// builds them from a `SocketImpl`), or a closed one.
    pub fn _new(stream: Option<TcpStream>) -> Socket {
        Socket {
            descriptorRef: Arc::new(_SocketDescriptor::new(stream)),
        }
    }

    /// Tries the addresses of the host, until one of them accepts the connection.
    fn connectToHost(host: &[u8], port: i32) -> Option<TcpStream> {
        if port < 0 {
            return None;
        }
        // As the system does with the text of a port, only its low 16 bits count
        TcpStream::connect((std::str::from_utf8(host).ok()?, port as u16)).ok()
    }

    pub fn getInputStream(&self) -> _SocketInputStream {
        _SocketInputStream::new(Arc::clone(&self.descriptorRef))
    }

    pub fn getOutputStream(&self) -> _SocketOutputStream {
        _SocketOutputStream::new(Arc::clone(&self.descriptorRef))
    }

    pub fn isConnected(&self) -> bool {
        self.descriptorRef.get().is_some()
    }

    pub fn isClosed(&self) -> bool {
        !self.isConnected()
    }

    pub fn close(&self) {
        self.descriptorRef.close();
    }

    /// Limits the time that a read of the input stream waits: then it gives
    /// `SocketTimeoutException`, and the socket can still be used.
    ///
    /// `timeout`: milliseconds, or 0 to wait without limit. A negative one changes
    /// nothing.
    pub fn setSoTimeout(&self, timeout: i32) {
        if let (Some(stream), Ok(millis)) = (self.descriptorRef.get(), u64::try_from(timeout)) {
            let limit = (millis > 0).then(|| Duration::from_millis(millis));
            // It only fails with a limit of zero, which is not given
            let _ = stream.set_read_timeout(limit);
        }
    }

    fn shutdown(&self, how: Shutdown) {
        if let Some(stream) = self.descriptorRef.get() {
            // It fails when the other side ended the connection
            let _ = stream.shutdown(how);
        }
    }

    /// As Java: the reads of this side find the end of the stream, also the one that
    /// another thread is waiting for.
    pub fn shutdownInput(&self) {
        self.shutdown(Shutdown::Read);
    }

    /// As Java: the other side finds the end of the stream after the bytes already
    /// written, and this side can not write more.
    pub fn shutdownOutput(&self) {
        self.shutdown(Shutdown::Write);
    }
}

impl Drop for Socket {
    fn drop(&mut self) {
        self.close();
    }
}
