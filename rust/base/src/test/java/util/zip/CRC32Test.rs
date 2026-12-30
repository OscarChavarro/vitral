use vitral_base::java::util::zip::{CRC32, Checksum};

// The expected values are the ones that JDK 17 gives

#[test]
fn given_bytes_when_updating_then_theirChecksum() {
    // Arrange
    let digits = b"123456789";
    let mut whole = CRC32::new();
    let mut pieces = CRC32::new();

    // Action
    whole.update_array(digits);
    pieces.update_bytes(digits, 0, 4).unwrap();
    pieces.update_bytes(digits, 4, 5).unwrap();

    // Assert
    assert_eq!(0xCBF43926, whole.getValue());
    assert_eq!(0xCBF43926, pieces.getValue());
}

#[test]
fn given_anInt_when_updatingAfterAReset_then_onlyItsLowestByteCounts() {
    let mut checksum = CRC32::new();
    checksum.update(7);
    checksum.reset();
    assert_eq!(0, checksum.getValue());
    checksum.update(0x161);
    assert_eq!(0xE8B7BE43, checksum.getValue());
}

#[test]
fn given_wrongArguments_when_updating_then_theExceptionsOfJava() {
    let byte = [0];
    let mut checksum = CRC32::new();
    assert!(checksum.update_bytes(&byte, -1, 1).is_err());
    assert!(checksum.update_bytes(&byte, 0, -1).is_err());
    assert!(checksum.update_bytes(&byte, 1, 1).is_err());
    assert_eq!(0, checksum.getValue());
}

#[test]
fn given_aChecksum_when_usingItsInterface_then_theSameValue() {
    let mut crc = CRC32::new();
    let checksum: &mut dyn Checksum = &mut crc;
    checksum.update(i32::from(b'1'));
    checksum.update_bytes(b"123456789", 1, 8).unwrap();
    assert_eq!(0xCBF43926, checksum.getValue());
    checksum.reset();
    assert_eq!(0, checksum.getValue());
}
