use std::io::{ErrorKind, Result};
use std::net::{Shutdown, SocketAddr, TcpStream, UdpSocket};
use std::os::fd::AsFd;
use std::sync::atomic::{AtomicBool, Ordering};
use std::time::Duration;

/// A socket whose operations another thread can end (internal to `ServerSocket`,
/// `DatagramSocket` and `DatagramChannel`).
///
/// Rust port note: C++ waits for the socket and for a pipe at the same time with `poll`,
/// which safe Rust does not have. Here the threads are blocked in the socket itself, and a
/// `shutdown` of it ends all of them at once and for ever, without sending anything:
/// Linux does it also for a socket that listens and for one of datagrams. The standard
/// library has `shutdown`, and the time limit of a listener, only in `TcpStream`, so this
/// object keeps a duplicate of the descriptor with that type, which is only used for
/// them. It needs no other descriptor when it is closed, so that can not fail.
pub struct _InterruptibleSocket<S> {
    socket: S,
    control: TcpStream,
    interrupted: AtomicBool,
}

impl<S: AsFd> _InterruptibleSocket<S> {
    pub fn new(socket: S) -> Result<_InterruptibleSocket<S>> {
        let control = TcpStream::from(socket.as_fd().try_clone_to_owned()?);
        Ok(_InterruptibleSocket {
            socket,
            control,
            interrupted: AtomicBool::new(false),
        })
    }

    pub fn getSocket(&self) -> &S {
        &self.socket
    }

    /// Ends the operations that wait, and the ones that will be tried later.
    pub fn interrupt(&self, how: Shutdown) {
        // Before the threads wake up, that look at it
        self.interrupted.store(true, Ordering::SeqCst);
        // It always fails without a connection, after waking up the threads
        let _ = self.control.shutdown(how);
    }

    pub fn isInterrupted(&self) -> bool {
        self.interrupted.load(Ordering::SeqCst)
    }

    /// Limits the time that an `accept` waits. The sockets that a listener accepts
    /// inherit it.
    pub fn setAcceptTimeout(&self, limit: Option<Duration>) -> Result<()> {
        self.control.set_read_timeout(limit)
    }
}

impl _InterruptibleSocket<UdpSocket> {
    /// Waits for a datagram and receives it: its length and its sender, or `None` when the
    /// socket was interrupted. Only one thread can be here at the same time.
    ///
    /// A reception that `interrupt` ends has no sender, and `recv_from` can panic when it
    /// looks for it. So the wait is a `peek`, which does not give the sender, and
    /// `recv_from` is only called when there is a datagram for it.
    pub fn receive(&self, buffer: &mut [u8]) -> Result<Option<(usize, SocketAddr)>> {
        loop {
            let waited = self.socket.peek(&mut []);
            if self.isInterrupted() {
                return Ok(None);
            }
            match waited.and_then(|_| self.socket.recv_from(buffer)) {
                Ok(received) => return Ok(Some(received)),
                Err(error) if error.kind() == ErrorKind::Interrupted => {}
                Err(error) => return Err(error),
            }
        }
    }
}
