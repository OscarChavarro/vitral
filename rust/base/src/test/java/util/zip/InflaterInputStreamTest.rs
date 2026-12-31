use super::MemoryInputStream::{MemoryInputStream, textOf};
use vitral_base::java::io::{EOFException, IOException, InputStream};
use vitral_base::java::lang::{IllegalArgumentException, ThrowableType};
use vitral_base::java::util::zip::{GZIPInputStream, Inflater, InflaterInputStream, ZipException};

// The expected values are the ones that JDK 17 gives

// "hello world hello world" as Java's Deflater writes it, with the format of zlib and
// alone, and other three bytes
const LENGTH: usize = 22;
const HELLO: [u8; LENGTH + 3] = [
    120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 105, 231, 8, 217, 0, 0, 0,
];
const RAW_LENGTH: usize = 16;
const RAW: [u8; RAW_LENGTH + 3] = [
    203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 0, 0, 0,
];
const TEXT: &str = "hello world hello world";

fn inflate(bytes: &[u8]) -> Result<String, IOException> {
    textOf(&mut InflaterInputStream::new(MemoryInputStream::new(bytes)))
}

#[test]
fn given_compressedData_when_reading_then_itsText() {
    assert_eq!(TEXT, inflate(&HELLO[..LENGTH]).unwrap());
    assert_eq!(TEXT, inflate(&HELLO).unwrap());
}

#[test]
fn given_theInflaterOfTheCaller_when_closing_then_itGoesOn() {
    // Arrange
    let mut source = MemoryInputStream::new(&RAW);
    let mut inflater = Inflater::new_bool(true);
    let mut input = InflaterInputStream::new_Inflater_int(&mut source, &mut inflater, 4).unwrap();

    // Action
    let text = textOf(&mut input).unwrap();
    input.close().unwrap();

    // Assert: the stream read by blocks of 4 bytes, and the last one had no more of the
    // data
    assert_eq!(TEXT, text);
    assert_eq!(RAW_LENGTH as i32, inflater.getTotalIn().unwrap());
    assert_eq!(3, source.available().unwrap());
}

#[test]
fn given_aTruncatedStream_when_reading_then_eofException() {
    for length in [0, 1, 2, 10, LENGTH - 1] {
        let problem = inflate(&HELLO[..length]).unwrap_err();
        assert!(problem.isInstanceOf::<EOFException>(), "{length}");
    }
}

#[test]
fn given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava() {
    let cases = [
        (0, "incorrect header check"),
        (2, "invalid block type"),
        (8, "invalid distance too far back"),
        (21, "incorrect data check"),
    ];
    for (place, message) in cases {
        let mut bytes = HELLO;
        bytes[place] ^= 0x55;
        let problem = inflate(&bytes[..LENGTH]).unwrap_err();
        assert!(problem.isInstanceOf::<ZipException>(), "{place}");
        assert_eq!(message, problem.getMessage().to_string());
    }
}

#[test]
fn given_aStream_when_skipping_then_theNextByteAndTheEnd() {
    let mut input = InflaterInputStream::new(MemoryInputStream::new(&HELLO[..LENGTH]));
    assert!(input.skip(-1).unwrap_err().isInstanceOf::<IllegalArgumentException>());
    assert_eq!(6, input.skip(6).unwrap());
    assert_eq!(i32::from(b'w'), input.read().unwrap());
    assert_eq!(1, input.available().unwrap());
    assert_eq!(16, input.skip(1000).unwrap());
    assert_eq!(0, input.available().unwrap());
    assert_eq!(-1, input.read().unwrap());
}

#[test]
fn given_aClosedStreamOrAMark_when_using_then_ioException() {
    let mut input = InflaterInputStream::new(MemoryInputStream::new(&HELLO[..LENGTH]));
    assert!(!input.markSupported());
    input.mark(10);
    assert!(input.reset().is_err());
    assert_eq!(i32::from(b'h'), input.read().unwrap());
    input.close().unwrap();
    input.close().unwrap();
    assert!(input.read().is_err());
    assert!(input.available().is_err());
    assert!(input.skip(1).unwrap_err().isInstanceOf::<IOException>());
}

#[test]
fn given_wrongArguments_when_constructing_then_theExceptionsOfJava() {
    let source = MemoryInputStream::new(&HELLO[..LENGTH]);
    let mut inflater = Inflater::new();
    let problem = InflaterInputStream::new_Inflater_int(source, &mut inflater, 0)
        .err()
        .unwrap();
    assert_eq!("buffer size <= 0", problem.getMessage().to_string());
}

/// A stream that can not be closed.
struct UnclosableStream {
    source: MemoryInputStream,
}

impl InputStream for UnclosableStream {
    fn read(&mut self) -> Result<i32, IOException> {
        self.source.read()
    }

    fn read_bytes(&mut self, buffer: &mut [u8], offset: i32, length: i32) -> Result<i32, IOException> {
        self.source.read_bytes(buffer, offset, length)
    }

    fn close(&mut self) -> Result<(), IOException> {
        Err(IOException::new("close"))
    }
}

/// As in Java, the stream is not closed but its inflater is.
#[test]
fn given_aCloseThatFails_when_reading_then_theInflaterIsClosed() {
    let source = UnclosableStream {
        source: MemoryInputStream::new(&HELLO),
    };
    let mut input = InflaterInputStream::new(source);
    assert_eq!(i32::from(b'h'), input.read().unwrap());

    for _ in 0..2 {
        assert_eq!("close", input.close().unwrap_err().getMessage().to_string());
        let problem = input.read().unwrap_err();
        assert_eq!("Inflater has been closed", problem.getMessage().to_string());
        assert_eq!(1, input.available().unwrap());
    }
}

/// Without the dictionary there are no bytes.
#[test]
fn given_dataWithADictionary_when_reading_then_theEnd() {
    let compressed = [
        120, 187, 26, 131, 4, 93, 3, 19, 10, 229, 8, 1, 8, 27, 0, 105, 231, 8, 217,
    ];
    let mut inflater = Inflater::new();
    let mut input = InflaterInputStream::new_Inflater(MemoryInputStream::new(&compressed), &mut inflater);
    assert_eq!(0, input.read_bytes(&mut [0; 4], 2, 0).unwrap());
    assert_eq!(-1, input.read().unwrap());
    assert_eq!(0, input.available().unwrap());
    assert!(inflater.needsDictionary());
}

fn readAsInputStream(input: &mut dyn InputStream) {
    assert_eq!(i32::from(b'h'), input.read().unwrap());
    assert_eq!(5, input.skip(5).unwrap());
    let mut word = [0; 5];
    assert_eq!(5, input.read_bytes(&mut word, 0, 5).unwrap());
    assert_eq!(b"world", &word);
    assert_eq!(1, input.available().unwrap());
    input.close().unwrap();
    assert!(input.read().is_err());
    assert!(input.skip(1).is_err());
}

#[test]
fn given_theStreamsOfThisPackage_when_usedAsAnInputStream_then_theyBehaveTheSame() {
    let mut gzip = vec![31, 139, 8, 0, 0, 0, 0, 0, 0, 255];
    gzip.extend(&RAW[..RAW_LENGTH]);
    gzip.extend([59, 206, 226, 234, 23, 0, 0, 0]);
    readAsInputStream(&mut InflaterInputStream::new(MemoryInputStream::new(&HELLO)));
    readAsInputStream(&mut GZIPInputStream::new(MemoryInputStream::new(&gzip)).unwrap());
}

/// `InputStream.skip` can not give this exception, that in Java is not declared.
#[test]
#[should_panic(expected = "negative skip length")]
fn given_aNegativeCount_when_skippingAsAnInputStream_then_panics() {
    let mut input = InflaterInputStream::new(MemoryInputStream::new(&HELLO));
    let _ = InputStream::skip(&mut input, -1);
}
