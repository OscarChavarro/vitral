use std::sync::Arc;
use std::time::{Duration, Instant};

use vitral_base::java::lang::{AutoCloseable, IllegalArgumentException, Object, String, Thread, ThrowableType};
use vitral_base::java::net::{
    BindException, DatagramPacket, DatagramSocket, InetAddress, InetSocketAddress, SocketException,
};

fn byName(host: &str) -> InetAddress {
    InetAddress::getByName(host).unwrap()
}

fn loopback() -> InetAddress {
    InetAddress::getLoopbackAddress()
}

#[test]
fn AddressesOfPrivateNetworks() {
    // Action / Assert
    assert!(byName("10.0.0.1").isSiteLocalAddress());
    assert!(!byName("172.15.0.1").isSiteLocalAddress());
    assert!(byName("172.16.0.1").isSiteLocalAddress());
    assert!(byName("172.31.255.1").isSiteLocalAddress());
    assert!(!byName("172.32.0.1").isSiteLocalAddress());
    assert!(!byName("192.167.0.1").isSiteLocalAddress());
    assert!(byName("192.168.4.5").isSiteLocalAddress());
    assert!(!byName("127.0.0.1").isSiteLocalAddress());
    assert!(!byName("8.8.8.8").isSiteLocalAddress());
}

/// The values of Java
#[test]
fn NameThatAnAddressWasMadeWith() {
    // Action / Assert
    assert_eq!("localhost", loopback().getHostName());
    assert_eq!("localhost", byName("").getHostName());
    assert_eq!("LocalHost", byName("LocalHost").getHostName());
    assert!(byName("LocalHost").equals(&byName("127.0.0.1")));
}

#[test]
fn NameOfAnAddressMadeWithoutIt() {
    // Action
    let name = byName("127.0.0.1").getHostName();

    // Assert: it is a name that has the address, or the address itself
    assert!(InetAddress::getByName(&name).unwrap().equals(&loopback()));
    assert_eq!(name, InetAddress::getByAddress(&[127, 0, 0, 1]).unwrap().getHostName());
    assert_eq!("0.0.0.0", byName("0.0.0.0").getHostName());
}

#[test]
fn LocalHost() {
    // Arrange
    let name = std::fs::read("/proc/sys/kernel/hostname").unwrap();
    let name = String::from(name.trim_ascii_end());

    // Action / Assert
    match InetAddress::getLocalHost() {
        Ok(local) => {
            assert_eq!(name, local.getHostName());
            assert!(local.equals(&InetAddress::getByName(&name).unwrap()));
        }
        // The name of this machine has no address
        Err(e) => assert!(e.getMessage().startsWith(format!("{name}: {name}: "))),
    }
}

#[test]
fn addresses() {
    // Arrange
    let bytes = [10, 1, 2, 250];
    let address = InetAddress::getByAddress(&bytes).unwrap();

    // Action
    let hostAddress1 = byName("127.0.0.1").getHostAddress();
    let hostAddress2 = byName("").getHostAddress();
    let hostAddress3 = byName("255.255.255.255").getHostAddress();
    let isLoopbackAddress = byName("localhost").isLoopbackAddress();
    let isAnyLocalAddress = byName("0.0.0.0").isAnyLocalAddress();
    let equal1 = byName("127.0.0.1").equals(&loopback());
    let equal2 = byName("10.1.2.3").equals(&byName("10.1.2.4"));
    // The values of Java
    let hashCode1 = loopback().hashCode();
    let hashCode2 = byName("255.255.255.255").hashCode();
    let hostAddress4 = address.getHostAddress();
    let address2 = address.getAddress();

    // Assert
    assert_eq!("127.0.0.1", hostAddress1);
    assert_eq!("127.0.0.1", hostAddress2);
    assert_eq!("255.255.255.255", hostAddress3);
    assert!(isLoopbackAddress);
    assert!(isAnyLocalAddress);
    assert!(equal1);
    assert!(!equal2);
    assert_eq!(2130706433, hashCode1);
    assert_eq!(-1, hashCode2);
    assert_eq!("10.1.2.250", hostAddress4);
    assert_eq!(250, address2[3]);
    assert!(InetAddress::getByAddress(&bytes[..3]).is_err());
}

/// The system refuses these names without asking a server
#[test]
fn namesWithoutAddress() {
    // Action
    let wrongName = InetAddress::getByName("not a host name").unwrap_err();
    let otherFamily = InetAddress::getByName("::1").unwrap_err();

    // Assert
    assert_eq!("not a host name: Name or service not known", *wrongName.getMessage());
    assert_eq!(
        "::1: Address family for hostname not supported",
        *otherFamily.getMessage()
    );
}

#[test]
fn portsOfAHost() {
    // Arrange
    let address = InetSocketAddress::new_InetAddress(&loopback(), 80).unwrap();

    // Action / Assert
    assert!(address.getAddress().isLoopbackAddress());
    assert_eq!(80, address.getPort());
    assert!(address.equals(&InetSocketAddress::new_InetAddress(&byName("127.0.0.1"), 80).unwrap()));
    assert!(!address.equals(&InetSocketAddress::new_InetAddress(&loopback(), 81).unwrap()));
    assert!(!address.equals(&InetSocketAddress::new(80).unwrap()));
    assert!(InetSocketAddress::new(0).unwrap().getAddress().isAnyLocalAddress());
    assert_eq!(
        "port out of range:-1",
        *InetSocketAddress::new(-1).unwrap_err().getMessage()
    );
}

#[test]
fn socketsHaveTheirOwnPorts() {
    // Arrange
    let a = DatagramSocket::new().unwrap();
    let b = DatagramSocket::new().unwrap();

    // Action
    let portOfA = a.getLocalPort();
    let portOfB = b.getLocalPort();

    // Assert
    assert!(portOfA > 0);
    assert_ne!(portOfA, portOfB);
}

/// Sends the bytes to a port of this computer
fn sendTo(socket: &DatagramSocket, bytes: &[u8], port: i32) {
    let mut data = bytes.to_vec();
    let length = data.len() as i32;
    socket
        .send(&DatagramPacket::new_InetAddress_int(&mut data, length, &loopback(), port).unwrap())
        .unwrap();
}

#[test]
fn whatDoesNotFitIsLost() {
    // Arrange
    let a = DatagramSocket::new().unwrap();
    let b = DatagramSocket::new().unwrap();
    let mut data = [1, 2, 3, 4, 5, 6];
    let mut buffer = [0, 0, 0, 0, 99];
    let mut received = DatagramPacket::new(&mut buffer, 4).unwrap();
    let hadAddress = received.getAddress().is_some();

    // Action
    a.send(&DatagramPacket::new_int_InetAddress_int(&mut data, 1, 5, &loopback(), b.getLocalPort()).unwrap())
        .unwrap();
    b.receive(&mut received).unwrap();

    // Assert
    assert!(!hadAddress);
    assert_eq!(4, received.getLength());
    assert_eq!([2, 3, 4, 5, 99], received.getData());
    assert!(received.getAddress().unwrap().isLoopbackAddress());
    assert_eq!(a.getLocalPort(), received.getPort());
}

#[test]
fn sendsAndReceives() {
    // Arrange
    let a = DatagramSocket::new().unwrap();
    let b = DatagramSocket::new().unwrap();
    let mut buffer = [0, 0, 0, 0, 99];
    let mut answerBuffer = [0; 4];
    let mut received = DatagramPacket::new(&mut buffer, 4).unwrap();
    let mut answer = DatagramPacket::new(&mut answerBuffer, 4).unwrap();
    sendTo(&a, &[2, 3, 4, 5, 6], b.getLocalPort());
    b.receive(&mut received).unwrap();

    // Action
    // A short datagram does not limit the next one; setLength does
    sendTo(&a, &[1, 2], b.getLocalPort());
    b.receive(&mut received).unwrap();
    let lengthOfTwo = received.getLength();
    sendTo(&a, &[1, 2, 3, 4], b.getLocalPort());
    b.receive(&mut received).unwrap();
    let lengthOfFour = received.getLength();
    received.setLength(1).unwrap();
    sendTo(&a, &[1, 2, 3, 4], b.getLocalPort());
    b.receive(&mut received).unwrap();
    let lengthWithLimit = received.getLength();
    // The received packet goes back to its sender
    b.send(&received).unwrap();
    a.receive(&mut answer).unwrap();

    // Assert
    assert_eq!(2, lengthOfTwo);
    assert_eq!(4, lengthOfFour);
    assert_eq!(1, lengthWithLimit);
    assert_eq!(1, answer.getLength());
    assert_eq!(b.getLocalPort(), answer.getPort());
}

#[test]
fn wrongArguments() {
    // Arrange
    let socket = DatagramSocket::new().unwrap();
    let mut data = [0; 2];

    // Action / Assert
    let problem = DatagramSocket::new_int(70000).map(|_| ()).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
    let problem = DatagramSocket::new_int(socket.getLocalPort()).map(|_| ()).unwrap_err();
    assert!(problem.isInstanceOf::<BindException>());
    assert_eq!("Address already in use", *problem.getMessage());
    assert!(DatagramPacket::new(&mut data, -1).is_err());
    assert!(DatagramPacket::new_InetAddress_int(&mut data, 1, &loopback(), 70000).is_err());
    let problem = socket.send(&DatagramPacket::new(&mut data, 2).unwrap()).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
}

/// As in Java
#[test]
fn rangesOutsideOfTheBufferAreRejected() {
    // Arrange
    let mut data = [0; 2];
    let mut other = [0; 2];

    // Action / Assert
    assert!(DatagramPacket::new(&mut data, 3).is_err());
    assert!(DatagramPacket::new_int(&mut data, 2, 1).is_err());
    assert!(DatagramPacket::new_int(&mut data, i32::MAX, i32::MAX).is_err());
    let mut packet = DatagramPacket::new_int(&mut data, 1, 1).unwrap();
    assert!(packet.setLength(2).is_err());
    assert!(packet.setData(&mut other, 0, 3).is_err());
    assert_eq!((1, 1), (packet.getOffset(), packet.getLength()));
}

#[test]
fn errorsOfTheSystemHaveItsText() {
    // Arrange
    let socket = DatagramSocket::new().unwrap();
    let mut tooLong = vec![0; 70000];
    let mut short = [0];

    // Action
    let problem1 = socket
        .send(&DatagramPacket::new_InetAddress_int(&mut tooLong, 70000, &loopback(), 9).unwrap())
        .unwrap_err();
    let problem2 = socket
        .send(&DatagramPacket::new_InetAddress_int(&mut short, 1, &loopback(), 0).unwrap())
        .unwrap_err();

    // Assert
    assert_eq!("Message too long", *problem1.getMessage());
    assert_eq!("Invalid argument", *problem2.getMessage());
    assert!(problem2.isInstanceOf::<SocketException>());
}

fn receiveOne(socket: &DatagramSocket) -> Result<u8, SocketException> {
    let mut data = [0; 1];
    let mut packet = DatagramPacket::new(&mut data, 1).unwrap();
    socket.receive(&mut packet)?;
    Ok(packet.getData()[0])
}

#[test]
fn closeEndsTheReceptions() {
    // Arrange
    let socket = Arc::new(DatagramSocket::new().unwrap());
    let receivers: Vec<_> = (0..4)
        .map(|_| {
            let socket = Arc::clone(&socket);
            std::thread::spawn(move || receiveOne(&socket).unwrap_err())
        })
        .collect();
    let mut data = [0];

    // Action
    Thread::sleep(50);
    let start = Instant::now();
    socket.close();
    let ended: Vec<_> = receivers.into_iter().map(|thread| thread.join().unwrap()).collect();

    // Assert
    assert!(ended.iter().all(|problem| *problem.getMessage() == "Socket closed"));
    assert!(start.elapsed() < Duration::from_secs(5));
    assert!(socket.isClosed());
    assert_eq!(-1, socket.getLocalPort());

    // Action / Assert
    let packet = DatagramPacket::new_InetAddress_int(&mut data, 1, &loopback(), 9).unwrap();
    assert!(socket.send(&packet).unwrap_err().isInstanceOf::<SocketException>());
    assert!(receiveOne(&socket).is_err());

    socket.close();
}

/// Each datagram is received once, by any of the threads, and the close adds none
#[test]
fn severalThreadsShareTheDatagrams() {
    // Arrange
    let socket = Arc::new(DatagramSocket::new().unwrap());
    let sender = DatagramSocket::new().unwrap();
    let values = Arc::new(std::sync::Mutex::new(Vec::new()));
    let receivers: Vec<_> = (0..3)
        .map(|_| {
            let socket = Arc::clone(&socket);
            let values = Arc::clone(&values);
            std::thread::spawn(move || {
                while let Ok(value) = receiveOne(&socket) {
                    values.lock().unwrap().push(value);
                }
            })
        })
        .collect();

    // Action
    for value in 0..100 {
        sendTo(&sender, &[value], socket.getLocalPort());
    }
    for _ in 0..1000 {
        if values.lock().unwrap().len() >= 100 {
            break;
        }
        Thread::sleep(10);
    }
    socket.close();
    for thread in receivers {
        thread.join().unwrap();
    }

    // Assert
    let mut values = values.lock().unwrap().clone();
    values.sort_unstable();
    assert_eq!((0..100).collect::<Vec<u8>>(), values);
}

#[test]
fn addressesAreComparedByTheirNumbers() {
    // Arrange
    let named = loopback();
    let numeric = InetAddress::getByAddress(&[127, 0, 0, 1]).unwrap();
    let other = InetAddress::getByAddress(&[127, 0, 0, 2]).unwrap();

    // Action / Assert
    assert!(named == numeric);
    assert!(named != other);
    assert!(Object::equals(&named, &numeric));
    assert_eq!(2130706433, Object::hashCode(&named));
    assert!(
        InetSocketAddress::new_InetAddress(&named, 80).unwrap()
            == InetSocketAddress::new_InetAddress(&numeric, 80).unwrap()
    );
}

/// It is not a text that a server of names could know
#[test]
fn aNameThatIsNotUtf8HasNoAddress() {
    let problem = InetAddress::getByName(b"a\xff").unwrap_err();

    assert!(problem.getMessage().endsWith(": Name or service not known"));
}

#[test]
fn theBufferOfAPacketCanBeChanged() {
    // Arrange
    let mut data = [1, 2];
    let mut packet = DatagramPacket::new(&mut data, 2).unwrap();

    // Action
    packet.getData_mut()[1] = 9;

    // Assert
    assert_eq!([1, 9], packet.getData());
}

#[test]
fn closesAsAnAutoCloseable() {
    // Arrange
    let mut socket = DatagramSocket::new().unwrap();

    // Action
    AutoCloseable::close(&mut socket).unwrap();

    // Assert
    assert!(socket.isClosed());
    assert_eq!(-1, socket.getLocalPort());
}
