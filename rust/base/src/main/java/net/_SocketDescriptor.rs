use std::net::{Shutdown, TcpStream};
use std::sync::{Arc, Mutex, MutexGuard, PoisonError};

/// The connection that a `Socket` and its streams share (internal to them), until one of
/// them closes it.
pub struct _SocketDescriptor {
    stream: Mutex<Option<Arc<TcpStream>>>,
}

impl _SocketDescriptor {
    /// `stream`: the connection, or `None` for a closed socket.
    pub fn new(stream: Option<TcpStream>) -> _SocketDescriptor {
        _SocketDescriptor {
            stream: Mutex::new(stream.map(Arc::new)),
        }
    }

    fn lock(&self) -> MutexGuard<'_, Option<Arc<TcpStream>>> {
        self.stream.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// The connection, or `None` when it is closed. The descriptor stays open while
    /// somebody has it, so its number is not reused in the middle of an operation.
    pub fn get(&self) -> Option<Arc<TcpStream>> {
        self.lock().clone()
    }

    /// Ends the connection, and the operations of other threads that wait for it.
    pub fn close(&self) {
        let closed = self.lock().take();
        if let Some(stream) = closed {
            // It fails when the other side ended the connection
            let _ = stream.shutdown(Shutdown::Both);
        }
    }
}
