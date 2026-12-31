use super::MemoryInputStream::{MemoryInputStream, textOf};
use vitral_base::java::io::{EOFException, IOException};
use vitral_base::java::lang::{IllegalArgumentException, ThrowableType};
use vitral_base::java::util::zip::{GZIPInputStream, ZipException};

// The expected values are the ones that JDK 17 gives

/// "hello world hello world" as Java's GZIPOutputStream writes it
const HELLO: [u8; 34] = [
    31, 139, 8, 0, 0, 0, 0, 0, 0, 255, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 59, 206,
    226, 234, 23, 0, 0, 0,
];
const LENGTH: usize = HELLO.len();

fn inflate(bytes: &[u8]) -> Result<String, IOException> {
    textOf(&mut GZIPInputStream::new(MemoryInputStream::new(bytes))?)
}

#[test]
fn given_oneOrTwoMembers_when_reading_then_theirText() {
    // Arrange: the second member is followed by other bytes
    let mut two = HELLO.repeat(2);
    two.extend([0; 3]);

    // Action, Assert
    assert_eq!("hello world hello world", inflate(&HELLO).unwrap());
    assert_eq!(46, inflate(&two).unwrap().len());
}

#[test]
fn given_aTruncatedStream_when_reading_then_eofException() {
    for length in [0, 1, 2, 3, 9, 10, 15, LENGTH - 8, LENGTH - 1] {
        let problem = inflate(&HELLO[..length]).unwrap_err();
        assert!(problem.isInstanceOf::<EOFException>(), "{length}");
    }
}

#[test]
fn given_damagedBytes_when_reading_then_zipExceptionWithTheMessageOfJava() {
    let cases = [
        (0, "Not in GZIP format"),
        (2, "Unsupported compression method"),
        (12, "invalid distance too far back"),
        (LENGTH - 8, "Corrupt GZIP trailer"),
        (LENGTH - 1, "Corrupt GZIP trailer"),
    ];
    for (place, message) in cases {
        let mut bytes = HELLO;
        bytes[place] ^= 0x55;
        let problem = inflate(&bytes).unwrap_err();
        assert!(problem.isInstanceOf::<ZipException>(), "{place}");
        assert_eq!(message, problem.getMessage().to_string());
    }
}

#[test]
fn given_aClosedStream_when_reading_then_ioException() {
    let mut input = GZIPInputStream::new(MemoryInputStream::new(&HELLO)).unwrap();
    assert_eq!(1, input.available().unwrap());
    input.close().unwrap();
    assert!(input.read().is_err());
    assert!(input.available().is_err());
}

#[test]
fn given_aHeaderWithAllItsFields_when_reading_then_itsText() {
    // Arrange: an extra field of 2 bytes, a name and a comment, and its checksum
    let mut header = vec![31, 139, 8, 2 | 4 | 8 | 16, 0, 0, 0, 0, 0, 255, 2, 0, 7, 7];
    header.extend(b"name\0comment\0");
    let mut crc = vitral_base::java::util::zip::CRC32::new();
    crc.update_array(&header);
    header.extend(&(crc.getValue() as u16).to_le_bytes());
    let place = header.len() - 1;
    header.extend(&HELLO[10..]);

    // Action, Assert
    assert_eq!("hello world hello world", inflate(&header).unwrap());
    header[place] ^= 1;
    assert_eq!(
        "Corrupt GZIP header",
        inflate(&header).unwrap_err().getMessage().to_string()
    );
}

#[test]
fn given_aSize_when_readingAndSkipping_then_theSameBytes() {
    // The skipped bytes of a member are in its checksum
    let mut input = GZIPInputStream::new_int(MemoryInputStream::new(&HELLO.repeat(3)), 1).unwrap();
    assert!(input.skip(-1).unwrap_err().isInstanceOf::<IllegalArgumentException>());
    assert_eq!(29, input.skip(29).unwrap());
    assert_eq!(i32::from(b'w'), input.read().unwrap());
    assert_eq!(39, input.skip(1000).unwrap());
    assert_eq!(0, input.available().unwrap());
    assert_eq!(-1, input.read().unwrap());
    assert!(!input.markSupported());
    assert!(input.reset().is_err());

    let problem = GZIPInputStream::new_int(MemoryInputStream::new(&HELLO), 0)
        .err()
        .unwrap();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
}

/// More bytes than the ones of a header and a trailer follow the only member.
#[test]
fn given_manyBytesThatAreNotAMember_when_reading_then_theyAreIgnored() {
    let mut bytes = HELLO.to_vec();
    bytes.extend([0; 30]);
    let mut input = GZIPInputStream::new(MemoryInputStream::new(&bytes)).unwrap();
    input.mark(100);
    let mut text = [0; 40];
    assert_eq!(23, input.read_bytes(&mut text, 0, 40).unwrap());
    assert_eq!(b"hello world hello world", &text[..23]);
    assert_eq!(-1, input.read().unwrap());
    assert_eq!(0, input.available().unwrap());
}
