use vitral_base::java::lang::{Double, Float, Integer, Long};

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
