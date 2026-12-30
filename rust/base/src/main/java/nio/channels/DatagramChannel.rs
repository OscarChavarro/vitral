use std::io::ErrorKind;
use std::net::{Shutdown, UdpSocket};
use std::sync::{Arc, Condvar, Mutex, MutexGuard, PoisonError};

use crate::java::io::{Closeable, IOException};
use crate::java::lang::{AutoCloseable, Exception, String, UnsupportedOperationException};
use crate::java::net::{
    _InterruptibleSocket, _toSocketException, InetSocketAddress, SocketException, SocketOption, StandardSocketOptions,
};
use crate::java::nio::ByteBuffer;
use crate::java::nio::channels::{AlreadyBoundException, AsynchronousCloseException, ClosedChannelException};

/// Emulation of `java.nio.channels.DatagramChannel`, the part that sends and receives UDP
/// datagrams without a connection. As in Java, it is made in blocking mode, without a local
/// address (the first operation binds it to any free port) and without permission to send
/// to a broadcast address (`StandardSocketOptions`); it can be used from several threads
/// (one that receives and another that sends do not wait for each other), and `close` ends
/// the operations that are blocked in others.
///
/// Deviation from Java: IPv4 only, so `open()` is `open(StandardProtocolFamily.INET)`.
///
/// Rust port note: the methods take `&self`, so the threads share it by reference or with
/// an `Arc`. The standard library only has sockets with an address, so the one of the
/// system is made when the channel is bound, with the options that it was given before:
/// `open` can not fail, and the errors of making it are the ones of the first operation. The
/// blocking mode is the one of the socket, and `close` wakes up the threads with it (see
/// `_InterruptibleSocket`).
pub struct DatagramChannel {
    /// Held by the operations that receive, and by the ones that send. Who needs both and
    /// the state takes them in this order.
    readLock: Mutex<()>,
    writeLock: Mutex<()>,
    state: Mutex<State>,
    unused: Condvar,
}

struct State {
    /// `None` until the channel is bound, and once it is closed.
    socket: Option<Arc<_InterruptibleSocket<UdpSocket>>>,
    /// Threads that are inside of an operation with the socket.
    users: i32,
    closed: bool,
    blocking: bool,
    broadcast: bool,
}

fn locked<T>(mutex: &Mutex<T>) -> MutexGuard<'_, T> {
    mutex.lock().unwrap_or_else(PoisonError::into_inner)
}

impl State {
    fn ensureOpen(&self) -> Result<(), ClosedChannelException> {
        if self.closed {
            return Err(ClosedChannelException::default());
        }
        Ok(())
    }

    fn bindInternal(
        &mut self,
        local: &InetSocketAddress,
    ) -> Result<Arc<_InterruptibleSocket<UdpSocket>>, SocketException> {
        let socket = UdpSocket::bind(local._toSystem())
            .and_then(|socket| {
                socket.set_nonblocking(!self.blocking)?;
                socket.set_broadcast(self.broadcast)?;
                _InterruptibleSocket::new(socket)
            })
            .map_err(|error| _toSocketException(&error))?;
        let socket = Arc::new(socket);
        self.socket = Some(Arc::clone(&socket));
        Ok(socket)
    }
}

impl DatagramChannel {
    pub fn open() -> DatagramChannel {
        DatagramChannel {
            readLock: Mutex::new(()),
            writeLock: Mutex::new(()),
            state: Mutex::new(State {
                socket: None,
                users: 0,
                closed: false,
                blocking: true,
                broadcast: false,
            }),
            unused: Condvar::new(),
        }
    }

    /// Starts an operation with the socket, that stays open until `endUse`.
    fn beginUse(&self) -> Result<Arc<_InterruptibleSocket<UdpSocket>>, IOException> {
        let mut state = locked(&self.state);
        if state.closed && state.blocking {
            // As Java, where an operation that may wait ends in the same way when the
            // channel is closed before it and during it
            return Err(AsynchronousCloseException::default().into());
        }
        state.ensureOpen()?;
        let socket = match &state.socket {
            Some(socket) => Arc::clone(socket),
            None => state.bindInternal(&InetSocketAddress::_new([0; 4], 0))?,
        };
        state.users += 1;
        Ok(socket)
    }

    fn endUse(&self, socket: Arc<_InterruptibleSocket<UdpSocket>>) {
        // Before `close` knows that there are no users, as it closes the socket
        drop(socket);
        let mut state = locked(&self.state);
        state.users -= 1;
        if state.users == 0 {
            self.unused.notify_all();
        }
    }

    /// Receives a datagram: waits for one in blocking mode, and gives `None` in the other
    /// when there is none.
    fn receiveDatagram(
        socket: &_InterruptibleSocket<UdpSocket>,
        isBlocking: bool,
        destination: &mut ByteBuffer,
    ) -> Result<Option<InetSocketAddress>, IOException> {
        // A datagram is also received, and lost, when the buffer is full
        let position = destination.position();
        let room = destination.remaining() as usize;
        let bytes = &mut destination.array_mut()[position as usize..][..room];
        let (length, source) = loop {
            let received = if isBlocking {
                match socket.receive(bytes) {
                    Ok(None) => return Err(AsynchronousCloseException::default().into()),
                    Ok(Some(received)) => Ok(received),
                    Err(error) => Err(error),
                }
            } else {
                socket.getSocket().recv_from(bytes)
            };
            match received {
                Ok(received) => break received,
                // A port that nobody listens at is not an error without a connection
                Err(error) if matches!(error.kind(), ErrorKind::Interrupted | ErrorKind::ConnectionRefused) => {}
                Err(error) if error.kind() == ErrorKind::WouldBlock => return Ok(None),
                Err(error) => return Err(_toSocketException(&error).into()),
            }
        };
        // It is not after the limit, as the datagram was cut
        let _ = destination.position_int(position + length as i32);
        Ok(Some(InetSocketAddress::_fromSystem(source)))
    }

    /// Sends a datagram: waits until the system has room for it in blocking mode, and gives
    /// 0 in the other when it has not.
    fn sendDatagram(
        socket: &_InterruptibleSocket<UdpSocket>,
        source: &mut ByteBuffer,
        target: &InetSocketAddress,
    ) -> Result<i32, IOException> {
        if target.getPort() == 0 {
            return Err(SocketException::new("Can't send to port 0").into());
        }
        let position = source.position();
        let length = source.remaining();
        let bytes = &source.array()[position as usize..][..length as usize];
        loop {
            let sent = socket.getSocket().send_to(bytes, target._toSystem());
            let Err(error) = sent else {
                break;
            };
            if socket.isInterrupted() {
                return Err(AsynchronousCloseException::default().into());
            }
            match error.kind() {
                ErrorKind::Interrupted => {}
                ErrorKind::WouldBlock => return Ok(0),
                // The answer to a previous datagram: as in Java, this one is lost
                ErrorKind::ConnectionRefused => break,
                _ => return Err(_toSocketException(&error).into()),
            }
        }
        // It is the limit
        let _ = source.position_int(position + length);
        Ok(length)
    }

    /// `local`: the local address, or `None` for any free port. The errors are
    /// `AlreadyBoundException` if the channel has one, `ClosedChannelException` if it is
    /// closed, and `BindException` if the port can not be used.
    pub fn bind(&self, local: Option<&InetSocketAddress>) -> Result<&DatagramChannel, Exception> {
        let _read = locked(&self.readLock);
        let _write = locked(&self.writeLock);
        let mut state = locked(&self.state);
        state.ensureOpen()?;
        if state.socket.is_some() {
            return Err(AlreadyBoundException::default().into());
        }
        state.bindInternal(local.unwrap_or(&InetSocketAddress::_new([0; 4], 0)))?;
        Ok(self)
    }

    /// The local address, or `None` if the channel is not bound. The errors are
    /// `ClosedChannelException` if it is closed, and `SocketException`.
    pub fn getLocalAddress(&self) -> Result<Option<InetSocketAddress>, IOException> {
        let state = locked(&self.state);
        state.ensureOpen()?;
        let Some(socket) = &state.socket else {
            return Ok(None);
        };
        let local = socket
            .getSocket()
            .local_addr()
            .map_err(|error| _toSocketException(&error))?;
        Ok(Some(InetSocketAddress::_fromSystem(local)))
    }

    /// The errors are `UnsupportedOperationException` if the channel does not have the
    /// option, `ClosedChannelException` if it is closed, and `SocketException`.
    pub fn setOption(&self, option: &SocketOption<bool>, value: bool) -> Result<&DatagramChannel, Exception> {
        if !std::ptr::eq(option, StandardSocketOptions::SO_BROADCAST_OPTION) {
            return Err(
                UnsupportedOperationException::new(String::from("'") + option.name() + "' not supported").into(),
            );
        }
        let mut state = locked(&self.state);
        state.ensureOpen()?;
        if let Some(socket) = &state.socket {
            socket
                .getSocket()
                .set_broadcast(value)
                .map_err(|error| _toSocketException(&error))?;
        }
        state.broadcast = value;
        Ok(self)
    }

    /// Changes between the blocking mode, where an operation waits until it is done, and
    /// the one where it does what it can; it waits for the operations in progress. The
    /// errors are `ClosedChannelException` if the channel is closed, and
    /// `SocketException`.
    pub fn configureBlocking(&self, block: bool) -> Result<&DatagramChannel, IOException> {
        let _read = locked(&self.readLock);
        let _write = locked(&self.writeLock);
        let mut state = locked(&self.state);
        state.ensureOpen()?;
        if let Some(socket) = &state.socket {
            socket
                .getSocket()
                .set_nonblocking(!block)
                .map_err(|error| _toSocketException(&error))?;
        }
        state.blocking = block;
        Ok(self)
    }

    pub fn isBlocking(&self) -> bool {
        locked(&self.state).blocking
    }

    /// Receives a datagram into the bytes that remain in the buffer; the ones that do not
    /// fit are lost. In blocking mode, it waits for one. Gives the address of the sender, or
    /// `None` if the channel is not blocking and there is no datagram.
    ///
    /// The errors are `ClosedChannelException` if the channel is closed,
    /// `AsynchronousCloseException` if it is closed while this waits, and
    /// `SocketException`.
    pub fn receive(&self, destination: &mut ByteBuffer) -> Result<Option<InetSocketAddress>, IOException> {
        let _read = locked(&self.readLock);
        let socket = self.beginUse()?;
        let sender = DatagramChannel::receiveDatagram(&socket, self.isBlocking(), destination);
        self.endUse(socket);
        sender
    }

    /// Sends the bytes that remain in the buffer as a datagram. Gives how many, or 0 if the
    /// channel is not blocking and the system has no room for them.
    ///
    /// The errors are `ClosedChannelException` if the channel is closed,
    /// `AsynchronousCloseException` if it is closed while this waits, and `SocketException`
    /// if the datagram can not be sent.
    pub fn send(&self, source: &mut ByteBuffer, target: &InetSocketAddress) -> Result<i32, IOException> {
        let _write = locked(&self.writeLock);
        let socket = self.beginUse()?;
        let sent = DatagramChannel::sendDatagram(&socket, source, target);
        self.endUse(socket);
        sent
    }

    pub fn isOpen(&self) -> bool {
        !locked(&self.state).closed
    }

    /// Nothing happens when it is closed already.
    pub fn close(&self) {
        let mut state = locked(&self.state);
        if state.closed {
            return;
        }
        state.closed = true;
        if let Some(socket) = &state.socket {
            socket.interrupt(Shutdown::Both);
        }
        while state.users > 0 {
            state = self.unused.wait(state).unwrap_or_else(PoisonError::into_inner);
        }
        state.socket = None;
    }
}

impl AutoCloseable for DatagramChannel {
    fn close(&mut self) -> Result<(), IOException> {
        DatagramChannel::close(self);
        Ok(())
    }
}

impl Closeable for DatagramChannel {}

impl Drop for DatagramChannel {
    fn drop(&mut self) {
        DatagramChannel::close(self);
    }
}
