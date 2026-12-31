use std::sync::Arc;
use std::time::{Duration, Instant};

use super::PortWithoutServer::PortWithoutServer;
use vitral_base::java::io::IOException;
use vitral_base::java::lang::{Thread, ThrowableType};
use vitral_base::java::net::{InetAddress, ServerSocket, Socket, SocketException, SocketTimeoutException};

// Connections of this computer with itself, at a free port.

#[test]
fn bytesGoInBothDirections() {
    // Arrange
    let server = ServerSocket::new(0);
    assert!(server.isBound());
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    assert!(client.isConnected());
    let accepted = server.accept().unwrap().unwrap();
    let mut received = [0; 3];

    // Action
    client.getOutputStream().write(200).unwrap();
    client.getOutputStream().write_bytes(b"xabc", 1, 3).unwrap();
    client.getOutputStream().flush().unwrap();
    let first = accepted.getInputStream().read().unwrap();
    let mut count = 0;
    while count < 3 {
        let n = accepted
            .getInputStream()
            .read_bytes(&mut received, count, 3 - count)
            .unwrap();
        assert!(n > 0);
        count += n;
    }
    accepted.getOutputStream().write(i32::from(b'!')).unwrap();
    let answer = client.getInputStream().read().unwrap();
    accepted.close();
    let end = client.getInputStream().read().unwrap();

    // Assert
    assert_eq!(200, first);
    assert_eq!(b'a', received[0]);
    assert_eq!(b'c', received[2]);
    assert_eq!(i32::from(b'!'), answer);
    assert_eq!(-1, end);
    assert!(accepted.isClosed());
}

/// Java throws `BindException`; the port writes the error and the socket is not bound
#[test]
fn aPortHasOneServer() {
    // Arrange
    let first = ServerSocket::new(0);
    assert!(first.isBound());

    // Action
    let second = ServerSocket::new(first.getLocalPort());

    // Assert
    assert!(!second.isBound());
    assert!(second.isClosed());
    assert_eq!(-1, second.getLocalPort());
}

/// Java throws `ConnectException` or `UnknownHostException`; the port gives a closed
/// socket
#[test]
fn withoutServerThereIsNoConnection() {
    // Arrange
    let place = PortWithoutServer::new();
    let port = place.getPort();

    // Action
    let socket = Socket::new("127.0.0.1", port);
    let withoutHost = Socket::new("not a host name", port);

    // Assert
    assert!(socket.isClosed());
    assert!(!socket.isConnected());
    assert!(withoutHost.isClosed());
}

#[test]
fn given_theLoopbackAddress_when_itIsBound_then_onlyItAcceptsClients() {
    // Arrange
    let server = ServerSocket::new_int_InetAddress(0, 4, &InetAddress::getLoopbackAddress());
    assert!(server.isBound());

    // Action
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    // Another address of this computer: a server on all of them accepts it
    let other = Socket::new("127.0.0.2", server.getLocalPort());

    // Assert
    assert!(client.isConnected());
    assert!(!other.isConnected());
}

#[test]
fn given_aTimeLimit_when_nothingArrives_then_theWaitEndsAndTheSocketsWork() {
    // Arrange
    let server = ServerSocket::new(0);
    server.setSoTimeout(20);

    // Action, Assert
    let problem = server.accept().map(|_| ()).unwrap_err();
    assert_eq!("Accept timed out", *problem.getMessage());
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    let accepted = server.accept().unwrap().unwrap();
    client.setSoTimeout(20);
    let problem: IOException = client.getInputStream().read().unwrap_err();
    assert!(problem.isInstanceOf::<SocketTimeoutException>());
    accepted.getOutputStream().write(i32::from(b'a')).unwrap();
    client.setSoTimeout(0);
    assert_eq!(i32::from(b'a'), client.getInputStream().read().unwrap());
}

/// The system gives the limit of a server to its clients
#[test]
fn given_aServerWithATimeLimit_when_aClientIsAccepted_then_itsReadsHaveNoLimit() {
    // Arrange
    let server = ServerSocket::new(0);
    server.setSoTimeout(20);
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    let accepted = server.accept().unwrap().unwrap();

    // Action
    let mut writer = Thread::new(move || {
        Thread::sleep(100);
        client.getOutputStream().write(7).unwrap();
    });
    writer.start().unwrap();
    let value = accepted.getInputStream().read().unwrap();
    writer.join();

    // Assert
    assert_eq!(7, value);
}

#[test]
fn given_aClosedOutput_when_theOtherSideReads_then_itFindsTheEndAndCanAnswer() {
    // Arrange
    let server = ServerSocket::new(0);
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    let accepted = server.accept().unwrap().unwrap();

    // Action
    client.shutdownOutput();

    // Assert
    assert_eq!(-1, accepted.getInputStream().read().unwrap());
    accepted.getOutputStream().write(i32::from(b'b')).unwrap();
    assert_eq!(i32::from(b'b'), client.getInputStream().read().unwrap());
    client.shutdownInput();
    assert_eq!(-1, client.getInputStream().read().unwrap());
}

/// It is not a SIGPIPE, that would end the program. Unlike C++, the exception is the one
/// of Java
#[test]
fn given_aClientThatIsGone_when_theServerWrites_then_anExceptionIsThrown() {
    // Arrange
    let server = ServerSocket::new(0);
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    let accepted = server.accept().unwrap().unwrap();
    drop(client);

    // Action
    let mut result = Ok(());
    for _ in 0..1000 {
        result = accepted.getOutputStream().write(i32::from(b'c'));
        if result.is_err() {
            break;
        }
        Thread::sleep(1);
    }

    // Assert
    let problem = result.unwrap_err();
    assert!(problem.isInstanceOf::<SocketException>());
    assert_eq!("socket write error", *problem.getMessage());
}

#[test]
fn given_severalThreadsThatAccept_when_theServerIsClosed_then_allEndAtOnce() {
    // Arrange
    let server = Arc::new(ServerSocket::new(0));
    let waiting: Vec<_> = (0..4)
        .map(|_| {
            let server = Arc::clone(&server);
            std::thread::spawn(move || server.accept().unwrap().is_none())
        })
        .collect();
    Thread::sleep(50);

    // Action
    let start = Instant::now();
    server.close();
    let ended = waiting.into_iter().all(|thread| thread.join().unwrap());

    // Assert
    assert!(ended);
    assert!(start.elapsed() < Duration::from_secs(5));
    assert!(server.isClosed());
    assert_eq!(-1, server.getLocalPort());
    assert!(server.accept().unwrap().is_none());
    server.close();
}

#[test]
fn given_aThreadThatReads_when_anotherOneWritesAndClosesTheSocket_then_theReadEnds() {
    // Arrange
    let server = ServerSocket::new(0);
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    let accepted = server.accept().unwrap().unwrap();
    let input = client.getInputStream();
    let output = client.getOutputStream();
    let reader = std::thread::spawn(move || (input.read().unwrap(), input.read().unwrap()));

    // Action
    output.write(1).unwrap();
    let asked = accepted.getInputStream().read().unwrap();
    accepted.getOutputStream().write(asked + 1).unwrap();
    Thread::sleep(50);
    client.close();
    let read = reader.join().unwrap();

    // Assert
    assert_eq!((2, -1), read);
    assert!(output.write(3).is_err());
    assert_eq!(-1, client.getInputStream().read().unwrap());
}

#[test]
fn given_aClosedStream_when_theSocketIsAsked_then_itIsClosed() {
    // Arrange
    let server = ServerSocket::new(0);
    let first = Socket::new("127.0.0.1", server.getLocalPort());
    let second = Socket::new("127.0.0.1", server.getLocalPort());

    // Action
    first.getInputStream().close().unwrap();
    second.getOutputStream().close().unwrap();

    // Assert
    assert!(first.isClosed());
    assert!(second.isClosed());
}

/// Java throws a `SocketException`, "Connection reset"; the port gives the end of the stream
#[test]
fn given_aConnectionThatIsReset_when_reading_then_itIsTheEnd() {
    // Arrange
    let server = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
    let client = Socket::new("127.0.0.1", i32::from(server.local_addr().unwrap().port()));
    let (mut accepted, _) = server.accept().unwrap();
    client.getOutputStream().write(1).unwrap();
    client.getOutputStream().write(2).unwrap();
    std::io::Read::read_exact(&mut accepted, &mut [0]).unwrap();

    // Action: with a byte that nobody read
    drop(accepted);

    // Assert
    assert_eq!(-1, client.getInputStream().read().unwrap());
}

/// Java throws a `SocketException` for the time limits
#[test]
fn given_closedSockets_when_using_then_nothingHappens() {
    // Arrange
    let server = ServerSocket::new(0);
    let client = Socket::new("127.0.0.1", server.getLocalPort());
    server.close();
    client.close();

    // Action
    server.setSoTimeout(5);
    client.setSoTimeout(5);
    client.shutdownInput();

    // Assert
    assert!(server.accept().unwrap().is_none());
    assert_eq!(-1, client.getInputStream().read().unwrap());
    assert!(Socket::new("127.0.0.1", -1).isClosed());
}
