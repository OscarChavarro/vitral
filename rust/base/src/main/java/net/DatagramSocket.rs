use std::io::{Error, ErrorKind};
use std::net::{Ipv4Addr, Shutdown, UdpSocket};
use std::sync::{Arc, Condvar, Mutex, MutexGuard, PoisonError};

use crate::java::io::{_FileOpener, Closeable, IOException};
use crate::java::lang::{AutoCloseable, Exception, IllegalArgumentException};
use crate::java::net::{_InterruptibleSocket, BindException, DatagramPacket, InetSocketAddress, SocketException};

/// Emulation of `java.net.DatagramSocket`: sends and receives UDP datagrams through a
/// local port. As in Java, it can be used from several threads (for example, one blocked
/// in `receive` while others call `send`), it may send to the broadcast address, and
/// `close` ends the operations in progress.
///
/// Deviation from Java: IPv4 only.
///
/// Rust port note: the methods take `&self`, so the threads share it by reference or with
/// an `Arc`. `close` wakes up the threads that receive with the socket itself, and not with
/// a pipe (see `_InterruptibleSocket`).
pub struct DatagramSocket {
    /// Held by the thread that receives: the others wait for it.
    receiveLock: Mutex<()>,
    state: Mutex<State>,
    unused: Condvar,
}

struct State {
    /// `None` once it is closed and without users.
    socket: Option<Arc<_InterruptibleSocket<UdpSocket>>>,
    /// Threads that are inside of `send` or `receive`.
    users: i32,
    closed: bool,
}

/// The exception for an error of the system, as `sun.nio.ch.Net` gives it (internal to the
/// sockets of datagrams).
pub fn _toSocketException(error: &Error) -> SocketException {
    /// It has the same kind as `EACCES`.
    const EPERM: i32 = 1;
    let message = _FileOpener::_errorText(error);
    match error.kind() {
        ErrorKind::AddrInUse | ErrorKind::AddrNotAvailable => BindException::new(message).into(),
        ErrorKind::PermissionDenied if error.raw_os_error() != Some(EPERM) => BindException::new(message).into(),
        _ => SocketException::new(message),
    }
}

impl DatagramSocket {
    /// Binds the socket to any free local port.
    pub fn new() -> Result<DatagramSocket, SocketException> {
        DatagramSocket::open(0)
    }

    /// `port`: local port, 0 for any free one. The errors are `BindException` if the port
    /// can not be used, `SocketException` if the socket can not be created, and
    /// `IllegalArgumentException` if the port is not in 0..65535.
    pub fn new_int(port: i32) -> Result<DatagramSocket, Exception> {
        match u16::try_from(port) {
            Ok(port) => Ok(DatagramSocket::open(port)?),
            Err(_) => Err(IllegalArgumentException::new(format!("port out of range:{port}")).into()),
        }
    }

    fn open(port: u16) -> Result<DatagramSocket, SocketException> {
        let socket = UdpSocket::bind((Ipv4Addr::UNSPECIFIED, port))
            .and_then(|socket| {
                // As in Java, broadcast is enabled by default
                socket.set_broadcast(true)?;
                _InterruptibleSocket::new(socket)
            })
            .map_err(|error| _toSocketException(&error))?;
        Ok(DatagramSocket {
            receiveLock: Mutex::new(()),
            state: Mutex::new(State {
                socket: Some(Arc::new(socket)),
                users: 0,
                closed: false,
            }),
            unused: Condvar::new(),
        })
    }

    fn lock(&self) -> MutexGuard<'_, State> {
        self.state.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// The descriptor stays open while there are users.
    fn beginUse(&self) -> Result<Arc<_InterruptibleSocket<UdpSocket>>, SocketException> {
        let mut state = self.lock();
        match &state.socket {
            Some(socket) if !state.closed => {
                let socket = Arc::clone(socket);
                state.users += 1;
                Ok(socket)
            }
            _ => Err(SocketException::new("Socket closed")),
        }
    }

    fn endUse(&self, socket: Arc<_InterruptibleSocket<UdpSocket>>) {
        // Before `close` knows that there are no users, as it closes the descriptor
        drop(socket);
        let mut state = self.lock();
        state.users -= 1;
        if state.users == 0 {
            self.unused.notify_all();
        }
    }

    /// The errors are `IllegalArgumentException` if the packet has no address, and
    /// `SocketException` if the socket is closed or the packet can not be sent.
    pub fn send(&self, packet: &DatagramPacket) -> Result<(), Exception> {
        let Some(address) = packet.getAddress() else {
            return Err(IllegalArgumentException::new("Address not set").into());
        };
        let destination = InetSocketAddress::new_InetAddress(address, packet.getPort())?._toSystem();

        let socket = self.beginUse()?;
        let sent = loop {
            match socket.getSocket().send_to(packet._getPayload(), destination) {
                Err(error) if error.kind() == ErrorKind::Interrupted => {}
                result => break result,
            }
        };
        self.endUse(socket);

        sent.map_err(|error| SocketException::new(_FileOpener::_errorText(&error)))?;
        Ok(())
    }

    /// Blocks until a datagram arrives, and stores its data, length and sender in the
    /// packet. What does not fit in the packet is lost. An error if the socket is closed,
    /// also while it waits.
    pub fn receive(&self, packet: &mut DatagramPacket) -> Result<(), SocketException> {
        let socket = self.beginUse()?;
        let receiving = self.receiveLock.lock().unwrap_or_else(PoisonError::into_inner);
        let received = socket.receive(packet._getRoom());
        drop(receiving);
        self.endUse(socket);

        let Some((length, sender)) = received.map_err(|error| SocketException::new(_FileOpener::_errorText(&error)))?
        else {
            return Err(SocketException::new("Socket closed"));
        };
        let sender = InetSocketAddress::_fromSystem(sender);
        packet._setReceived(length as i32, sender.getAddress().clone(), sender.getPort());
        Ok(())
    }

    /// The port of the socket, or -1 if it is closed.
    pub fn getLocalPort(&self) -> i32 {
        let state = self.lock();
        match &state.socket {
            Some(socket) if !state.closed => socket
                .getSocket()
                .local_addr()
                .map_or(-1, |local| i32::from(local.port())),
            _ => -1,
        }
    }

    pub fn isClosed(&self) -> bool {
        self.lock().closed
    }

    /// Ends the receptions in progress and waits for them.
    pub fn close(&self) {
        let mut state = self.lock();
        if state.closed {
            return;
        }
        state.closed = true;
        if let Some(socket) = &state.socket {
            socket.interrupt(Shutdown::Read);
        }
        while state.users > 0 {
            state = self.unused.wait(state).unwrap_or_else(PoisonError::into_inner);
        }
        state.socket = None;
    }
}

impl AutoCloseable for DatagramSocket {
    fn close(&mut self) -> Result<(), IOException> {
        DatagramSocket::close(self);
        Ok(())
    }
}

impl Closeable for DatagramSocket {}

impl Drop for DatagramSocket {
    fn drop(&mut self) {
        DatagramSocket::close(self);
    }
}
