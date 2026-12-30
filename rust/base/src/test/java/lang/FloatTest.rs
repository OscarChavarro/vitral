use vitral_base::java::lang::{Double, Float};

#[test]
fn GivesTheBitsOfAFloat() {
    assert_eq!(Float::floatToIntBits(1.0f32), 0x3f800000);
    assert_eq!(Float::floatToRawIntBits(-0.0f32), i32::MIN);
    assert_eq!(Float::intBitsToFloat(0x40490fdb), 3.14159274f32);
    assert!(Float::intBitsToFloat(0x7f800000).is_infinite());
}

#[test]
fn ANanHasOneFormUnlessItIsRaw() {
    let payload = Float::intBitsToFloat(0x7fc01234);
    assert_eq!(Float::floatToRawIntBits(payload), 0x7fc01234);
    assert_eq!(Float::floatToIntBits(payload), 0x7fc00000);
}

#[test]
fn GivesTheBitsOfADouble() {
    assert_eq!(Double::doubleToLongBits(1.0), 0x3ff0000000000000);
    assert_eq!(Double::longBitsToDouble(0x400921fb54442d18), 3.141592653589793);
    let payload = Double::longBitsToDouble(0x7ff8000000001234);
    assert_eq!(Double::doubleToRawLongBits(payload), 0x7ff8000000001234);
    assert_eq!(Double::doubleToLongBits(payload), 0x7ff8000000000000);
}

/// The texts are the ones that a program of the JDK 17 writes. Some of them are
/// not the shortest ones, as the JDK 19 writes them.
#[test]
fn WritesTheTextsOfTheJdk17() {
    assert_eq!("4.9E-324", Double::toString(Double::MIN_VALUE));
    assert_eq!("1.7976931348623157E308", Double::toString(Double::MAX_VALUE));
    assert_eq!("2.2250738585072014E-308", Double::toString(Double::MIN_NORMAL));
    assert_eq!("1.9999999999999998E23", Double::toString(2.0e23));
    assert_eq!("8.409999999999999E21", Double::toString(8.41e21));
    assert_eq!("0.0057742005369096905", Double::toString(0.0057742005369096905));
    assert_eq!("-1.67471306020733E14", Double::toString(-1.67471306020733e14));
    assert_eq!("9.223372036854776E18", Double::toString(9223372036854775808.0));
    assert_eq!("123456.789", Double::toString(123456.789));
    assert_eq!("0.00123", Double::toString(0.00123));
    assert_eq!("1.4E-45", Float::toString(Float::MIN_VALUE));
    assert_eq!("3.4028235E38", Float::toString(Float::MAX_VALUE));
    assert_eq!("8.5899346E9", Float::toString(8589934592.0f32));
    assert_eq!("7.0098632E25", Float::toString(7.0098632e25f32));
    assert_eq!("0.35", Float::toString(0.35f32));
}
