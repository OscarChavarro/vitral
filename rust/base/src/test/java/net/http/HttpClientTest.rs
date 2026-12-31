use std::sync::{Arc, Mutex};
use std::thread::JoinHandle;

use crate::java::net::PortWithoutServer::PortWithoutServer;
use vitral_base::java::io::IOException;
use vitral_base::java::lang::{Exception, IllegalArgumentException, String, Thread, Throwable, ThrowableType};
use vitral_base::java::net::http::{HttpClient, HttpRequest, HttpResponse, WebSocket, WebSocket_Listener};
use vitral_base::java::net::{ConnectException, InetAddress, ServerSocket};
use vitral_base::java::util::function::Function;

/// A server on the loopback interface, at a free port, that reads one request, gives a
/// fixed answer, may wait for more bytes and closes the connection.
struct OneAnswerServer {
    port: i32,
    thread: Option<JoinHandle<Vec<u8>>>,
}

fn localServer() -> ServerSocket {
    ServerSocket::new_int_InetAddress(0, 1, &InetAddress::getLoopbackAddress())
}

fn indexOf(text: &[u8], part: &[u8]) -> Option<usize> {
    text.windows(part.len()).position(|window| window == part)
}

/// What the server read
fn serve(server: &ServerSocket, answer: &[u8], bodyLength: usize, laterBytes: i32) -> Result<Vec<u8>, IOException> {
    let mut request = Vec::new();
    let Some(connection) = server.accept()? else {
        return Ok(request);
    };
    let input = connection.getInputStream();
    let mut value = input.read()?;
    while value >= 0 {
        request.push(value as u8);
        let end = indexOf(&request, b"\r\n\r\n");
        if end.is_some_and(|end| request.len() >= end + 4 + bodyLength) {
            break;
        }
        value = input.read()?;
    }
    connection
        .getOutputStream()
        .write_bytes(answer, 0, answer.len() as i32)?;
    connection.getOutputStream().flush()?;
    for _ in 0..laterBytes {
        request.push(input.read()? as u8);
    }
    Ok(request)
}

impl OneAnswerServer {
    fn new(answer: &[u8]) -> OneAnswerServer {
        OneAnswerServer::new_int_int(answer, 0, 0)
    }

    fn new_int_int(answer: &[u8], bodyLength: usize, laterBytes: i32) -> OneAnswerServer {
        let server = localServer();
        server.setSoTimeout(10000);
        let answer = answer.to_vec();
        OneAnswerServer {
            port: server.getLocalPort(),
            // The test finds an empty request after an error
            thread: Some(std::thread::spawn(move || {
                serve(&server, &answer, bodyLength, laterBytes).unwrap_or_default()
            })),
        }
    }

    fn address(&self, start: &str) -> String {
        String::from(start) + String::valueOf(self.port)
    }

    fn waitForRequest(mut self) -> Vec<u8> {
        self.thread.take().unwrap().join().unwrap()
    }
}

impl Drop for OneAnswerServer {
    fn drop(&mut self) {
        if let Some(thread) = self.thread.take() {
            thread.join().unwrap();
        }
    }
}

fn bodyOf(answer: &str) -> Result<String, Exception> {
    let server = OneAnswerServer::new(answer.as_bytes());
    let response = HttpClient::newHttpClient().send(&HttpRequest::new(server.address("http://127.0.0.1:")))?;
    Ok(response.body().clone())
}

#[test]
fn given_aPost_when_sending_then_theServerReceivesIt() {
    // Arrange
    let server = OneAnswerServer::new_int_int(
        b"HTTP/1.1 404 Not Found\r\nContent-Length: 2\r\nX-One:  a \r\n\r\nnoEXTRA",
        3,
        0,
    );
    let mut request = HttpRequest::new(server.address("http://127.0.0.1:") + "/a/b?c=1#part");
    request
        .header("Accept", "text/plain")
        .unwrap()
        .method_String_String("POST", "xyz")
        .unwrap();

    // Action
    let response = HttpClient::newBuilder().build().send(&request).unwrap();

    // Assert
    assert_eq!(404, response.statusCode());
    assert_eq!("no", *response.body());
    assert_eq!("a", response.firstHeaderValue("x-one"));
    assert_eq!("", response.firstHeaderValue("missing"));
    let text = server.waitForRequest();
    assert!(text.starts_with(b"POST /a/b?c=1 HTTP/1.1\r\n"));
    assert!(indexOf(&text, b"\r\nAccept: text/plain\r\n").is_some());
    assert!(indexOf(&text, b"\r\nContent-Length: 3\r\n").is_some());
    assert!(indexOf(&text, b"\r\n\r\nxyz").is_some());
}

#[test]
fn given_theWaysToEndABody_when_reading_then_theWholeBody() {
    assert_eq!("until the end", bodyOf("HTTP/1.0 200 OK\r\n\r\nuntil the end").unwrap());
    assert_eq!(
        "abcdefghijklmnopqr",
        bodyOf(
            "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n\
             2\r\nab\r\n10;x=y\r\ncdefghijklmnopqr\r\n0\r\n\r\n"
        )
        .unwrap()
    );
    assert_eq!("", bodyOf("HTTP/1.1 204 No Content\r\n\r\n").unwrap());
    assert_eq!(
        "ok",
        bodyOf("HTTP/1.1 100 Continue\r\n\r\nHTTP/1.1 200 OK\r\nContent-Length: 2\r\n\r\nok").unwrap()
    );
}

#[test]
fn given_badAnswers_when_reading_then_ioException() {
    for answer in [
        "HTTP/1.1 200 OK\r\nContent-Length: 9\r\n\r\nshort",
        "HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\nzz\r\n",
        "SSH-2.0-x\r\n",
        "",
    ] {
        assert!(bodyOf(answer).unwrap_err().isInstanceOf::<IOException>(), "{answer}");
    }
}

#[test]
fn given_badRequests_when_sending_then_exceptions() {
    let client = HttpClient::newHttpClient();
    let place = PortWithoutServer::new();
    let closed = format!("http://127.0.0.1:{}", place.getPort());
    for url in ["https://127.0.0.1/", "http://127.0.0.1:99999/", "http://127.0.0.1/a b"] {
        let problem = client.send(&HttpRequest::new(url)).map(|_| ()).unwrap_err();
        assert!(problem.isInstanceOf::<IllegalArgumentException>(), "{url}");
    }
    assert!(HttpRequest::new("http://a").header("A", "b\r\nC: d").is_err());
    assert!(HttpRequest::new("http://a").method_String_String("GE T", "").is_err());
    let problem = client.send(&HttpRequest::new(&closed)).map(|_| ()).unwrap_err();
    assert!(problem.isInstanceOf::<ConnectException>());
    let stage = client.sendAsync(&HttpRequest::new(closed));
    assert!(stage.toCompletableFuture().get().is_err());
}

#[test]
fn given_sendAsync_when_chaining_then_theBody() {
    let server = OneAnswerServer::new(b"HTTP/1.1 200 OK\r\nContent-Length: 5\r\n\r\nhello");
    let length = HttpClient::newHttpClient()
        .sendAsync(&HttpRequest::new(server.address("http://127.0.0.1:")))
        .thenApply(Function::new(|response: HttpResponse| Ok(response.body().length())));
    assert_eq!(5, length.toCompletableFuture().get().unwrap());
}

#[derive(Clone, Default)]
struct Events {
    text: Arc<Mutex<std::string::String>>,
}

impl Events {
    fn add(&self, event: &str) {
        *self.text.lock().unwrap() += event;
    }

    fn get(&self) -> std::string::String {
        self.text.lock().unwrap().clone()
    }
}

struct RecordingListener {
    events: Events,
    throws: bool,
}

impl WebSocket_Listener for RecordingListener {
    fn onOpen(&mut self, socket: &WebSocket) -> Result<(), Throwable> {
        self.events.add("open;");
        socket.sendText("hi")?;
        socket.sendBinary(&[1, 2, 3])?;
        Ok(())
    }

    fn onText(&mut self, _socket: &WebSocket, text: &String) -> Result<(), Throwable> {
        if self.throws {
            return Err(IOException::new("mine").into());
        }
        self.events.add(&format!("{text};"));
        Ok(())
    }

    fn onClose(&mut self, _socket: &WebSocket, statusCode: i32, reason: &String) {
        self.events.add(&format!("close {statusCode} {reason};"));
    }

    fn onError(&mut self, _socket: &WebSocket, _problem: &Throwable) {
        self.events.add("error;");
    }
}

fn waitUntilClosed(socket: &WebSocket) {
    for _ in 0..1000 {
        if socket.isOutputClosed() {
            break;
        }
        Thread::sleep(10);
    }
}

#[test]
fn given_aServer_when_connected_then_theListenerIsTold() {
    // Arrange: the masked text "hi" has 8 bytes, and the three bytes 9
    let server = OneAnswerServer::new_int_int(
        b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n\r\n\x81\x02yo\x88\x05\x03\xe9bye",
        0,
        17,
    );
    let events = Events::default();
    let listener = RecordingListener {
        events: events.clone(),
        throws: false,
    };

    // Action
    {
        let socket = WebSocket::new_Listener(server.address("ws://127.0.0.1:"), listener).unwrap();
        waitUntilClosed(&socket);
        assert!(socket.isOutputClosed());
        assert!(socket.sendText("late").is_err());
        assert!(socket.sendClose().is_err());
    }

    // Assert
    assert_eq!("open;yo;close 1001 bye;", events.get());
    let sent = server.waitForRequest();
    assert!(sent.ends_with(b"\x81\x82\0\0\0\0hi\x82\x83\0\0\0\0\x01\x02\x03"));
}

#[test]
fn given_aListenerThatThrows_when_aMessageArrives_then_onError() {
    let server = OneAnswerServer::new_int_int(b"HTTP/1.1 101 Switching Protocols\r\n\r\n\x81\x02yo\x81\x02yo", 0, 17);
    let events = Events::default();
    let listener = RecordingListener {
        events: events.clone(),
        throws: true,
    };
    {
        let socket = WebSocket::new_Listener(server.address("ws://127.0.0.1:"), listener).unwrap();
        waitUntilClosed(&socket);
    }
    assert_eq!("open;error;", events.get());
}

#[test]
fn given_noServer_when_connecting_then_onlyOnError() {
    let place = PortWithoutServer::new();
    let closed = format!("ws://127.0.0.1:{}", place.getPort());
    let events = Events::default();
    let listener = RecordingListener {
        events: events.clone(),
        throws: false,
    };
    {
        let socket = WebSocket::new_Listener(closed, listener).unwrap();
        waitUntilClosed(&socket);
    }
    assert_eq!("error;", events.get());
}

/// It only tells what happens
struct SilentListener {
    events: Events,
}

impl WebSocket_Listener for SilentListener {
    fn onOpen(&mut self, _socket: &WebSocket) -> Result<(), Throwable> {
        self.events.add("open;");
        Ok(())
    }

    fn onClose(&mut self, _socket: &WebSocket, statusCode: i32, _reason: &String) {
        self.events.add(&format!("close {statusCode};"));
    }
}

#[test]
fn given_aThreadThatWaitsForAMessage_when_theSocketIsDropped_then_itEnds() {
    // Arrange: a server that writes nothing and waits for the end of the connection
    let server = OneAnswerServer::new_int_int(b"HTTP/1.1 101 Switching Protocols\r\n\r\n", 0, 1);
    let events = Events::default();
    let listener = SilentListener { events: events.clone() };
    let socket = WebSocket::new_Listener(server.address("ws://127.0.0.1:"), listener).unwrap();
    for _ in 0..1000 {
        if !events.get().is_empty() {
            break;
        }
        Thread::sleep(1);
    }

    // Action
    drop(socket);

    // Assert
    assert_eq!("open;close 1006;", events.get());
}

#[test]
fn given_linesWithoutCarriageReturn_when_reading_then_theAnswerIsTheSame() {
    assert_eq!("ok", bodyOf("HTTP/1.1 200 OK\nContent-Length: 2\n\nok").unwrap());
}

#[test]
fn given_headersWithoutTheirLastEnd_when_asking_then_theValueIsWhole() {
    let empty = HttpResponse::new();
    let response = HttpResponse::new_int_String_String(200, "A: 1\r\nB: two", "text");

    assert_eq!("two", response.firstHeaderValue("b"));
    assert_eq!("", response.firstHeaderValue("c"));
    assert_eq!(0, empty.statusCode());
    assert_eq!("", *empty.body());
    assert_eq!("", empty.firstHeaderValue("a"));
}

#[test]
fn given_namesAndValues_when_makingARequest_then_theOnesThatJavaAccepts() {
    for name in ["", "a b", "a:b", "A(b", "A\u{e9}", "a\n", "a\rb"] {
        let problem = HttpRequest::new("http://a").header(name, "x").map(|_| ()).unwrap_err();
        assert_eq!(
            format!("invalid header name: \"{name}\""),
            problem.getMessage()._asStr()
        );
    }
    for value in ["a\x01", "a\x7f", "a\nb", "\r"] {
        assert!(HttpRequest::new("http://a").header("A", value).is_err(), "{value:?}");
    }
    let methodMessage = |name| {
        let mut request = HttpRequest::new("http://a");
        request
            .method_String_String(name, "")
            .map(|_| ())
            .unwrap_err()
            .getMessage()
            .clone()
    };
    assert_eq!("illegal method \"A B\"", methodMessage("A B"));
    assert_eq!("illegal method <empty string>", methodMessage(""));

    let mut request = HttpRequest::new("http://a");
    request.header("Az09!#$%&'*+-.^_`|~", "a\tb \u{e9}").unwrap();
    request.header("B", "").unwrap();
    request.method_String_String("PATCH", "x").unwrap();
    assert_eq!("Az09!#$%&'*+-.^_`|~: a\tb \u{e9}\r\nB: \r\n", *request.getHeaders());
    assert_eq!("PATCH", *request.method());
}

#[test]
fn given_otherAddresses_when_sending_then_theirHostIsUsed() {
    let client = HttpClient::newHttpClient();
    let place = PortWithoutServer::new();

    let withoutScheme = client.send(&HttpRequest::new("host/path")).map(|_| ()).unwrap_err();
    let numeric6 = client
        .send(&HttpRequest::new(format!("http://[::1]:{}/", place.getPort())))
        .map(|_| ())
        .unwrap_err();

    assert!(withoutScheme.isInstanceOf::<IllegalArgumentException>());
    assert!(numeric6.isInstanceOf::<ConnectException>());
}

#[test]
fn given_noListener_when_closing_then_theServerIsTold() {
    // Arrange: the close frame of the client has 8 bytes
    let server = OneAnswerServer::new_int_int(b"HTTP/1.1 101 Switching Protocols\r\n\r\n", 0, 8);
    let socket = WebSocket::new(server.address("ws://127.0.0.1:")).unwrap();

    // Action
    for _ in 0..1000 {
        if socket.sendClose().is_ok() {
            break;
        }
        Thread::sleep(1);
    }

    // Assert
    assert!(socket.isOutputClosed());
    assert!(socket.sendText("late").is_err());
    assert!(server.waitForRequest().ends_with(b"\x88\x82\0\0\0\0\x03\xe8"));
}

/// It has only the methods of the interface, that do nothing
struct DefaultListener;

impl WebSocket_Listener for DefaultListener {}

#[test]
fn given_aListenerWithoutMethods_when_thingsHappen_then_theConnectionGoesToItsEnd() {
    // Arrange
    let server = OneAnswerServer::new(b"HTTP/1.1 101 Switching Protocols\r\n\r\n\x81\x02yo\x88\x02\x03\xe8");
    let place = PortWithoutServer::new();

    // Action
    let socket = WebSocket::new_Listener(server.address("ws://127.0.0.1:"), DefaultListener).unwrap();
    let withoutServer =
        WebSocket::new_Listener(format!("ws://127.0.0.1:{}", place.getPort()), DefaultListener).unwrap();
    waitUntilClosed(&socket);
    waitUntilClosed(&withoutServer);

    // Assert
    assert!(socket.isOutputClosed());
    assert!(withoutServer.isOutputClosed());
    assert!(server.waitForRequest().starts_with(b"GET / HTTP/1.1\r\n"));
}
