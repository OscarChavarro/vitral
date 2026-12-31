//! The frames that `_WebSocketConnection` reads and writes (RFC 6455), and its handshake,
//! with a server of the test on the loopback interface, at a free port. There is no such
//! class in the Java port, which uses the client of the JDK.

use std::thread::JoinHandle;

use crate::java::net::PortWithoutServer::PortWithoutServer;
use vitral_base::java::lang::String;
use vitral_base::java::net::http::_WebSocketConnection;
use vitral_base::java::net::{ServerSocket, Socket};

const TEXT: u8 = 0x81;
const BINARY: u8 = 0x82;
const PING: u8 = 0x89;
const CLOSE: u8 = 0x88;

/// A frame that is not masked, with its length in 7, 16 or 64 bits
fn frameOf(start: u8, payload: &[u8], lengthBytes: usize) -> Vec<u8> {
    let mut frame = vec![start];
    match lengthBytes {
        1 => frame.push(payload.len() as u8),
        2 => {
            frame.push(126);
            frame.extend((payload.len() as u16).to_be_bytes());
        }
        _ => {
            frame.push(127);
            frame.extend((payload.len() as u64).to_be_bytes());
        }
    }
    frame.extend(payload);
    frame
}

fn textOf(client: &_WebSocketConnection) -> String {
    client.readText().unwrap_or(String::from("(nothing)"))
}

fn sendTo(connection: &Socket, bytes: &[u8]) {
    let output = connection.getOutputStream();
    output.write_bytes(bytes, 0, bytes.len() as i32).unwrap();
    output.flush().unwrap();
}

/// A server of one connection that answers the handshake with a text. Its thread gives the
/// request and the connection, that can then be used by the test
struct HandshakeServer {
    port: i32,
    thread: JoinHandle<(Vec<u8>, Socket)>,
}

impl HandshakeServer {
    fn new(response: &'static str, kept: bool) -> HandshakeServer {
        let server = ServerSocket::new(0);
        HandshakeServer {
            port: server.getLocalPort(),
            thread: std::thread::spawn(move || {
                let connection = server.accept().unwrap().unwrap();
                let mut request = Vec::new();
                while !request.ends_with(b"\r\n\r\n") {
                    let c = connection.getInputStream().read().unwrap();
                    if c < 0 {
                        break;
                    }
                    request.push(c as u8);
                }
                if !response.is_empty() {
                    sendTo(&connection, response.as_bytes());
                }
                if !kept {
                    connection.close();
                }
                (request, connection)
            }),
        }
    }

    fn url(&self, path: &str) -> String {
        String::from("ws://127.0.0.1:") + String::valueOf(self.port) + path
    }

    fn waitForTheRequest(self) -> (Vec<u8>, Socket) {
        self.thread.join().unwrap()
    }
}

const ACCEPTED: &str = "HTTP/1.1 101 Switching Protocols\r\n\r\n";

/// A client and the other end of its connection
struct Connection {
    client: _WebSocketConnection,
    server: Socket,
}

impl Connection {
    fn new() -> Connection {
        let server = HandshakeServer::new(ACCEPTED, true);
        let client = _WebSocketConnection::connect(server.url("/")).unwrap();
        Connection {
            client,
            server: server.waitForTheRequest().1,
        }
    }

    fn send(&self, bytes: &[u8]) {
        sendTo(&self.server, bytes);
    }

    /// What the client wrote until it closed the connection
    fn receive(&self) -> Vec<u8> {
        let mut bytes = Vec::new();
        loop {
            let c = self.server.getInputStream().read().unwrap();
            if c < 0 {
                return bytes;
            }
            bytes.push(c as u8);
        }
    }
}

#[test]
fn given_framesWithEachSizeOfLength_when_reading_then_givesTheirTexts() {
    // Arrange
    let connection = Connection::new();
    let medium = "m".repeat(300);
    let large = "l".repeat(70000);

    // Action and assert
    connection.send(&frameOf(TEXT, b"short", 1));
    assert_eq!("short", textOf(&connection.client));
    connection.send(&frameOf(TEXT, medium.as_bytes(), 2));
    assert_eq!(medium.as_str(), textOf(&connection.client));
    connection.send(&frameOf(TEXT, b"in 64 bits", 8));
    assert_eq!("in 64 bits", textOf(&connection.client));
    connection.send(&frameOf(TEXT, large.as_bytes(), 8));
    assert_eq!(large.as_str(), textOf(&connection.client));
    assert!(connection.client.isOpen());
}

#[test]
fn given_aMaskedFrame_when_reading_then_unmasksItsText() {
    // Arrange: the example of RFC 6455, 5.7
    let connection = Connection::new();
    connection.send(b"\x81\x85\x37\xfa\x21\x3d\x7f\x9f\x4d\x51\x58");

    // Action and assert
    assert_eq!("Hello", textOf(&connection.client));
}

/// The first example of RFC 6455, 5.7 with fragments, with a ping between them
#[test]
fn given_aTextInFragments_when_reading_then_joinsThem() {
    // Arrange
    let connection = Connection::new();
    connection.send(b"\x01\x03Hel\x89\x01p\x80\x02lo");

    // Action and assert
    assert_eq!("Hello", textOf(&connection.client));
}

#[test]
fn given_framesThatAreNotText_when_reading_then_skipsThem() {
    // Arrange: binary data that is longer than what is discarded at once, a ping, and a
    // text
    let connection = Connection::new();
    connection.send(&frameOf(BINARY, &[0; 1500], 2));
    connection.send(&frameOf(PING, b"ping", 1));
    connection.send(&frameOf(TEXT, b"text", 1));

    // Action and assert
    assert_eq!("text", textOf(&connection.client));
}

#[test]
fn given_aTextOfMoreThanAMegabyte_when_reading_then_skipsIt() {
    // Arrange: more than what the connection keeps, so it is sent while it is read
    let connection = Connection::new();
    let mut frames = frameOf(TEXT, &vec![b'x'; 1024 * 1024 + 1], 8);
    frames.extend(frameOf(TEXT, b"next", 1));

    // Action
    let text = std::thread::scope(|scope| {
        scope.spawn(|| connection.send(&frames));
        textOf(&connection.client)
    });

    // Assert
    assert_eq!("next", text);
}

#[test]
fn given_aConnectionThatEndsInsideAFrame_when_reading_then_isNotOpen() {
    // Arrange: ends without a frame, and in the header, the lengths, the mask, the text and
    // the data to skip
    let frames = [
        vec![],
        vec![TEXT],
        b"\x81\x7e\x01".to_vec(),
        b"\x81\x7f\x00\x00\x00".to_vec(),
        b"\x81\x85\x37\xfa".to_vec(),
        frameOf(TEXT, b"short", 1)[..4].to_vec(),
        frameOf(BINARY, b"short", 1)[..4].to_vec(),
    ];

    for frame in frames {
        let connection = Connection::new();
        connection.send(&frame);
        connection.server.close();
        assert!(connection.client.isOpen());

        // Action
        let text = textOf(&connection.client);

        // Assert
        assert_eq!("(nothing)", text, "frame of {} bytes", frame.len());
        assert!(!connection.client.isOpen(), "frame of {} bytes", frame.len());
        assert_eq!(1006, connection.client.getCloseStatusCode());
    }
}

#[test]
fn given_aCloseFrame_when_reading_then_isNotOpenNorReadsMore() {
    // Arrange
    let connection = Connection::new();
    connection.send(&[frameOf(CLOSE, b"", 1), frameOf(TEXT, b"after", 1)].concat());

    // Action and assert
    assert_eq!("(nothing)", textOf(&connection.client));
    assert!(!connection.client.isOpen());
    assert_eq!(1005, connection.client.getCloseStatusCode());
    assert_eq!("(nothing)", textOf(&connection.client));
    assert!(!connection.client.sendClose(1000, "late"));
}

#[test]
fn given_aReason_when_closing_then_sendsItMaskedAndCutToAControlFrame() {
    // Arrange
    let shortOne = Connection::new();
    let longOne = Connection::new();
    let reason = [b'r'; 200];

    // Action
    let shortSent = shortOne.client.sendClose(1000, "bye");
    shortOne.client.close();
    let longSent = longOne.client.sendClose(1001, reason);
    longOne.client.close();

    // Assert: a mask of zeros, the code 1000 = 0x03E8 (or 1001) and the reason; a control
    // frame has no more than 125 bytes
    assert!(shortSent);
    assert!(longSent);
    assert_eq!(b"\x88\x85\0\0\0\0\x03\xE8bye".to_vec(), shortOne.receive());
    assert_eq!(
        [b"\x88\xFD\0\0\0\0\x03\xE9", &reason[..123]].concat(),
        longOne.receive()
    );
}

#[test]
fn given_messagesOfEachSize_when_sending_then_theirLengthsAreInTheHeader() {
    // Arrange
    let connection = Connection::new();
    let medium = [b'm'; 126];
    let large = [b'l'; 65536];

    // Action
    let received = std::thread::scope(|scope| {
        let received = scope.spawn(|| connection.receive());
        assert!(connection.client.sendMessage(true, &medium));
        assert!(connection.client.sendMessage(false, &large));
        connection.client.close();
        received.join().unwrap()
    });

    // Assert
    let expected = [
        b"\x81\xFE\x00\x7E\0\0\0\0".as_slice(),
        &medium,
        b"\x82\xFF\0\0\0\0\0\x01\0\0\0\0\0\0",
        &large,
    ]
    .concat();
    assert!(expected == received);
}

#[test]
fn given_aServerThatAccepts_when_connecting_then_asksForThePathOfTheUrl() {
    // Arrange
    let withPath = HandshakeServer::new(ACCEPTED, false);
    let withoutPath = HandshakeServer::new(ACCEPTED, false);

    // Action
    let first = _WebSocketConnection::connect(withPath.url("/v1/values")).unwrap();
    let second = _WebSocketConnection::connect(withoutPath.url(""));

    // Assert
    assert!(second.is_some());
    assert!(first.isOpen());
    let request = String::from(withPath.waitForTheRequest().0);
    assert!(request.startsWith("GET /v1/values HTTP/1.1\r\n"));
    assert!(request.contains("\r\nUpgrade: websocket\r\n"));
    assert!(request.contains("\r\nSec-WebSocket-Version: 13\r\n"));
    assert!(withoutPath.waitForTheRequest().0.starts_with(b"GET / HTTP/1.1\r\n"));
}

#[test]
fn given_aServerThatDoesNotAccept_when_connecting_then_givesNoClient() {
    // Arrange: another answer, and the end of the connection without one or inside of it
    for response in ["HTTP/1.1 404 Not Found\r\n\r\n", "", "HTTP/1.1 101 Switching\r\n"] {
        let server = HandshakeServer::new(response, false);

        // Action
        let client = _WebSocketConnection::connect(server.url("/"));
        server.waitForTheRequest();

        // Assert
        assert!(client.is_none(), "{response}");
    }
}

#[test]
fn given_wrongUrls_when_connecting_then_givesNoClient() {
    // Arrange
    let place = PortWithoutServer::new();
    let closed = format!("ws://127.0.0.1:{}/", place.getPort());
    let urls = [
        "http://127.0.0.1/",
        "",
        "ws://",
        "ws:///path",
        "ws://:80/",
        "ws://127.0.0.1:port/",
        "ws://127.0.0.1:0/",
        &closed,
    ];

    for url in urls {
        // Action
        let client = _WebSocketConnection::connect(url);

        // Assert
        assert!(client.is_none(), "{url}");
    }
}

#[test]
fn given_aClosedConnection_when_sending_then_itIsNotSent() {
    // Arrange
    let connection = Connection::new();
    connection.client.close();

    // Action
    let messageSent = connection.client.sendMessage(true, b"late");
    let closeSent = connection.client.sendClose(1000, "late");

    // Assert
    assert!(!messageSent);
    assert!(!closeSent);
    assert_eq!(Vec::<u8>::new(), connection.receive());
}
