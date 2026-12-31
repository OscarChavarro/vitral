use vitral_base::java::lang::String;
use vitral_base::java::net::http::_CNumber;

// The expected values are those of the functions of the C library.

fn strtol(text: &str, base: u32) -> (i64, usize) {
    _CNumber::strtol(&String::from(text), base)
}

#[test]
fn given_textsWithANumber_when_reading_then_theNumberAndItsEnd() {
    assert_eq!((12, 2), strtol("12abc", 10));
    assert_eq!((-12, 5), strtol(" \t-12", 10));
    assert_eq!((7, 2), strtol("+7", 10));
    assert_eq!((0x1f, 2), strtol("1F;x=y", 16));
    assert_eq!((0x1f, 4), strtol("0X1f", 16));
    // Only the zero is a number
    assert_eq!((0, 1), strtol("0xg", 16));
    assert_eq!((0, 0), strtol("x", 10));
    assert_eq!((0, 0), strtol(" -", 10));
    assert_eq!((0, 0), strtol("", 16));
}

#[test]
fn given_numbersOutOfRange_when_reading_then_theNearestLong() {
    assert_eq!((i64::MAX, 20), strtol("99999999999999999999", 10));
    assert_eq!((i64::MIN, 21), strtol("-99999999999999999999", 10));
    assert_eq!(-5, _CNumber::atol(&String::from("-5")));
    assert_eq!(1, _CNumber::atoi(&String::from("4294967297")));
}
