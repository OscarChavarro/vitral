use vitral_base::java::io::{
    BufferedInputStream, BufferedOutputStream, ByteArrayInputStream, ByteArrayOutputStream, DataOutputStream,
    IOException, InputStream, InputStreamReader, OutputStream,
};
use vitral_base::java::lang::ThrowableType;

#[test]
fn inputReadsWithoutCopying() {
    // Arrange
    let bytes = [10, 20, 31, 40, 50];
    let mut is = ByteArrayInputStream::new_int_int(&bytes, 1, 3);

    // Act
    let available = is.available();
    let readValue1 = is.read();
    let readValue2 = is.read();
    is.mark(0);
    let readValue3 = is.read();
    let readValue4 = is.read();
    is.reset();
    let readValue5 = is.read();
    let skipped = is.skip(5);

    // Assert
    assert_eq!(3, available);
    assert_eq!(20, readValue1);
    assert_eq!(31, readValue2);
    assert_eq!(40, readValue3);
    assert_eq!(-1, readValue4);
    assert_eq!(40, readValue5);
    assert_eq!(0, skipped);
}

/// As in Java, a part that does not fit ends at the end of the array.
#[test]
fn inputPartsOutsideTheArray() {
    let bytes = vec![1, 2, 3];

    assert_eq!(2, ByteArrayInputStream::new_int_int(&bytes, 1, 100).available());
    assert_eq!(2, ByteArrayInputStream::new_int_int(&bytes, 1, i32::MAX).available());
    assert_eq!(-1, ByteArrayInputStream::new_int_int(&bytes, 7, 1).read());
    assert_eq!(-1, ByteArrayInputStream::new_int_int(&bytes, -1, 1).read());
    assert_eq!(-1, ByteArrayInputStream::new_int_int(bytes, 0, -1).read());
}

#[test]
fn inputBlockReads() {
    // Arrange
    let bytes = [1, 2, 3];
    let mut is = ByteArrayInputStream::new(&bytes);
    let mut buffer = [0; 4];

    // Act / Assert
    assert_eq!(2, is.read_bytes(&mut buffer, 1, 2));
    assert_eq!(1, buffer[1]);
    assert_eq!(1, is.read_bytes(&mut buffer, 0, 4));
    assert_eq!(3, buffer[0]);
    assert_eq!(-1, is.read_bytes(&mut buffer, 0, 4));
    // As in Java, closing has no effect
    is.close();
    assert_eq!(-1, is.read());
    is.reset();
    assert_eq!(1, is.read());
}

#[test]
fn given_aSizeOutOfRange_when_makingAnOutput_then_asInJava() {
    let problem = ByteArrayOutputStream::new_int(-1).map(|_| ()).unwrap_err();
    assert_eq!("Negative initial size: -1", *problem.getMessage());

    let mut empty = ByteArrayOutputStream::new_int(0).unwrap();
    empty.write(4);
    assert_eq!(1, empty.size());
}

#[test]
fn outputGrows() {
    // Arrange
    let mut os = ByteArrayOutputStream::new_int(1).unwrap();
    let block: Vec<u8> = (0..100).collect();

    // Act
    os.write(7);
    os.write_bytes(&block, 10, 90);

    // Assert
    assert_eq!(91, os.size());
    assert_eq!(7, os.toByteArray()[0]);
    assert_eq!(10, os.toByteArray()[1]);
    assert_eq!(99, os.toByteArray()[90]);

    // Act
    os.reset();

    // Assert
    assert_eq!(0, os.size());
}

#[test]
fn inputLimits() {
    // Arrange
    let mut buffer = [0; 4];
    let mut input = ByteArrayInputStream::new([1, 2, 3]);

    // Act / Assert
    assert!(input.markSupported());
    assert_eq!(0, input.read_bytes(&mut buffer, 0, 0));
    assert_eq!(-1, input.read_bytes(&mut buffer, -1, 1));
    assert_eq!(0, input.skip(-2));
    assert_eq!(1, input.skip(1));
    assert_eq!(2, input.read());
    assert_eq!(1, input.skip(10));
    assert_eq!(-1, input.read());
}

#[test]
fn outputIgnoresMissingBytes() {
    // Arrange
    let mut output = ByteArrayOutputStream::new();
    let bytes = [1, 2, 3];

    // Act
    output.write_bytes(&bytes, -1, 3);
    output.write_bytes(&bytes, 1, 0);
    output.write_bytes(&bytes, 1, 2);
    output.close();

    // Assert
    assert_eq!([2, 3], output.toByteArray());
}

/// A stream of numbers 0, 1, 2, ... that only defines what a stream has to.
struct CountingStream {
    next: i32,
    end: i32,
    isClosed: bool,
}

impl CountingStream {
    fn new(end: i32) -> CountingStream {
        CountingStream {
            next: 0,
            end,
            isClosed: false,
        }
    }
}

impl InputStream for CountingStream {
    fn read(&mut self) -> Result<i32, IOException> {
        if self.next >= self.end {
            return Ok(-1);
        }
        self.next += 1;
        Ok((self.next - 1) & 0xff)
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        let mut i = 0;
        while i < length && self.next < self.end {
            buffer[(offset + i) as usize] = self.next as u8;
            self.next += 1;
            i += 1;
        }
        Ok(if i == 0 && length > 0 { -1 } else { i })
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.isClosed = true;
        Ok(())
    }
}

#[test]
fn defaultMethodsOfAnInputStream() {
    // Arrange
    let mut input = CountingStream::new(10000);

    // Act
    let first = input.skip(5000).unwrap();
    let next = input.read().unwrap();
    let last = input.skip(100000).unwrap();

    // Assert
    assert_eq!(5000, first);
    assert_eq!(5000 & 0xff, next);
    assert_eq!(10000 - 5001, last);
    assert_eq!(0, input.available().unwrap());
    input.close().unwrap();
    assert!(input.isClosed);
}

#[test]
fn readerOverAStream() {
    // Arrange
    let mut input = CountingStream::new(3);
    let mut reader = InputStreamReader::new(&mut input);

    // Act
    let first = reader.read().unwrap();
    let second = reader.read().unwrap();
    reader.close().unwrap();

    // Assert
    assert_eq!(0, first);
    assert_eq!(1, second);
    assert!(input.isClosed);
}

#[test]
fn bufferedStreamsUseTheirStream() {
    // Arrange
    let mut bytes = ByteArrayOutputStream::new();
    let mut output = BufferedOutputStream::new(&mut bytes);
    let mut source = CountingStream::new(9);
    let mut input = BufferedInputStream::new(&mut source);
    let values = [7, 8, 9];
    let mut buffer = [0; 3];

    // Act
    output.write(6).unwrap();
    output.write_bytes(&values, 1, 2).unwrap();
    output.flush().unwrap();
    output.close().unwrap();
    // A closed stream takes the bytes and does nothing
    output.write(1).unwrap();
    output.write_bytes(&values, 0, 3).unwrap();
    output.flush().unwrap();
    output.close().unwrap();
    let first = input.read().unwrap();
    let count = input.read_bytes(&mut buffer, 0, 3).unwrap();
    input.close().unwrap();

    // Assert
    assert_eq!(0, first);
    assert_eq!(3, count);
    assert_eq!([1, 2, 3], buffer);
    assert_eq!(-1, input.read().unwrap());
    assert_eq!(-1, input.read_bytes(&mut buffer, 0, 3).unwrap());
    input.close().unwrap();
    assert!(source.isClosed);
    assert_eq!([6, 8, 9], bytes.toByteArray());
}

/// Counts what a stream over it asks for, and fails when it is told to.
#[derive(Default)]
struct ClosingOutputStream {
    flushes: i32,
    closes: i32,
    isFailing: bool,
}

impl OutputStream for ClosingOutputStream {
    fn write(&mut self, _value: i32) -> Result<(), IOException> {
        Ok(())
    }

    fn write_bytes(&mut self, _buffer: &[u8], _offset: i32, _length: i32) -> Result<(), IOException> {
        Ok(())
    }

    fn flush(&mut self) -> Result<(), IOException> {
        self.flushes += 1;
        if self.isFailing {
            return Err(IOException::new("Flush error"));
        }
        Ok(())
    }

    fn close(&mut self) -> Result<(), IOException> {
        self.closes += 1;
        if self.isFailing {
            return Err(IOException::new("Write error"));
        }
        Ok(())
    }
}

#[test]
fn given_aBufferedStream_when_closing_then_theInnerOneIsClosedOnce() {
    let mut inner = ClosingOutputStream::default();
    let mut output = BufferedOutputStream::new(&mut inner);

    output.close().unwrap();
    output.close().unwrap();

    assert_eq!((1, 1), (inner.flushes, inner.closes));
}

#[test]
fn given_anInnerStreamThatFails_when_closingTheBufferedOne_then_itsErrorIsGiven() {
    let mut inner = ClosingOutputStream {
        isFailing: true,
        ..Default::default()
    };
    let mut output = BufferedOutputStream::new(&mut inner);

    assert!(output.close().is_err());
    assert!(output.close().is_ok());
    assert_eq!(1, inner.closes);
}

#[test]
fn given_aDataStream_when_closing_then_theInnerOneIsClosedOnce() {
    for isFailing in [false, true] {
        let mut inner = ClosingOutputStream {
            isFailing,
            ..Default::default()
        };
        let mut output = DataOutputStream::new(&mut inner);

        assert_eq!(isFailing, output.close().is_err());
        assert!(output.close().is_ok());

        assert_eq!((1, 1), (inner.flushes, inner.closes));
    }
}

/// The bytes are there without a `flush`, which does nothing.
#[test]
fn outputNeedsNoFlush() {
    let mut output = ByteArrayOutputStream::default();

    output.write(300);
    output.flush();
    output.close();
    output.write(1);

    assert_eq!([44, 1], output.toByteArray());
}
