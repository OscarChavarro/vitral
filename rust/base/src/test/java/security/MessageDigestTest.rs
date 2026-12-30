use vitral_base::java::lang::{IllegalArgumentException, ThrowableType};
use vitral_base::java::security::{DigestException, MessageDigest};

// Contract tests for `MessageDigest`, the emulation of `java.security.MessageDigest` with
// SHA-1: the hashes of the test vectors of FIPS 180-4 and of the lengths where the
// padding takes another block, the same hash for a message given at once or in pieces,
// the reset of `digest` and `reset`, the names of the algorithm, and the checks of the
// arguments.

fn sha1() -> MessageDigest {
    MessageDigest::getInstance("SHA-1").unwrap()
}

/// The hash of `message` as lowercase hexadecimal text.
fn hashText(digest: &mut MessageDigest, message: &[u8]) -> String {
    let mut hash = [0; 20];
    digest.update_bytes(message, 0, message.len() as i32).unwrap();
    digest.digest(&mut hash, 0, 20).unwrap();
    hash.iter().map(|byte| format!("{byte:02x}")).collect()
}

#[test]
fn givenTheVectorsOfFips180_whenDigested_thenTheHashesAreTheKnownOnes() {
    // 1. Arrange
    let mut digest = sha1();
    let twoBlocks = b"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";

    // Action and Assert
    assert_eq!("da39a3ee5e6b4b0d3255bfef95601890afd80709", hashText(&mut digest, b""));
    assert_eq!(
        "a9993e364706816aba3e25717850c26c9cd0d89d",
        hashText(&mut digest, b"abc")
    );
    assert_eq!(
        "84983e441c3bd26ebaae4aa1f95129e5e54670f1",
        hashText(&mut digest, twoBlocks)
    );
}

#[test]
fn givenAMillionBytes_whenGivenInPieces_thenTheHashIsTheKnownOne() {
    // 1. Arrange
    let mut digest = sha1();
    let piece = [b'a'; 1000];

    // Action
    for _ in 0..999 {
        digest.update_bytes(&piece, 0, 1000).unwrap();
    }

    // Assert
    assert_eq!(
        "34aa973cd4c4daa4f61eeb2bdbad27316534016f",
        hashText(&mut digest, &piece)
    );
}

#[test]
fn givenTheLengthsAroundAPaddedBlock_whenDigested_thenTheHashesAreTheKnownOnes() {
    // 1. Arrange
    let mut digest = sha1();
    let message: Vec<u8> = (0..120).collect();
    let cases = [
        (55, "8ae2d46729cfe68ff927af5eec9c7d1b66d65ac2"),
        (56, "636e2ec698dac903498e648bd2f3af641d3c88cb"),
        (63, "6d942da0c4392b123528f2905c713a3ce28364bd"),
        (64, "c6138d514ffa2135bfce0ed0b8fac65669917ec7"),
        (65, "69bd728ad6e13cd76ff19751fde427b00e395746"),
        (119, "41c89d06001bab4ab78736b44efe7ce18ce6ae08"),
        (120, "d3dbd653bd8597b7475321b60a36891278e6a04a"),
    ];

    // Action and Assert
    for (length, hash) in cases {
        assert_eq!(hash, hashText(&mut digest, &message[..length]), "{length}");
    }
}

#[test]
fn givenAMessageInPieces_whenDigested_thenTheHashIsTheOneOfTheWholeMessage() {
    // 1. Arrange
    let mut digest = sha1();
    let message = b"The quick brown fox jumps over the lazy dog";

    // Action
    digest.update_bytes(message, 0, 3).unwrap();
    digest.update(message[3]);
    digest.update_bytes(message, 4, 0).unwrap();
    digest.update_bytes(message, 4, 30).unwrap();
    let text = hashText(&mut digest, &message[34..]);

    // Assert
    assert_eq!("2fd4e1c67a2d28fced849ee1bb76e7391b93eb12", text);
}

#[test]
fn givenBytesGiven_whenReset_thenTheyAreDiscarded() {
    // 1. Arrange
    let mut digest = sha1();
    digest.update_bytes(b"discarded", 0, 9).unwrap();

    // Action
    digest.reset();

    // Assert
    assert_eq!(
        "a9993e364706816aba3e25717850c26c9cd0d89d",
        hashText(&mut digest, b"abc")
    );
}

#[test]
fn givenTheNamesOfTheJdk_whenAskedFor_thenTheyGiveSha1() {
    for name in ["SHA-1", "sha-1", "SHA1", "sha"] {
        // Action
        let digest = MessageDigest::getInstance(name).unwrap();

        // Assert
        assert_eq!(name, digest.getAlgorithm().to_string());
        assert_eq!(20, digest.getDigestLength());
    }
    assert!(MessageDigest::getInstance("MD5").is_err());
    let problem = MessageDigest::getInstance("SHA-2").err().unwrap();
    assert_eq!("SHA-2 MessageDigest not available", problem.getMessage().to_string());
}

#[test]
fn givenWrongArguments_whenUsed_thenTheyAreRejected() {
    // 1. Arrange
    let mut digest = sha1();
    let mut bytes = [0; 24];

    // Action and Assert
    for (offset, length) in [(-1, 1), (0, -1), (0, 25), (20, 5)] {
        assert!(digest.update_bytes(&bytes, offset, length).is_err());
    }
    for (offset, length) in [(-1, 20), (5, 20)] {
        let problem = digest.digest(&mut bytes, offset, length).unwrap_err();
        assert!(problem.isInstanceOf::<IllegalArgumentException>());
    }
    let problem = digest.digest(&mut bytes, 0, 19).unwrap_err();
    assert!(problem.isInstanceOf::<DigestException>());
    assert_eq!(20, digest.digest(&mut bytes, 4, 20).unwrap());
    assert_eq!(0xda, bytes[4]);
    assert_eq!(0x09, bytes[23]);
}
