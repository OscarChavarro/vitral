use std::sync::{Arc, Mutex, MutexGuard, PoisonError};

use crate::java::io::IOException;
use crate::java::lang::{OutOfMemoryError, Runnable, String, Thread, Throwable};
use crate::java::net::ConnectException;
use crate::java::net::http::_WebSocketConnection;

/// Emulation of `java.net.http.WebSocket.Listener`: what happens in the connection. The
/// methods do nothing by default. They are called from the thread of the socket.
///
/// Rust port note: the `Err` of `onOpen` and `onText` is the exception that they throw in
/// C++.
pub trait WebSocket_Listener: Send {
    fn onOpen(&mut self, _socket: &WebSocket) -> Result<(), Throwable> {
        Ok(())
    }

    fn onText(&mut self, _socket: &WebSocket, _text: &String) -> Result<(), Throwable> {
        Ok(())
    }

    /// The connection ended.
    ///
    /// `_statusCode`: code given by the server: 1005 when it gave none, and 1006 when the
    /// connection was lost.
    fn onClose(&mut self, _socket: &WebSocket, _statusCode: i32, _reason: &String) {}

    /// The connection was not possible, or `onOpen` or `onText` gave an error, which ends
    /// it. No other method is called after this one.
    fn onError(&mut self, _socket: &WebSocket, _problem: &Throwable) {}
}

/// Emulation of `java.net.http.WebSocket`: a connection with a server that sends and takes
/// messages (RFC 6455).
///
/// As in the C++ and TypeScript ports, the constructor starts to connect and the listener
/// is told when it is done; a thread of this object does it, and calls the listener for
/// each message. Only the `ws` addresses can be used. The connection ends when the object
/// is dropped, which waits for its thread.
///
/// Rust port note: the listener is of the socket. What the caller also uses of it is in an
/// `Arc`, as with the target of a `Thread`. The socket that the listener is given is
/// another object with the same connection.
pub struct WebSocket {
    content: Arc<Content>,
    /// `None` in the object of the listener.
    thread: Option<Thread>,
}

/// What the program and the thread share.
struct Content {
    url: String,
    state: Mutex<State>,
}

struct State {
    /// `None` until there is a connection.
    client: Option<Arc<_WebSocketConnection>>,
    outputClosed: bool,
}

impl Content {
    fn lock(&self) -> MutexGuard<'_, State> {
        self.state.lock().unwrap_or_else(PoisonError::into_inner)
    }
}

/// The task of the thread.
struct Connector {
    socket: WebSocket,
    listener: Option<Box<dyn WebSocket_Listener>>,
}

impl WebSocket {
    pub const NORMAL_CLOSURE: i32 = 1000;

    /// A connection without a listener.
    ///
    /// `url`: address `ws://host[:port][/path]`. An error when the system can not make the
    /// thread.
    pub fn new(url: impl AsRef<[u8]>) -> Result<WebSocket, OutOfMemoryError> {
        WebSocket::start(url.as_ref(), None)
    }

    pub fn new_Listener(
        url: impl AsRef<[u8]>,
        listener: impl WebSocket_Listener + 'static,
    ) -> Result<WebSocket, OutOfMemoryError> {
        WebSocket::start(url.as_ref(), Some(Box::new(listener)))
    }

    fn start(url: &[u8], listener: Option<Box<dyn WebSocket_Listener>>) -> Result<WebSocket, OutOfMemoryError> {
        let content = Arc::new(Content {
            url: String::from(url),
            state: Mutex::new(State {
                client: None,
                outputClosed: false,
            }),
        });
        let mut thread = Thread::new(Connector {
            socket: WebSocket {
                content: Arc::clone(&content),
                thread: None,
            },
            listener,
        });
        thread.start()?;
        Ok(WebSocket {
            content,
            thread: Some(thread),
        })
    }

    fn sendMessage(&self, isText: bool, bytes: &[u8]) -> Result<(), IOException> {
        let state = self.content.lock();
        match &state.client {
            Some(client) if !state.outputClosed && client.sendMessage(isText, bytes) => Ok(()),
            _ => Err(IOException::new("Output closed")),
        }
    }

    /// An error when there is no connection, or it was closed.
    pub fn sendText(&self, text: impl AsRef<[u8]>) -> Result<(), IOException> {
        self.sendMessage(true, String::from(text.as_ref()).c_str())
    }

    /// The error is the one of `sendText`.
    pub fn sendBinary(&self, bytes: &[u8]) -> Result<(), IOException> {
        self.sendMessage(false, bytes)
    }

    /// Tells the server that this side will not send more messages. The error is the one of
    /// `sendText`.
    pub fn sendClose(&self) -> Result<(), IOException> {
        self.sendClose_int_String(WebSocket::NORMAL_CLOSURE, "")
    }

    pub fn sendClose_int_String(&self, statusCode: i32, reason: impl AsRef<[u8]>) -> Result<(), IOException> {
        let mut state = self.content.lock();
        match &state.client {
            Some(client) if !state.outputClosed && client.sendClose(statusCode, reason) => {
                state.outputClosed = true;
                Ok(())
            }
            _ => Err(IOException::new("Output closed")),
        }
    }

    pub fn isOutputClosed(&self) -> bool {
        self.content.lock().outputClosed
    }
}

impl Connector {
    /// Tells the listener that the connection is open, and gives it the messages until the
    /// end.
    fn listen(&self, connected: &_WebSocketConnection, listener: &mut dyn WebSocket_Listener) -> Result<(), Throwable> {
        listener.onOpen(&self.socket)?;
        while let Some(message) = connected.readText() {
            listener.onText(&self.socket, &message)?;
        }
        Ok(())
    }
}

impl Runnable for Connector {
    fn run(&mut self) {
        let content = Arc::clone(&self.socket.content);
        let connected = _WebSocketConnection::connect(&content.url).map(Arc::new);
        let mut state = content.lock();
        state.client = connected.clone();
        let isAbandoned = state.outputClosed;
        match &connected {
            None => state.outputClosed = true,
            Some(connected) if isAbandoned => connected.close(),
            Some(_) => {}
        }
        drop(state);
        let Some(mut listener) = self.listener.take().filter(|_| !isAbandoned) else {
            return;
        };
        let Some(connected) = connected else {
            let problem = ConnectException::new(String::from("Can not connect to ") + &content.url);
            listener.onError(&self.socket, &problem.into());
            return;
        };

        if let Err(problem) = self.listen(&connected, &mut *listener) {
            // Given by the listener: as in Java, it ends the connection
            let mut state = content.lock();
            state.outputClosed = true;
            connected.close();
            drop(state);
            listener.onError(&self.socket, &problem);
            return;
        }
        content.lock().outputClosed = true;
        listener.onClose(
            &self.socket,
            connected.getCloseStatusCode(),
            &connected.getCloseReason(),
        );
    }
}

impl Drop for WebSocket {
    fn drop(&mut self) {
        // The object of the listener does not end the connection
        let Some(thread) = &mut self.thread else {
            return;
        };
        let mut state = self.content.lock();
        state.outputClosed = true;
        if let Some(client) = &state.client {
            // The thread, that waits for a message, finds the end
            client.close();
        }
        drop(state);
        thread.join();
    }
}
