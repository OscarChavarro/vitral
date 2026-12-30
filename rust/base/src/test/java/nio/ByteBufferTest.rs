use vitral_base::java::lang::{IndexOutOfBoundsException, ThrowableType};
use vitral_base::java::nio::{BufferUnderflowException, ByteBuffer};

#[test]
fn FlipLeavesWhatWasWritten() {
    // Arrange
    let mut bytes = [1, 2, 3, 4, 5];
    let address = bytes.as_ptr();
    let mut copy = [0; 4];
    let mut buffer = ByteBuffer::wrap(&mut bytes, 5).unwrap();

    // Act
    buffer.position_int(3).unwrap();
    buffer.flip();
    buffer.get(&mut copy, 1, 2).unwrap();

    // Assert
    assert_eq!(5, buffer.capacity());
    assert_eq!(3, buffer.limit());
    assert_eq!(2, buffer.position());
    assert_eq!(1, buffer.remaining());
    assert!(buffer.hasRemaining());
    assert_eq!([0, 1, 2, 0], copy);
    assert_eq!(address, buffer.array().as_ptr());

    // Act
    buffer.clear();
    buffer.array_mut()[0] = 9;

    // Assert
    assert_eq!(0, buffer.position());
    assert_eq!(5, buffer.limit());
    assert_eq!(9, bytes[0]);
}

#[test]
fn LimitTakesThePositionWithIt() {
    // Arrange
    let mut bytes = [0; 5];
    let mut buffer = ByteBuffer::wrap(&mut bytes, 5).unwrap();
    buffer.position_int(4).unwrap();

    // Act
    buffer.limit_int(2).unwrap();

    // Assert
    assert_eq!(2, buffer.position());
    assert!(!buffer.hasRemaining());
}

#[test]
fn RangesAreChecked() {
    // Arrange
    let mut bytes = [0; 5];
    let mut copy = [0; 8];
    assert!(ByteBuffer::wrap(&mut bytes, -1).is_err());
    assert!(ByteBuffer::wrap(&mut bytes, 6).is_err());
    let mut buffer = ByteBuffer::wrap(&mut bytes, 5).unwrap();

    // Act / Assert
    assert_eq!(
        "newPosition < 0: (-1 < 0)",
        *buffer.position_int(-1).err().unwrap().getMessage()
    );
    assert_eq!(
        "newPosition > limit: (6 > 5)",
        *buffer.position_int(6).err().unwrap().getMessage()
    );
    assert_eq!(
        "newLimit < 0: (-1 < 0)",
        *buffer.limit_int(-1).err().unwrap().getMessage()
    );
    assert_eq!(
        "newLimit > capacity: (6 > 5)",
        *buffer.limit_int(6).err().unwrap().getMessage()
    );
    for (offset, length) in [(-1, 1), (0, -1), (7, 2)] {
        let exception = buffer.get(&mut copy, offset, length).err().unwrap();
        assert!(exception.isInstanceOf::<IndexOutOfBoundsException>());
    }
    let exception = buffer.get(&mut copy, 0, 6).err().unwrap();
    assert!(exception.isInstanceOf::<BufferUnderflowException>());
    assert_eq!(0, buffer.position());
}
