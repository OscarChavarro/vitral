use std::net::{TcpListener, TcpStream};

/// A port of this computer where nobody listens. It is the one of the client of a
/// connection, so while this object lives the system does not give it to the servers of
/// the other tests, which run at the same time.
pub struct PortWithoutServer {
    client: TcpStream,
    _server: TcpListener,
}

impl PortWithoutServer {
    pub fn new() -> PortWithoutServer {
        let server = TcpListener::bind("127.0.0.1:0").unwrap();
        PortWithoutServer {
            client: TcpStream::connect(server.local_addr().unwrap()).unwrap(),
            _server: server,
        }
    }

    pub fn getPort(&self) -> i32 {
        i32::from(self.client.local_addr().unwrap().port())
    }
}
