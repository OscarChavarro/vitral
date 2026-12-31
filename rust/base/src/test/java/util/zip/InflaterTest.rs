use vitral_base::java::lang::{IllegalArgumentException, NullPointerException, ThrowableType};
use vitral_base::java::nio::ByteBuffer;
use vitral_base::java::util::zip::{DataFormatException, Inflater};

// The expected values are the ones that JDK 17 gives

const TEXT_LENGTH: usize = 23;
const TEXT: &[u8; TEXT_LENGTH] = b"hello world hello world";
const TEXT_ADLER: i32 = 1776748761;
const DICTIONARY: &[u8] = b"world hello";

// The text as Java's Deflater writes it: with the format of zlib, alone, and with a
// dictionary. Three other bytes follow each one.
const ZLIB_LENGTH: usize = 22;
const ZLIB: [u8; ZLIB_LENGTH + 3] = [
    120, 156, 203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 105, 231, 8, 217, 0, 0, 0,
];
const RAW_LENGTH: usize = 16;
const RAW: [u8; RAW_LENGTH + 3] = [
    203, 72, 205, 201, 201, 87, 40, 207, 47, 202, 73, 81, 200, 64, 176, 1, 0, 0, 0,
];
const WITH_DICTIONARY_LENGTH: usize = 19;
const WITH_DICTIONARY: [u8; WITH_DICTIONARY_LENGTH + 3] = [
    120, 187, 26, 131, 4, 93, 3, 19, 10, 229, 8, 1, 8, 27, 0, 105, 231, 8, 217, 0, 0, 0,
];

/// The message of `DataFormatException`, with a byte changed.
fn problemOf(bytes: &[u8], nowrap: bool, place: usize, bytesRead: i32, bytesWritten: i32) -> String {
    let mut bytes = bytes.to_vec();
    bytes[place] ^= 0x55;
    let mut inflater = Inflater::new_bool(nowrap);
    inflater.setInput(&bytes);
    let problem = inflater.inflate(&mut [0; 64]).unwrap_err();
    assert!(problem.isInstanceOf::<DataFormatException>());
    assert_eq!(bytesRead, inflater.getTotalIn().unwrap(), "{place}");
    assert_eq!(bytesWritten, inflater.getTotalOut().unwrap(), "{place}");
    problem.getMessage().to_string()
}

#[test]
fn given_zlibOrRawData_when_inflating_then_theTextAndTheCounts() {
    for nowrap in [false, true] {
        // Arrange
        let (data, length): (&[u8], _) = if nowrap {
            (&RAW, RAW_LENGTH)
        } else {
            (&ZLIB, ZLIB_LENGTH)
        };
        let mut result = [0; 100];
        let mut inflater = Inflater::new_bool(nowrap);
        assert!(inflater.needsInput());
        assert_eq!(if nowrap { 0 } else { 1 }, inflater.getAdler().unwrap());

        // Action
        inflater.setInput_int_int(data, 0, length as i32 + 3).unwrap();
        let count = inflater.inflate(&mut result).unwrap();

        // Assert
        assert_eq!(TEXT, &result[..count as usize]);
        assert!(inflater.finished());
        assert!(!inflater.needsDictionary());
        assert!(!inflater.needsInput());
        assert_eq!(3, inflater.getRemaining());
        assert_eq!(length as i32, inflater.getTotalIn().unwrap());
        assert_eq!(length as i64, inflater.getBytesRead().unwrap());
        assert_eq!(TEXT_LENGTH as i32, inflater.getTotalOut().unwrap());
        assert_eq!(TEXT_LENGTH as i64, inflater.getBytesWritten().unwrap());
        assert_eq!(if nowrap { 0 } else { TEXT_ADLER }, inflater.getAdler().unwrap());
        assert_eq!(0, inflater.inflate(&mut result).unwrap());
    }
}

#[test]
fn given_oneByteEachTime_when_inflating_then_theSameText() {
    // Arrange
    let mut result = [0; TEXT_LENGTH + 1];
    let mut count = 0;
    let mut used = 0;
    let mut inflater = Inflater::new();

    // Action
    while !inflater.finished() && used <= ZLIB_LENGTH as i32 {
        if inflater.needsInput() && used < ZLIB_LENGTH as i32 {
            inflater.setInput_int_int(&ZLIB, used, 1).unwrap();
            used += 1;
        }
        let space = i32::from(count < TEXT_LENGTH as i32);
        count += inflater.inflate_int_int(&mut result, count, space).unwrap();
    }

    // Assert
    assert!(inflater.finished());
    assert_eq!(TEXT, &result[..count as usize]);
    assert_eq!(ZLIB_LENGTH as i32, inflater.getTotalIn().unwrap());
}

#[test]
fn given_dataWithADictionary_when_inflating_then_asksForIt() {
    // Arrange
    let isWrong = |result: Result<(), vitral_base::java::lang::RuntimeException>| {
        result.unwrap_err().isInstanceOf::<IllegalArgumentException>()
    };
    let mut result = [0; 100];
    let mut inflater = Inflater::new();
    inflater.setInput(&WITH_DICTIONARY);

    // Action, Assert
    assert!(isWrong(inflater.setDictionary(DICTIONARY)));
    assert_eq!(0, inflater.inflate(&mut result).unwrap());
    assert!(inflater.needsDictionary());
    assert!(!inflater.finished());
    assert_eq!(444793949, inflater.getAdler().unwrap());
    assert_eq!(16, inflater.getRemaining());
    assert_eq!(6, inflater.getTotalIn().unwrap());
    assert!(isWrong(inflater.setDictionary_int_int(DICTIONARY, 0, 5)));
    inflater.setDictionary(DICTIONARY).unwrap();
    assert!(!inflater.needsDictionary());
    let count = inflater.inflate(&mut result).unwrap();
    assert_eq!(TEXT, &result[..count as usize]);
    assert_eq!(TEXT_ADLER, inflater.getAdler().unwrap());
    assert!(inflater.finished());
}

#[test]
fn given_buffers_when_inflating_then_theirPositionsAdvance() {
    // Arrange
    let mut compressed = [0; WITH_DICTIONARY_LENGTH + 1];
    compressed[1..].copy_from_slice(&WITH_DICTIONARY[..WITH_DICTIONARY_LENGTH]);
    let mut words = DICTIONARY.to_vec();
    let mut result = [0; 40];
    let mut input = ByteBuffer::wrap(&mut compressed, WITH_DICTIONARY_LENGTH as i32 + 1).unwrap();
    input.position_int(1).unwrap();
    let mut dictionary = ByteBuffer::wrap(&mut words, DICTIONARY.len() as i32).unwrap();
    let mut output = ByteBuffer::wrap(&mut result, 40).unwrap();
    output.position_int(2).unwrap();
    let mut inflater = Inflater::new();
    inflater.setInput_ByteBuffer(&mut input);

    // Action
    assert_eq!(0, inflater.inflate_ByteBuffer(&mut output).unwrap());
    assert_eq!(7, input.position() - inflater.getRemaining());
    inflater.setDictionary_ByteBuffer(&mut dictionary).unwrap();
    let count = inflater.inflate_ByteBuffer(&mut output).unwrap();

    // Assert
    assert_eq!(TEXT_LENGTH as i32, count);
    assert_eq!(DICTIONARY.len() as i32, dictionary.position());
    assert_eq!(WITH_DICTIONARY_LENGTH as i32 + 1, input.position());
    assert_eq!(TEXT_LENGTH as i32 + 2, output.position());
    assert!(inflater.needsInput());
    assert_eq!(TEXT, &result[2..2 + TEXT_LENGTH]);
}

/// The bytes before the damaged ones are given.
#[test]
fn given_damagedBytes_when_inflatingToABuffer_then_itsPositionAdvances() {
    let mut damaged = RAW;
    damaged[1] ^= 0x55;
    let mut result = [0; 9];
    let mut output = ByteBuffer::wrap(&mut result, 9).unwrap();
    let mut inflater = Inflater::new_bool(true);
    inflater.setInput(&damaged);

    assert!(inflater.inflate_ByteBuffer(&mut output).is_err());

    assert_eq!(1, output.position());
}

#[test]
fn given_damagedBytes_when_inflating_then_theMessageAndTheCountsOfJava() {
    let zlib = &ZLIB[..ZLIB_LENGTH];
    let raw = &RAW[..RAW_LENGTH];
    assert_eq!("incorrect header check", problemOf(zlib, false, 0, 2, 0));
    assert_eq!("invalid block type", problemOf(zlib, false, 2, 3, 0));
    assert_eq!("incorrect data check", problemOf(zlib, false, 21, 22, 23));
    assert_eq!("invalid block type", problemOf(raw, true, 0, 1, 0));
    assert_eq!("invalid distance too far back", problemOf(raw, true, 1, 4, 1));
}

#[test]
fn given_aWrongDistanceAfterTheOutputIsFull_when_inflating_then_onlyTheNextCallThrows() {
    // Arrange
    let mut damaged = RAW;
    damaged[1] ^= 0x55;
    let mut result = [0];
    let mut inflater = Inflater::new_bool(true);
    inflater.setInput(&damaged[..RAW_LENGTH]);

    // Action, Assert
    assert_eq!(1, inflater.inflate(&mut result).unwrap());
    let problem = inflater.inflate(&mut result).unwrap_err();
    assert!(problem.isInstanceOf::<DataFormatException>());
    assert_eq!(1, inflater.getTotalOut().unwrap());
}

#[test]
fn given_aReset_when_inflatingOtherData_then_itsText() {
    let mut inflater = Inflater::new();
    for _ in 0..2 {
        inflater.setInput(&ZLIB);
        assert_eq!(TEXT_LENGTH as i32, inflater.inflate(&mut [0; 100]).unwrap());
        inflater.reset().unwrap();
        assert!(!inflater.finished());
        assert!(inflater.needsInput());
        assert_eq!(0, inflater.getTotalIn().unwrap());
        assert_eq!(0, inflater.getTotalOut().unwrap());
        assert_eq!(1, inflater.getAdler().unwrap());
    }
}

#[test]
fn given_wrongArgumentsOrAnEndedObject_when_using_then_theExceptionsOfJava() {
    let mut result = [0; 10];
    let mut inflater = Inflater::new();
    assert!(inflater.setInput_int_int(&ZLIB, -1, 2).is_err());
    assert!(inflater.setInput_int_int(&ZLIB, 20, 9).is_err());
    assert!(inflater.inflate_int_int(&mut result, 0, -1).is_err());
    assert_eq!(0, inflater.inflate(&mut result).unwrap());
    inflater.end();
    inflater.end();
    assert!(inflater.needsInput());
    let problem = inflater.inflate(&mut result).unwrap_err();
    assert!(problem.isInstanceOf::<NullPointerException>());
    assert!(inflater.getTotalIn().is_err());
    assert!(inflater.reset().is_err());
}

/// Blocks of the three types, with copies that cross the calls and longer than the
/// distance.
#[test]
fn given_blocksOfAllTheTypes_when_inflatingInPieces_then_theirBytes() {
    // Arrange: a stored block, one with the fixed codes and one with its own ones, as
    // zlib writes them
    let mut expected: Vec<u8> = (0..60).map(|i| (i * 7 % 11 + 97) as u8).collect();
    expected.extend(b"abcabcabc".repeat(20));
    expected.extend([0; 40]);
    expected.extend((0..300).map(|i| (((i * i * 31) >> 3) % 23 + 65) as u8));
    let compressed = [
        0, 60, 0, 195, 255, 97, 104, 100, 107, 103, 99, 106, 102, 98, 105, 101, 97, 104, 100, 107, 103, 99, 106, 102,
        98, 105, 101, 97, 104, 100, 107, 103, 99, 106, 102, 98, 105, 101, 97, 104, 100, 107, 103, 99, 106, 102, 98,
        105, 101, 97, 104, 100, 107, 103, 99, 106, 102, 98, 105, 101, 97, 104, 100, 107, 103, 0, 0, 0, 255, 255, 74,
        76, 74, 30, 114, 8, 0, 0, 0, 255, 255, 221, 204, 177, 21, 192, 32, 8, 0, 209, 172, 38, 130, 60, 162, 8, 138,
        236, 191, 74, 50, 66, 234, 92, 241, 203, 187, 62, 86, 208, 199, 34, 104, 97, 71, 184, 151, 68, 159, 113, 179,
        86, 224, 140, 234, 150, 218, 183, 136, 113, 155, 68, 131, 112, 224, 43, 205, 198, 38, 178, 187, 166, 121, 141,
        100, 168, 202, 119, 76, 199, 44, 157, 229, 88, 52, 160, 53, 28, 255, 246, 126, 0,
    ];

    for (inputSize, outputSize) in [(1, 1), (1, 1000), (1000, 1), (7, 5), (1000, 1000)] {
        // Action
        let mut inflater = Inflater::new_bool(true);
        let mut pieces = compressed.chunks(inputSize);
        let mut result = Vec::new();
        let mut piece = vec![0; outputSize];
        while !inflater.finished() {
            if inflater.needsInput()
                && let Some(next) = pieces.next()
            {
                inflater.setInput(next);
            }
            let count = inflater.inflate(&mut piece).unwrap();
            result.extend_from_slice(&piece[..count as usize]);
        }

        // Assert
        assert_eq!(expected, result, "{inputSize} {outputSize}");
        assert_eq!(compressed.len() as i64, inflater.getBytesRead().unwrap());
    }
}

/// Streams written by hand. The error is the same when many bytes follow, which are
/// decoded in another way.
#[test]
fn given_blocksWithWrongCodes_when_inflating_then_theMessageAndTheCountsOfJava() {
    // Without the format of zlib, the bytes, the message, and the bytes read and written
    let cases: [(bool, &[u8], &str, i32, i32); 15] = [
        // The method 9
        (false, &[121, 24, 0], "unknown compression method", 2, 0),
        // A window of 64 KB
        (false, &[136, 28, 0], "invalid window size", 2, 0),
        // A stored block of 5 bytes whose complement is 0
        (true, &[1, 5, 0, 0, 0], "invalid stored block lengths", 5, 0),
        // 287 codes of lengths and literals
        (true, &[245, 0, 0], "too many length or distance symbols", 3, 0),
        // 31 codes of distances
        (true, &[5, 30, 0], "too many length or distance symbols", 3, 0),
        // Four codes of one bit
        (true, &[5, 0, 146, 4], "invalid code lengths set", 4, 0),
        // Only one code of one bit
        (true, &[5, 0, 2, 0], "invalid code lengths set", 4, 0),
        // The first length repeats the one before
        (true, &[5, 0, 2, 36, 0], "invalid bit length repeat", 4, 0),
        // 276 lengths of 258
        (true, &[5, 0, 128, 228, 255, 31, 0], "invalid bit length repeat", 6, 0),
        // All the lengths are 0
        (
            true,
            &[5, 0, 128, 228, 127, 27, 0],
            "invalid code -- missing end-of-block",
            6,
            0,
        ),
        // Four literals of one bit
        (
            true,
            &[5, 192, 1, 9, 0, 0, 0, 0, 16, 252, 31, 13, 0],
            "invalid literal/lengths set",
            12,
            0,
        ),
        // Three distances of one bit
        (
            true,
            &[5, 194, 1, 9, 0, 0, 0, 0, 16, 255, 87, 3, 0],
            "invalid distances set",
            12,
            0,
        ),
        // The literal "a" and the length 286
        (true, &[75, 28, 3], "invalid literal/length code", 3, 1),
        // The literal "a" and the distance 30
        (true, &[75, 4, 62], "invalid distance code", 3, 1),
        // The literal "a" and the distance 2
        (true, &[75, 4, 66, 0], "invalid distance too far back", 3, 1),
    ];
    for (nowrap, bytes, message, bytesRead, bytesWritten) in cases {
        for others in [0, 20] {
            // Arrange
            let mut input = bytes.to_vec();
            input.extend(vec![0; others]);
            let mut inflater = Inflater::new_bool(nowrap);
            inflater.setInput(&input);

            // Action
            let problem = inflater.inflate(&mut [0; 1000]).unwrap_err();

            // Assert
            assert!(problem.isInstanceOf::<DataFormatException>(), "{message}");
            assert_eq!(message, problem.getMessage().to_string());
            assert_eq!(bytesRead, inflater.getTotalIn().unwrap(), "{message}");
            assert_eq!(bytesWritten, inflater.getTotalOut().unwrap(), "{message}");
            // It goes on being an error
            assert!(inflater.inflate(&mut [0; 1000]).is_err());
        }
    }
}

/// The codes have from 1 to 11 bits, as each letter is almost as frequent as all the ones
/// before it together.
#[test]
fn given_longCodes_when_inflatingInPieces_then_theirBytes() {
    // Arrange: as zlib writes it with the strategy `Z_HUFFMAN_ONLY`
    let compressed = [
        5, 193, 129, 97, 36, 201, 17, 4, 49, 219, 244, 199, 157, 174, 12, 248, 239, 143, 128, 255, 253, 247, 223, 191,
        127, 255, 254, 254, 254, 254, 254, 126, 191, 223, 239, 247, 251, 253, 190, 239, 251, 190, 239, 251, 190, 239,
        251, 190, 247, 222, 123, 239, 189, 247, 222, 123, 239, 189, 247, 222, 123, 119, 119, 119, 119, 119, 119, 119,
        119, 119, 119, 119, 119, 119, 119, 119, 119, 119, 219, 182, 109, 219, 182, 109, 219, 182, 109, 219, 182, 109,
        219, 182, 109, 219, 182, 109, 219, 182, 173, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170, 170,
        170, 170, 170, 170, 170, 170, 170, 170, 42, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 128, 255, 3,
    ];
    let counts = [1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144];
    let expected: Vec<u8> = (b'A'..)
        .zip(counts)
        .flat_map(|(letter, count)| vec![letter; count])
        .collect();

    for (inputSize, outputSize) in [(1, 1), (3, 7), (1000, 1000)] {
        // Action
        let mut inflater = Inflater::new_bool(true);
        let mut result = Vec::new();
        let mut piece = vec![0; outputSize];
        for part in compressed.chunks(inputSize) {
            inflater.setInput(part);
            while !inflater.needsInput() || !inflater.finished() {
                let count = inflater.inflate(&mut piece).unwrap();
                if count == 0 {
                    break;
                }
                result.extend_from_slice(&piece[..count as usize]);
            }
        }

        // Assert
        assert!(inflater.finished());
        assert_eq!(expected, result, "{inputSize} {outputSize}");
    }
}

/// The lengths of its codes are 8, 255 times, and 9, given with the code 16.
#[test]
fn given_repeatedLengthsOfCodes_when_inflating_then_itsBytes() {
    let compressed = [
        5, 96, 4, 72, 144, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255,
        255, 255, 191, 83, 8, 10, 253, 7,
    ];
    let mut inflater = Inflater::new_bool(true);
    let mut result = [0; 10];
    inflater.setInput(&compressed);

    assert_eq!(2, inflater.inflate(&mut result).unwrap());

    assert_eq!(b"AB", &result[..2]);
    assert!(inflater.finished());
}

/// Without the format of zlib nothing tells which the dictionary is: it goes first.
#[test]
fn given_aDictionaryForRawData_when_inflating_then_theText() {
    let compressed = [3, 19, 10, 229, 8, 1, 8, 27, 0];
    let mut inflater = Inflater::new_bool(true);
    let mut result = [0; 100];
    inflater.setDictionary(DICTIONARY).unwrap();
    inflater.setInput(&compressed);

    let count = inflater.inflate(&mut result).unwrap();

    assert_eq!(TEXT, &result[..count as usize]);
    assert!(inflater.finished());
}

#[test]
fn given_theIdOfTheDictionaryInPieces_when_inflating_then_asksForIt() {
    let mut inflater = Inflater::new();
    for length in 1..=6 {
        assert!(!inflater.needsDictionary());
        inflater.setInput(&WITH_DICTIONARY[length - 1..length]);
        assert_eq!(0, inflater.inflate(&mut [0; 10]).unwrap());
    }
    assert!(inflater.needsDictionary());
    assert_eq!(444793949, inflater.getAdler().unwrap());
}
