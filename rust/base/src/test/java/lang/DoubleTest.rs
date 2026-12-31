use vitral_base::java::lang::{Double, Float, Integer, Long, ThrowableType};

#[test]
fn DistinguishesSignedZeroAndOrdersNaNLast() {
    // Act
    let comparison1 = Double::compare(-0.0, 0.0);
    let comparison2 = Double::compare(0.0, -0.0);
    let comparison3 = Double::compare(1.5, 1.5);
    let comparison4 = Double::compare(f64::NAN, f64::NAN);
    let comparison5 = Double::compare(f64::NAN, 1e308);
    let comparison6 = Double::compare(-1.0, 2.0);

    // Assert
    assert!(comparison1 < 0);
    assert!(comparison2 > 0);
    assert_eq!(0, comparison3);
    assert_eq!(0, comparison4);
    assert!(comparison5 > 0);
    assert!(comparison6 < 0);
    assert!(Double::compare(2.0, -1.0) > 0);
}

#[test]
fn ParsesTheTextsOfJava() {
    // Act / Assert
    assert_eq!(1.5, Double::parseDouble(" \t1.5\n ").unwrap());
    assert_eq!(-2000.0, Double::parseDouble("-2e3").unwrap());
    assert_eq!(3.0, Double::parseDouble("3d").unwrap());
    assert_eq!(4.0, Double::parseDouble("4.F").unwrap());
    assert!(Double::parseDouble("").is_err());
    assert!(Double::parseDouble("  ").is_err());
    assert!(Double::parseDouble("x").is_err());
    assert!(Double::parseDouble("1.5 2").is_err());
    assert!(Double::parseDouble("1ff").is_err());
}

#[test]
fn ParsesIntegerTexts() {
    // Act / Assert
    assert_eq!(-12, Integer::parseInt("-12").unwrap());
    assert_eq!(12, Integer::parseInt("+12").unwrap());
    assert!(Integer::parseInt("").is_err());
    assert!(Integer::parseInt("-").is_err());
    assert!(Integer::parseInt("1.5").is_err());
    assert!(Integer::parseInt("2147483648").is_err());
    assert_eq!(
        -9223372036854775807 - 1,
        Long::parseLong("-9223372036854775808").unwrap()
    );
    assert!(Long::parseLong("").is_err());
    assert!(Long::parseLong("1x").is_err());
    assert!(Long::parseLong("9223372036854775808").is_err());
}

/// The expected texts are those of `Double.toString` in Java
#[test]
fn WritesTheTextsOfJava() {
    // Act / Assert
    assert_eq!("NaN", Double::toString(f64::NAN));
    assert_eq!("Infinity", Double::toString(f64::INFINITY));
    assert_eq!("-Infinity", Double::toString(-f64::INFINITY));
    assert_eq!("-0.0", Double::toString(-0.0));
    assert_eq!("100.0", Double::toString(100.0));
    assert_eq!("0.1", Double::toString(0.1));
    assert_eq!("0.001", Double::toString(0.001));
    assert_eq!("1.0E-4", Double::toString(0.0001));
    assert_eq!("9999999.0", Double::toString(9999999.0));
    assert_eq!("1.0E7", Double::toString(1.0e7));
    assert_eq!("0.0", Float::toString(0.0f32));
    assert_eq!("NaN", Float::toString(f32::NAN));
    assert_eq!("0.1", Float::toString(0.1f32));
}

/// The bits of the number of a text, or `None` when it is not a number.
fn bitsOf(text: &str) -> Option<i64> {
    Double::parseDouble(text).ok().map(Double::doubleToRawLongBits)
}

#[test]
fn ParsesTheNumbersInHexadecimalOfJava() {
    let texts = [
        ("0x1p3", 0x4020000000000000),
        ("0x.8p1", 0x3ff0000000000000),
        ("0x1.p0", 0x3ff0000000000000),
        ("0X1P-2f", 0x3fd0000000000000),
        ("-0x0p0", i64::MIN),
        // Rounded once to the nearest one, or to the even one
        ("0x1.00000000000008p0", 0x3ff0000000000000),
        ("0x1.00000000000018p0", 0x3ff0000000000002),
        ("0x1.000000000000081p0", 0x3ff0000000000001),
        ("0x123456789abcdef01p0", 0x43f23456789abcdf),
        ("0x123456789abcdef0123.8p4", 0x44b23456789abcdf),
        ("0x0.0000000000000000001p0", 0x3b30000000000000),
        // The limits of the format
        ("0x1p-1074", 1),
        ("0x1p-1075", 0),
        ("0x1.8p-1075", 1),
        ("0x1p-99999999999", 0),
        ("0x0.fffffffffffff8p-1022", 0x0010000000000000),
        ("0x1.fffffffffffff7p1023", 0x7fefffffffffffff),
        ("0x1.fffffffffffff8p1023", 0x7ff0000000000000),
        ("0x1p99999999999", 0x7ff0000000000000),
    ];
    for (text, bits) in texts {
        assert_eq!(Some(bits), bitsOf(text), "{text}");
    }
    for text in ["0x", "0x1", "0x1.8", "0x1p", "0xp1", "0x1.1.1p0", "0xgp0"] {
        assert_eq!(None, bitsOf(text), "{text}");
    }
}

/// Only with the letters of Java, and without a suffix.
#[test]
fn ParsesTheNamesOfTheInfinityAndNaN() {
    assert_eq!(Some(0x7ff0000000000000), bitsOf("+Infinity"));
    assert_eq!(Some(0xfff0000000000000u64 as i64), bitsOf(" -Infinity"));
    assert_eq!(Some(0x7ff8000000000000), bitsOf("NaN"));
    assert_eq!(Some(0x7ff8000000000000), bitsOf("-NaN"));
    for text in ["inf", "INF", "infinity", "nan", "NaNf", "Infinityd"] {
        assert_eq!(None, bitsOf(text), "{text}");
    }
}

#[test]
fn ParsesTheDecimalTextsAtTheLimits() {
    assert_eq!(f64::INFINITY, Double::parseDouble("1e400").unwrap());
    assert_eq!(f64::INFINITY, Double::parseDouble("1e999999999999").unwrap());
    assert_eq!(0.0, Double::parseDouble("1e-999999999999").unwrap());
    assert_eq!(0.5, Double::parseDouble(".5").unwrap());
    assert_eq!(1.0, Double::parseDouble("\u{1} 1\u{b}").unwrap());
    for text in [".", "1e", "1e+", "- 1", "+-1", "1 d", "1__0", "+"] {
        assert_eq!(None, bitsOf(text), "{text}");
    }
}

#[test]
fn TellsWhatTextIsNotANumber() {
    let problemOf = |text| Double::parseDouble(text).unwrap_err().getMessage().clone();
    assert_eq!("empty String", problemOf("  "));
    assert_eq!("For input string: \"1.5 2\"", problemOf(" 1.5 2 "));
}

#[test]
fn TellsNaNAndTheFiniteNumbers() {
    assert!(Double::isNaN(f64::NAN));
    assert!(!Double::isNaN(f64::INFINITY));
    assert!(Double::isFinite(Double::MAX_VALUE));
    assert!(!Double::isFinite(f64::NEG_INFINITY));
}
