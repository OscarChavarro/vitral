use std::sync::atomic::{AtomicBool, AtomicI32, Ordering};
use std::sync::{Mutex, PoisonError};

use crate::java::io::IOException;
use crate::java::lang::{String, StringBuilder};
use crate::java::net::Socket;
use crate::java::net::http::_CNumber;

/// Client side of a WebSocket connection (RFC 6455) over a `java.net.Socket`: connects to
/// a `ws://` URL, and reads and writes the messages (internal to `WebSocket`, as the
/// package-private `jdk.internal.net.http.websocket.Transport` of the JDK).
///
/// Rust port note: the methods take `&self`, so a thread can wait for a message in
/// `readText` while others send and close.
pub struct _WebSocketConnection {
    socket: Socket,
    open: AtomicBool,
    closeStatusCode: AtomicI32,
    closeReason: Mutex<String>,
}

struct ParsedUrl {
    host: String,
    port: i32,
    path: String,
}

/// The longest text of a frame; the frames with a longer one are skipped.
const MAXIMUM_PAYLOAD: u64 = 1024 * 1024;

const MAXIMUM_HTTP_HEADER: usize = 8191;

impl _WebSocketConnection {
    fn new(socket: Socket) -> _WebSocketConnection {
        _WebSocketConnection {
            open: AtomicBool::new(socket.isConnected()),
            socket,
            closeStatusCode: AtomicI32::new(1006),
            closeReason: Mutex::new(String::new()),
        }
    }

    /// `None` when the URL is wrong or there is no such server.
    pub fn connect(serviceUrl: impl AsRef<[u8]>) -> Option<_WebSocketConnection> {
        let url = _WebSocketConnection::parseUrl(&String::from(serviceUrl.as_ref()))?;
        let socket = Socket::new(&url.host, url.port);
        if !socket.isConnected() || !_WebSocketConnection::sendHandshake(&socket, &url).unwrap_or(false) {
            return None;
        }
        Some(_WebSocketConnection::new(socket))
    }

    /// Reads a text message, that may come in fragments. `None` when the server closes the
    /// connection or it fails.
    pub fn readText(&self) -> Option<String> {
        if !self.isOpen() {
            return None;
        }
        let text = self.readMessage();
        if text.is_none() {
            self.open.store(false, Ordering::SeqCst);
        }
        text
    }

    fn readMessage(&self) -> Option<String> {
        // A message is a text frame and its continuation frames, up to the one marked as
        // the last (FIN); the other frames (pings and pongs) are skipped
        let mut message = StringBuilder::new();
        let mut inMessage = false;
        loop {
            let header: [u8; 2] = self.readArray()?;
            let last = (header[0] & 0x80) != 0;
            let opcode = header[0] & 0x0F;
            let masked = (header[1] & 0x80) != 0;
            let payloadLen = match header[1] & 0x7F {
                126 => u64::from(u16::from_be_bytes(self.readArray()?)),
                127 => u64::from_be_bytes(self.readArray()?),
                length => u64::from(length),
            };
            let mask: [u8; 4] = if masked { self.readArray()? } else { [0; 4] };

            if opcode == 8 {
                self.readClosing(payloadLen, mask);
                return None;
            }
            let isText = (opcode == 1 && !inMessage) || (opcode == 0 && inMessage);
            if !isText || payloadLen > MAXIMUM_PAYLOAD {
                self.discard(payloadLen)?;
                continue;
            }

            let payload = self.readPayload(payloadLen as usize, mask)?;
            message.append(payload.as_slice());
            if last {
                return Some(message.toString());
            }
            inMessage = true;
        }
    }

    /// The content of a close frame. The code and the reason are optional, and at most 125
    /// bytes.
    fn readClosing(&self, payloadLen: u64, mask: [u8; 4]) {
        self.closeStatusCode.store(1005, Ordering::SeqCst);
        if (2..=125).contains(&payloadLen)
            && let Some(closing) = self.readPayload(payloadLen as usize, mask)
        {
            let code = i32::from(closing[0]) * 256 + i32::from(closing[1]);
            self.closeStatusCode.store(code, Ordering::SeqCst);
            *self.closeReason.lock().unwrap_or_else(PoisonError::into_inner) = String::from(&closing[2..]);
        }
    }

    /// The content of a frame, without its mask.
    fn readPayload(&self, length: usize, mask: [u8; 4]) -> Option<Vec<u8>> {
        let mut payload = vec![0; length];
        self.readExact(&mut payload)?;
        for (byte, maskByte) in payload.iter_mut().zip(mask.iter().cycle()) {
            *byte ^= maskByte;
        }
        Some(payload)
    }

    /// Sends a close frame, as Java's `WebSocket.sendClose`: the server ends the
    /// connection. `close` ends it from this side. False if the frame can not be sent.
    pub fn sendClose(&self, statusCode: i32, reason: impl AsRef<[u8]>) -> bool {
        if !self.isOpen() {
            return false;
        }

        // The frames of a client are masked: a zero mask leaves the payload (the status
        // code and the reason) as it is
        let reason = String::from(reason.as_ref());
        let length = (2 + reason.length() as usize).min(125);
        let mut frame = vec![0x88, 0x80 | length as u8, 0, 0, 0, 0];
        frame.extend_from_slice(&(statusCode as u16).to_be_bytes());
        frame.extend_from_slice(&reason.c_str()[..length - 2]);
        self.sendFrame(&frame, &[]).is_ok()
    }

    /// Sends a message in one frame. False if it can not be sent.
    pub fn sendMessage(&self, isText: bool, bytes: &[u8]) -> bool {
        if !self.isOpen() {
            return false;
        }

        // With a zero mask, as in `sendClose`
        let mut header = vec![if isText { 0x81 } else { 0x82 }];
        let length = bytes.len();
        if length < 126 {
            header.push(0x80 | length as u8);
        } else if length < 65536 {
            header.push(0x80 | 126);
            header.extend_from_slice(&(length as u16).to_be_bytes());
        } else {
            header.push(0x80 | 127);
            header.extend_from_slice(&(length as u64).to_be_bytes());
        }
        header.extend_from_slice(&[0; 4]);
        self.sendFrame(&header, bytes).is_ok()
    }

    fn sendFrame(&self, header: &[u8], bytes: &[u8]) -> Result<(), IOException> {
        let output = self.socket.getOutputStream();
        // In one write: the system would keep a second one until the server acknowledges
        // the first, which may take 40 milliseconds
        let frame = [header, bytes].concat();
        output.write_bytes(&frame, 0, frame.len() as i32)?;
        output.flush()
    }

    /// The code that the server gave to end the connection, 1005 when it gave none, or 1006
    /// when the connection was lost (RFC 6455).
    pub fn getCloseStatusCode(&self) -> i32 {
        self.closeStatusCode.load(Ordering::SeqCst)
    }

    pub fn getCloseReason(&self) -> String {
        self.closeReason.lock().unwrap_or_else(PoisonError::into_inner).clone()
    }

    pub fn close(&self) {
        self.open.store(false, Ordering::SeqCst);
        self.socket.close();
    }

    pub fn isOpen(&self) -> bool {
        self.open.load(Ordering::SeqCst)
    }

    fn parseUrl(url: &String) -> Option<ParsedUrl> {
        if !url.startsWith("ws://") {
            return None;
        }

        let hostStart = 5;
        let pathStart = url.indexOf_int('/', hostStart);
        let (hostPort, path) = if pathStart == -1 {
            (url.substring(hostStart), String::from("/"))
        } else {
            (url.substring_int(hostStart, pathStart), url.substring(pathStart))
        };

        let colon = hostPort.indexOf(':');
        let (host, port) = if colon == -1 {
            (hostPort, 80)
        } else {
            (
                hostPort.substring_int(0, colon),
                _CNumber::atoi(&hostPort.substring(colon + 1)),
            )
        };
        (!host.isEmpty() && port > 0).then_some(ParsedUrl { host, port, path })
    }

    fn readHttpHeader(socket: &Socket) -> Result<Option<String>, IOException> {
        let mut buffer = Vec::new();
        let input = socket.getInputStream();
        while buffer.len() < MAXIMUM_HTTP_HEADER && !buffer.ends_with(b"\r\n\r\n") {
            let c = input.read()?;
            if c < 0 {
                return Ok(None);
            }
            buffer.push(c as u8);
        }
        Ok(Some(String::from(buffer)))
    }

    fn sendHandshake(socket: &Socket, url: &ParsedUrl) -> Result<bool, IOException> {
        let request = String::from("GET ")
            + &url.path
            + " HTTP/1.1\r\n"
            + "Host: "
            + &url.host
            + "\r\n"
            + "Upgrade: websocket\r\n"
            + "Connection: Upgrade\r\n"
            + "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\n"
            + "Sec-WebSocket-Version: 13\r\n\r\n";

        let output = socket.getOutputStream();
        output.write_bytes(request.c_str(), 0, request.length())?;
        output.flush()?;

        let response = _WebSocketConnection::readHttpHeader(socket)?;
        Ok(response.is_some_and(|response| response.contains("101")))
    }

    fn readArray<const N: usize>(&self) -> Option<[u8; N]> {
        let mut bytes = [0; N];
        self.readExact(&mut bytes)?;
        Some(bytes)
    }

    /// `None` when the connection ends before.
    fn readExact(&self, buffer: &mut [u8]) -> Option<()> {
        let input = self.socket.getInputStream();
        let length = buffer.len() as i32;
        let mut done = 0;
        while done < length {
            let n = input.read_bytes(buffer, done, length - done).ok()?;
            if n <= 0 {
                return None;
            }
            done += n;
        }
        Some(())
    }

    fn discard(&self, length: u64) -> Option<()> {
        let mut buffer = [0; 512];
        let mut left = length;
        while left > 0 {
            let chunk = left.min(buffer.len() as u64);
            self.readExact(&mut buffer[..chunk as usize])?;
            left -= chunk;
        }
        Some(())
    }
}
