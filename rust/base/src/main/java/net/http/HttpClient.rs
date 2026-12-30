use std::sync::Arc;

use crate::java::io::{IOException, InputStream};
use crate::java::lang::{Exception, IllegalArgumentException, Runnable, String, StringBuilder, Thread, ThrowableType};
use crate::java::net::http::{_CNumber, HttpRequest, HttpResponse};
use crate::java::net::{ConnectException, Socket};
use crate::java::util::concurrent::{_CompletionState, CompletionStage};

/// Emulation of `java.net.http.HttpClient` over `java::net::Socket`: sends requests with
/// HTTP/1.1, each one in its own connection. As in Java, a redirection is not followed.
///
/// There is no TLS, so only the `http` addresses can be used.
#[derive(Clone, Default)]
pub struct HttpClient;

/// Emulation of `java.net.http.HttpClient.Builder`.
#[derive(Clone, Default)]
pub struct HttpClient_Builder;

impl HttpClient_Builder {
    pub fn build(&self) -> HttpClient {
        HttpClient
    }
}

const BLOCK: i64 = 4096;

/// A line without its end. An error when the answer ends in it.
fn readLine(input: &mut impl InputStream) -> Result<String, IOException> {
    let mut line = StringBuilder::new();
    let mut value = input.read()?;
    while value != i32::from(b'\n') {
        if value < 0 {
            return Err(IOException::new("HTTP/1.1 header parser received no bytes"));
        }
        line.append(value as u8);
        value = input.read()?;
    }
    let text = line.toString();
    Ok(if text.endsWith("\r") {
        text.substring_int(0, text.length() - 1)
    } else {
        text
    })
}

/// Adds to `out` the next bytes.
///
/// `count`: number of bytes, or -1 for all of them.
fn readBytes(input: &mut impl InputStream, count: i64, out: &mut StringBuilder) -> Result<(), IOException> {
    let mut block = [0; BLOCK as usize];
    let mut left = count;
    while left != 0 {
        let wanted = if !(0..=BLOCK).contains(&left) { BLOCK } else { left };
        let length = input.read_bytes(&mut block, 0, wanted as i32)?;
        if length < 0 {
            if left > 0 {
                return Err(IOException::new("fixed content-length: the answer ended too soon"));
            }
            return Ok(());
        }
        out._append_int_int(block, 0, length);
        if left > 0 {
            left -= i64::from(length);
        }
    }
    Ok(())
}

fn readChunks(input: &mut impl InputStream, out: &mut StringBuilder) -> Result<(), IOException> {
    loop {
        let line = readLine(input)?;
        let (length, end) = _CNumber::strtol(&line, 16);
        if end == 0 || length < 0 {
            return Err(IOException::new("Invalid chunk header"));
        }
        if length == 0 {
            return Ok(());
        }
        readBytes(input, length, out)?;
        readLine(input)?;
    }
}

/// The answer to a request with the method `verb`.
fn readResponse(input: &mut impl InputStream, verb: &String) -> Result<HttpResponse, IOException> {
    let mut status = 0;
    let mut headers = String::new();
    // The answers from 100 to 199 only announce the good one
    while status < 200 {
        let statusLine = readLine(input)?;
        let space = statusLine.indexOf(' ');
        status = if space < 0 {
            0
        } else {
            _CNumber::atoi(&statusLine.substring(space + 1))
        };
        if !statusLine.startsWith("HTTP/1.") || status < 100 {
            return Err(IOException::new(
                String::from("Invalid status line: \"") + statusLine + "\"",
            ));
        }
        let mut lines = StringBuilder::new();
        let mut line = readLine(input)?;
        while !line.isEmpty() {
            lines.append(&line);
            lines.append("\r\n");
            line = readLine(input)?;
        }
        headers = lines.toString();
    }

    let mut body = StringBuilder::new();
    let head = HttpResponse::new_int_String_String(status, &headers, "");
    if !verb.equals("HEAD") && status != 204 && status != 304 {
        let length = head.firstHeaderValue("Content-Length");
        if head
            .firstHeaderValue("Transfer-Encoding")
            .toLowerCase()
            .endsWith("chunked")
        {
            readChunks(input, &mut body)?;
        } else {
            let count = if length.isEmpty() { -1 } else { _CNumber::atol(&length) };
            readBytes(input, count, &mut body)?;
        }
    }
    Ok(HttpResponse::new_int_String_String(status, headers, body.toString()))
}

/// The task of `HttpClient::sendAsync`.
struct AsyncRequest {
    client: HttpClient,
    request: HttpRequest,
    stateRef: Arc<_CompletionState<HttpResponse>>,
}

impl Runnable for AsyncRequest {
    fn run(&mut self) {
        match self.client.send(&self.request) {
            Ok(response) => self.stateRef.complete(response),
            Err(problem) => self.stateRef.completeExceptionally(problem.getMessage()),
        }
    }
}

impl HttpClient {
    pub fn newHttpClient() -> HttpClient {
        HttpClient
    }

    pub fn newBuilder() -> HttpClient_Builder {
        HttpClient_Builder
    }

    /// Sends the request and waits for the answer. The errors are
    /// `IllegalArgumentException` when the address is not an `http` one, `ConnectException`
    /// when there is no connection with the server, and `IOException` when the request can
    /// not be written, or the answer is not complete or is not HTTP.
    pub fn send(&self, request: &HttpRequest) -> Result<HttpResponse, Exception> {
        let url = request.uri();
        if !url.toLowerCase().startsWith("http://") {
            let colon = url.indexOf(':');
            let scheme = if colon < 0 {
                url.clone()
            } else {
                url.substring_int(0, colon)
            };
            return Err(IllegalArgumentException::new(String::from("invalid URI scheme ") + scheme).into());
        }
        let address = url.substring(7);
        let mut pathAt = 0;
        while pathAt < address.length() && !matches!(address.charAt(pathAt), b'/' | b'?' | b'#') {
            pathAt += 1;
        }
        let authority = address.substring_int(0, pathAt);
        let mut path = address.substring(pathAt);
        if path.indexOf('#') >= 0 {
            path = path.substring_int(0, path.indexOf('#'));
        }
        if !path.startsWith("/") {
            path = String::from("/") + path;
        }
        // The port is after the brackets of a numeric address of IPv6
        let colon = authority.indexOf_int(':', authority.lastIndexOf(']') + 1);
        let mut host = if colon < 0 {
            authority.clone()
        } else {
            authority.substring_int(0, colon)
        };
        let port = if colon < 0 {
            80
        } else {
            _CNumber::atoi(&authority.substring(colon + 1))
        };
        if host.isEmpty()
            || port <= 0
            || port > 65535
            || path.indexOf(' ') >= 0
            || path.indexOf('\n') >= 0
            || path.indexOf('\r') >= 0
        {
            return Err(IllegalArgumentException::new(String::from("unsupported URI ") + url).into());
        }
        if host.startsWith("[") && host.endsWith("]") {
            host = host.substring_int(1, host.length() - 1);
        }

        let socket = Socket::new(host, port);
        if !socket.isConnected() {
            return Err(ConnectException::new(String::from("Can not connect to ") + authority).into());
        }
        let mut text = StringBuilder::new();
        text.append(request.method());
        text.append(" ");
        text.append(path);
        text.append(" HTTP/1.1\r\nConnection: close\r\nHost: ");
        text.append(authority);
        text.append("\r\n");
        if !request.getBody().isEmpty() || request.method().equals("POST") || request.method().equals("PUT") {
            text.append("Content-Length: ");
            text.append(request.getBody().length());
            text.append("\r\n");
        }
        text.append(request.getHeaders());
        text.append("\r\n");
        text.append(request.getBody());
        let message = text.toString();
        let output = socket.getOutputStream();
        output.write_bytes(message.c_str(), 0, message.length())?;
        output.flush()?;
        Ok(readResponse(&mut socket.getInputStream(), request.method())?)
    }

    /// As `send`, in another thread, that goes on when nobody waits for it. The stage fails
    /// when `send` would give an error, or when the system can not make the thread.
    pub fn sendAsync(&self, request: &HttpRequest) -> CompletionStage<HttpResponse> {
        let stateRef = Arc::new(_CompletionState::new());
        let stage = CompletionStage::new(Arc::clone(&stateRef));
        let mut thread = Thread::new(AsyncRequest {
            client: self.clone(),
            request: request.clone(),
            stateRef: Arc::clone(&stateRef),
        });
        if let Err(problem) = thread.start() {
            stateRef.completeExceptionally(problem.getMessage());
        }
        stage
    }
}
