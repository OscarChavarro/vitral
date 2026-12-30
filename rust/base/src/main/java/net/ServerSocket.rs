use std::io::{Error, ErrorKind, Result};
use std::net::{Ipv4Addr, Shutdown, TcpListener};
use std::sync::{Arc, Mutex, PoisonError};
use std::time::Duration;

use crate::java::io::_FileOpener;
use crate::java::net::{_InterruptibleSocket, InetAddress, Socket, SocketTimeoutException};

/// Emulation of `java.net.ServerSocket`: binds a port and accepts client connections.
///
/// Rust port note: the methods take `&self`, so a thread can close the server while
/// others wait in `accept`: they end at once, and give `None`. The standard library does not
/// let the program choose the length of the queue of connections: it is the one of the
/// library, 128 or the most that the system allows. The time limit of `accept` depends on
/// Linux, which applies the one of the receptions to it (see `_InterruptibleSocket`).
pub struct ServerSocket {
    /// `None` when the socket is closed or could not be bound.
    listener: Mutex<Option<Arc<_InterruptibleSocket<TcpListener>>>>,
    port: i32,
}

/// As `perror`.
fn printError(operation: &str, error: &Error) {
    eprintln!("ServerSocket: {operation}: {}", _FileOpener::_errorText(error));
}

impl ServerSocket {
    /// A server on all the addresses of this computer.
    ///
    /// `port`: the port, or 0 for a free one chosen by the system.
    pub fn new(port: i32) -> ServerSocket {
        ServerSocket::bindAndListen([0; 4], port)
    }

    /// A server on one address only: with the loopback address, other computers can not
    /// connect.
    ///
    /// `port`: the port, or 0 for a free one chosen by the system. `_backlog`: connections
    /// that may wait for `accept`, not used. `bindAddr`: address of this computer.
    pub fn new_int_InetAddress(port: i32, _backlog: i32, bindAddr: &InetAddress) -> ServerSocket {
        ServerSocket::bindAndListen(*bindAddr.getAddress(), port)
    }

    fn bindAndListen(address: [u8; 4], port: i32) -> ServerSocket {
        // As in C++, only the low 16 bits of the port count
        let bound: Result<_> = TcpListener::bind((Ipv4Addr::from(address), port as u16)).and_then(|listener| {
            // As Java, the port 0 is a free port chosen by the system
            let chosenPort = i32::from(listener.local_addr()?.port());
            Ok((Arc::new(_InterruptibleSocket::new(listener)?), chosenPort))
        });
        match bound {
            Ok((listener, chosenPort)) => ServerSocket {
                listener: Mutex::new(Some(listener)),
                port: chosenPort,
            },
            Err(error) => {
                printError("bind", &error);
                ServerSocket {
                    listener: Mutex::new(None),
                    port,
                }
            }
        }
    }

    fn getListener(&self) -> Option<Arc<_InterruptibleSocket<TcpListener>>> {
        self.listener.lock().unwrap_or_else(PoisonError::into_inner).clone()
    }

    /// Limits the time that `accept` waits, as Java `setSoTimeout`; the ones that already
    /// wait do not change.
    ///
    /// `timeout`: milliseconds, or 0 to wait without limit.
    pub fn setSoTimeout(&self, timeout: i32) {
        if let Some(listener) = self.getListener() {
            let limit = (timeout > 0).then(|| Duration::from_millis(timeout as u64));
            // It only fails with a limit of zero, which is not given
            let _ = listener.setAcceptTimeout(limit);
        }
    }

    /// Waits until a client connects. Gives `None` when the socket is closed, also while
    /// it waits, or when the system can not make the connection; and an exception when
    /// the time of `setSoTimeout` ends.
    pub fn accept(&self) -> std::result::Result<Option<Socket>, SocketTimeoutException> {
        let Some(listener) = self.getListener() else {
            return Ok(None);
        };
        match listener.getSocket().accept() {
            Ok((stream, _)) => {
                // The limit of the listener is not for its clients
                let _ = stream.set_read_timeout(None);
                Ok(Some(Socket::_new(Some(stream))))
            }
            Err(error) => match error.kind() {
                ErrorKind::WouldBlock | ErrorKind::TimedOut => Err(SocketTimeoutException::new("Accept timed out")),
                // The socket is closed, or the client is gone
                ErrorKind::InvalidInput | ErrorKind::ConnectionAborted => Ok(None),
                _ => {
                    printError("accept", &error);
                    Ok(None)
                }
            },
        }
    }

    pub fn close(&self) {
        let closed = self.listener.lock().unwrap_or_else(PoisonError::into_inner).take();
        if let Some(listener) = closed {
            listener.interrupt(Shutdown::Both);
        }
    }

    /// True when the socket is closed, or when it could not be bound (Java throws an
    /// `IOException` from the constructor).
    pub fn isClosed(&self) -> bool {
        !self.isBound()
    }

    pub fn isBound(&self) -> bool {
        self.getListener().is_some()
    }

    /// The port of the server, or -1 if it is not bound.
    pub fn getLocalPort(&self) -> i32 {
        if self.isBound() { self.port } else { -1 }
    }
}
