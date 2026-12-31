use std::sync::Arc;

use vitral_base::java::lang::{AutoCloseable, Thread, ThrowableType, UnsupportedOperationException};
use vitral_base::java::net::{
    BindException, InetAddress, InetSocketAddress, SocketException, SocketOption, StandardSocketOptions,
};
use vitral_base::java::nio::ByteBuffer;
use vitral_base::java::nio::channels::{
    AlreadyBoundException, AsynchronousCloseException, ClosedChannelException, DatagramChannel,
};

fn openLocal() -> DatagramChannel {
    let channel = DatagramChannel::open();
    let anyPort = InetSocketAddress::new_InetAddress(&InetAddress::getLoopbackAddress(), 0).unwrap();
    channel.bind(Some(&anyPort)).unwrap();
    channel
}

#[test]
fn DatagramsGoFromOneChannelToAnother() {
    // Arrange
    let sender = openLocal();
    let receiver = openLocal();
    let from = sender.getLocalAddress().unwrap().unwrap();
    let to = receiver.getLocalAddress().unwrap().unwrap();
    let mut message = [1, 2, 3, 4];
    let mut bytes = [0; 8];
    let mut source = ByteBuffer::wrap(&mut message, 4).unwrap();
    let mut destination = ByteBuffer::wrap(&mut bytes, 8).unwrap();
    source.position_int(1).unwrap();

    // Action
    let sent = sender.send(&mut source, &to).unwrap();
    let origin = receiver.receive(&mut destination).unwrap().unwrap();

    // Assert
    assert_eq!(3, sent);
    assert!(!source.hasRemaining());
    assert_eq!(3, destination.position());
    assert_eq!([2, 3, 4, 0], destination.array()[..4]);
    assert!(origin.equals(&from));
}

#[test]
fn TheRestOfALongDatagramIsLost() {
    // Arrange
    let channel = openLocal();
    let address = channel.getLocalAddress().unwrap().unwrap();
    let mut message = [1, 2, 3, 4];
    let mut bytes = [0; 2];
    let mut source = ByteBuffer::wrap(&mut message, 4).unwrap();
    let mut destination = ByteBuffer::wrap(&mut bytes, 2).unwrap();

    // Action
    channel.send(&mut source, &address).unwrap();
    let first = channel.receive(&mut destination).unwrap();
    channel.configureBlocking(false).unwrap();
    destination.clear();
    let second = channel.receive(&mut destination).unwrap();

    // Assert
    assert!(first.is_some());
    assert_eq!(2, destination.array()[1]);
    assert!(second.is_none());
    assert_eq!(0, destination.position());
}

#[test]
fn ADatagramIsLostWhenTheBufferIsFull() {
    // Arrange
    let channel = openLocal();
    let address = channel.getLocalAddress().unwrap().unwrap();
    let mut bytes = [5, 6];
    let mut buffer = ByteBuffer::wrap(&mut bytes, 2).unwrap();
    channel.send(&mut buffer, &address).unwrap();

    // Action
    let sender = channel.receive(&mut buffer).unwrap();
    channel.configureBlocking(false).unwrap();
    buffer.clear();
    let next = channel.receive(&mut buffer).unwrap();

    // Assert
    assert!(sender.unwrap().equals(&address));
    assert!(next.is_none());
}

#[test]
fn TheFirstOperationBindsTheChannel() {
    // Arrange
    let channel = DatagramChannel::open();
    let mut bytes = [0; 2];
    let mut buffer = ByteBuffer::wrap(&mut bytes, 2).unwrap();

    // Assert
    assert!(channel.isBlocking());
    assert!(channel.getLocalAddress().unwrap().is_none());

    // Action
    channel.configureBlocking(false).unwrap();
    let sender = channel.receive(&mut buffer).unwrap();
    let local = channel.getLocalAddress().unwrap().unwrap();

    // Assert
    assert!(sender.is_none());
    assert!(local.getAddress().isAnyLocalAddress());
    assert!(local.getPort() > 0);
    let problem = channel.bind(None).map(|_| ()).unwrap_err();
    assert!(problem.isInstanceOf::<AlreadyBoundException>());
}

#[test]
fn APortHasOneChannel() {
    // Arrange
    let first = openLocal();
    let second = DatagramChannel::open();
    let address = first.getLocalAddress().unwrap().unwrap();

    // Action / Assert
    let problem = second.bind(Some(&address)).map(|_| ()).unwrap_err();
    assert!(problem.isInstanceOf::<BindException>());
    assert!(InetSocketAddress::new(65536).is_err());
}

#[test]
fn BroadcastNeedsItsOption() {
    // Arrange
    let channel = openLocal();
    let everybody = InetSocketAddress::new_InetAddress(&InetAddress::getByName("255.255.255.255").unwrap(), 9).unwrap();
    let mut bytes = [0];
    let mut source = ByteBuffer::wrap(&mut bytes, 1).unwrap();

    // Action / Assert
    let problem = channel.send(&mut source, &everybody).unwrap_err();
    assert!(problem.isInstanceOf::<SocketException>());
    assert_eq!("Permission denied", *problem.getMessage());
    assert_eq!(1, source.remaining());
    assert!(
        channel
            .setOption(StandardSocketOptions::SO_BROADCAST_OPTION, true)
            .is_ok()
    );
}

/// The broadcast address of the loopback interface
#[test]
fn AnOptionGivenBeforeTheBindIsKept() {
    // Arrange
    let channel = DatagramChannel::open();
    channel
        .setOption(StandardSocketOptions::SO_BROADCAST_OPTION, true)
        .unwrap();
    let everybody = InetSocketAddress::new_InetAddress(&InetAddress::getByName("127.255.255.255").unwrap(), 9).unwrap();
    let mut bytes = [0];
    let mut source = ByteBuffer::wrap(&mut bytes, 1).unwrap();

    // Action / Assert
    assert_eq!(1, channel.send(&mut source, &everybody).unwrap());
}

#[test]
fn WrongOptionsAndPortsAreRejected() {
    // Arrange
    let channel = openLocal();
    let other: SocketOption<bool> = SocketOption::new("SO_BROADCAST");
    let mut bytes = [0];
    let mut source = ByteBuffer::wrap(&mut bytes, 1).unwrap();

    // Action
    let problem1 = channel.setOption(&other, true).map(|_| ()).unwrap_err();
    let problem2 = channel
        .send(&mut source, &InetSocketAddress::new(0).unwrap())
        .unwrap_err();

    // Assert: an option is only equal to itself
    assert!(problem1.isInstanceOf::<UnsupportedOperationException>());
    assert_eq!("'SO_BROADCAST' not supported", *problem1.getMessage());
    assert_eq!("Can't send to port 0", *problem2.getMessage());
    assert_eq!(1, source.remaining());
}

#[test]
fn CloseEndsTheOperationThatWaits() {
    // Arrange
    let channel = Arc::new(openLocal());
    let receivers: Vec<_> = (0..3)
        .map(|_| {
            let channel = Arc::clone(&channel);
            std::thread::spawn(move || {
                let mut bytes = [0];
                let mut buffer = ByteBuffer::wrap(&mut bytes, 1).unwrap();
                channel.receive(&mut buffer).map(|_| ()).unwrap_err()
            })
        })
        .collect();

    // Action
    Thread::sleep(50);
    channel.close();
    let ended: Vec<_> = receivers.into_iter().map(|thread| thread.join().unwrap()).collect();

    // Assert
    assert!(
        ended
            .iter()
            .all(|problem| problem.isInstanceOf::<AsynchronousCloseException>())
    );
    assert!(!channel.isOpen());
    let problem = channel.getLocalAddress().unwrap_err();
    assert!(problem.isInstanceOf::<ClosedChannelException>());
    channel.close();
}

/// A thread that sends does not wait for the one that receives
#[test]
fn AThreadSendsWhileAnotherOneReceives() {
    // Arrange
    let channel = Arc::new(openLocal());
    let address = channel.getLocalAddress().unwrap().unwrap();
    let receiver = {
        let channel = Arc::clone(&channel);
        std::thread::spawn(move || {
            let mut bytes = [0];
            let mut buffer = ByteBuffer::wrap(&mut bytes, 1).unwrap();
            channel.receive(&mut buffer).unwrap();
            buffer.array()[0]
        })
    };
    Thread::sleep(20);
    let mut bytes = [8];

    // Action
    channel
        .send(&mut ByteBuffer::wrap(&mut bytes, 1).unwrap(), &address)
        .unwrap();

    // Assert
    assert_eq!(8, receiver.join().unwrap());
}

#[test]
fn ADatagramThatIsTooLongIsNotSent() {
    // Arrange
    let channel = openLocal();
    let address = channel.getLocalAddress().unwrap().unwrap();
    let mut bytes = vec![0; 70000];
    let mut source = ByteBuffer::wrap(&mut bytes, 70000).unwrap();

    // Action
    let problem = channel.send(&mut source, &address).unwrap_err();

    // Assert
    assert!(problem.isInstanceOf::<SocketException>());
    assert_eq!("Message too long", *problem.getMessage());
    assert_eq!(70000, source.remaining());
}

#[test]
fn ClosesAsAnAutoCloseable() {
    // Arrange
    let mut channel = openLocal();

    // Action
    AutoCloseable::close(&mut channel).unwrap();

    // Assert
    assert!(!channel.isOpen());
    assert!(channel.getLocalAddress().is_err());
}
