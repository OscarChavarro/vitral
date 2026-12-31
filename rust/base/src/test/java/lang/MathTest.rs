use vitral_base::java::lang::Math;

#[test]
fn Atan2GivesTheAngleInTheFourQuadrants() {
    assert_eq!(Math::PI / 2.0, Math::atan2(1.0, 0.0));
    assert_eq!(Math::PI, Math::atan2(0.0, -1.0));
    assert_eq!(-Math::PI, Math::atan2(-0.0, -1.0));
    assert_eq!(-Math::PI / 2.0, Math::atan2(-1.0, 0.0));
    assert_eq!(0.0, Math::atan2(0.0, 0.0));
}

#[test]
fn AbsMinAndMaxTakeAnyNumber() {
    assert_eq!(3, Math::abs(-3));
    assert_eq!(i32::MIN, Math::abs(i32::MIN));
    assert!(Math::abs(-0.0f64).is_sign_positive());
    assert_eq!(2.5f32, Math::max(2.5f32, -1.0));
    assert_eq!(-7i64, Math::min(4, -7i64));
}

#[test]
fn RoundTakesTheMiddleUp() {
    assert_eq!(3, Math::round(2.5));
    assert_eq!(-2, Math::round(-2.5));
    assert_eq!(-3, Math::round(-2.6));
    assert_eq!(0, Math::round(-0.5));
    assert_eq!(0, Math::round(0.49999999999999994));
    assert_eq!(4503599627370497, Math::round(4503599627370497.0));
}

#[test]
fn RoundSaturatesAndGivesZeroForNaN() {
    assert_eq!(0, Math::round(f64::NAN));
    assert_eq!(i64::MAX, Math::round(1e300));
    assert_eq!(i64::MIN, Math::round(-1e300));
    assert_eq!(i64::MAX, Math::round(f64::INFINITY));
    assert_eq!(i64::MIN, Math::round(f64::NEG_INFINITY));
}

#[test]
fn MinAndMaxPropagateNaN() {
    assert!(Math::min(f64::NAN, 1.0).is_nan() && Math::min(1.0, f64::NAN).is_nan());
    assert!(Math::max(f64::NAN, 1.0).is_nan() && Math::max(1.0, f64::NAN).is_nan());
    assert!(Math::min(f32::NAN, 1.0).is_nan() && Math::min(1.0, f32::NAN).is_nan());
    assert!(Math::max(f32::NAN, 1.0).is_nan() && Math::max(1.0, f32::NAN).is_nan());
}

#[test]
fn MinAndMaxOrderTheZeros() {
    assert!(Math::min(0.0f64, -0.0).is_sign_negative() && Math::min(-0.0f64, 0.0).is_sign_negative());
    assert!(Math::max(0.0f64, -0.0).is_sign_positive() && Math::max(-0.0f64, 0.0).is_sign_positive());
    assert!(Math::min(0.0f32, -0.0).is_sign_negative() && Math::min(-0.0f32, 0.0).is_sign_negative());
    assert!(Math::max(0.0f32, -0.0).is_sign_positive() && Math::max(-0.0f32, 0.0).is_sign_positive());
}

#[test]
fn MinAndMaxInBothOrders() {
    assert_eq!((-1, 2), (Math::min(2, -1), Math::max(-1, 2)));
    assert_eq!((-1i64, 2i64), (Math::min(2i64, -1), Math::max(-1i64, 2)));
    assert_eq!((-1.5f32, 2.0f32), (Math::min(2.0f32, -1.5), Math::max(-1.5f32, 2.0)));
    assert_eq!((-1.5f64, 2.0f64), (Math::min(2.0, -1.5), Math::max(-1.5, 2.0)));
    assert_eq!((-1.5f32, 2.0f32), (Math::min(-1.5f32, 2.0), Math::max(2.0f32, -1.5)));
    assert_eq!((-1.5f64, 2.0f64), (Math::min(-1.5, 2.0), Math::max(2.0, -1.5)));
}

#[test]
fn AbsOfEachType() {
    assert_eq!(3i64, Math::abs(-3i64));
    assert_eq!(2.5f32, Math::abs(-2.5f32));
    assert_eq!(2.5, Math::abs(2.5));
    assert!(Math::abs(f64::NAN).is_nan());
}

#[test]
fn PowGivesNaNWhereTheCLibraryGivesOne() {
    assert!(Math::pow(1.0, f64::NAN).is_nan());
    assert!(Math::pow(1.0, f64::INFINITY).is_nan());
    assert!(Math::pow(-1.0, f64::NEG_INFINITY).is_nan());
    assert!(Math::pow(1.0f32, f32::NAN).is_nan());
    assert!(Math::pow(-1.0f32, f32::INFINITY).is_nan());
}

#[test]
fn PowOfOtherValues() {
    assert_eq!(8.0, Math::pow(2.0, 3.0));
    assert_eq!(8.0f32, Math::pow(2.0f32, 3.0));
    assert_eq!(1.0, Math::pow(f64::NAN, 0.0));
    assert_eq!(0.0, Math::pow(2.0, f64::NEG_INFINITY));
}

#[test]
fn RoundingToIntegers() {
    assert_eq!(-3.0, Math::floor(-2.5));
    assert_eq!(-3.0f32, Math::floor(-2.5f32));
    assert_eq!(-2.0, Math::ceil(-2.5));
}

fn assertNear(expected: f64, value: f64, tolerance: f64) {
    assert!((expected - value).abs() <= tolerance, "{expected} {value}");
}

#[test]
fn ElementaryFunctionsOfDouble() {
    assert_eq!(3.0, Math::sqrt(9.0));
    assertNear(1.0, Math::log(Math::E), 1e-15);
    assertNear(3.0, Math::log10(1000.0), 1e-15);
    assertNear(Math::E, Math::exp(1.0), 1e-15);
    assertNear(0.5, Math::sin(Math::PI / 6.0), 1e-15);
    assertNear(0.5, Math::cos(Math::PI / 3.0), 1e-15);
    assertNear(1.0, Math::tan(Math::PI / 4.0), 1e-15);
    assertNear(Math::PI / 6.0, Math::asin(0.5), 1e-15);
    assertNear(Math::PI / 3.0, Math::acos(0.5), 1e-15);
    assertNear(Math::PI / 4.0, Math::atan(1.0), 1e-15);
}

#[test]
fn ElementaryFunctionsOfFloat() {
    let pi = Math::PI as f32;
    assert_eq!(3.0f32, Math::sqrt(9.0f32));
    assertNear(1.0, Math::log(Math::E as f32).into(), 1e-6);
    assertNear(Math::E, Math::exp(1.0f32).into(), 1e-6);
    assertNear(0.5, Math::sin(pi / 6.0).into(), 1e-6);
    assertNear(0.5, Math::cos(pi / 3.0).into(), 1e-6);
    assertNear(1.0, Math::tan(pi / 4.0).into(), 1e-6);
    assertNear(Math::PI / 6.0, Math::asin(0.5f32).into(), 1e-6);
    assertNear(Math::PI / 3.0, Math::acos(0.5f32).into(), 1e-6);
}

#[test]
fn AngleConversions() {
    assert_eq!(Math::PI, Math::toRadians(180.0));
    assert_eq!(180.0, Math::toDegrees(Math::PI));
}

#[test]
fn NextAfterGivesTheNeighbour() {
    assert_eq!(1.0 + f64::EPSILON, Math::nextAfter(1.0, 2.0));
    assert_eq!(f64::from_bits(1), Math::nextAfter(0.0, 1.0));
    assert_eq!(-f64::from_bits(1), Math::nextAfter(0.0, -1.0));
    assert_eq!(5.0, Math::nextAfter(5.0, 5.0));
    assert_eq!(1.0 - f64::EPSILON / 2.0, Math::nextAfter(1.0, 0.0));
    assert!(Math::nextAfter(f64::NAN, 1.0).is_nan());
    assert!(Math::nextAfter(1.0, f64::NAN).is_nan());
}

#[test]
fn GetExponentIsTheUnbiasedField() {
    assert_eq!(0, Math::getExponent(1.5));
    assert_eq!(3, Math::getExponent(-8.0));
    assert_eq!(-1022, Math::getExponent(f64::MIN_POSITIVE));
    assert_eq!(-1023, Math::getExponent(f64::from_bits(1)));
    assert_eq!(-1023, Math::getExponent(0.0));
    assert_eq!(1023, Math::getExponent(f64::MAX));
    assert_eq!(1024, Math::getExponent(f64::NEG_INFINITY));
    assert_eq!(1024, Math::getExponent(f64::NAN));
    assert_eq!(3, Math::getExponent(-8.0f32));
    assert_eq!(-127, Math::getExponent(f32::from_bits(1)));
    assert_eq!(-127, Math::getExponent(0.0f32));
    assert_eq!(128, Math::getExponent(f32::INFINITY));
}

#[test]
fn ScalbRoundsOnce() {
    assert_eq!(12.0, Math::scalb(1.5, 3));
    assert_eq!(f64::INFINITY, Math::scalb(1.0, 1024));
    assert_eq!(f64::INFINITY, Math::scalb(1.0, 5000));
    assert_eq!(f64::from_bits(1), Math::scalb(1.0, -1074));
    assert_eq!(1.0, Math::scalb(f64::from_bits(1), 1074));
    // The middle of two subnormals goes to the even one, only with one rounding
    assert_eq!(f64::from_bits(2), Math::scalb(1.5, -1074));
    assert_eq!(0.0, Math::scalb(1.0, -1075));
    assert_eq!(f64::from_bits(1), Math::scalb(1.0 + f64::EPSILON, -1075));
    assert_eq!(0.0, Math::scalb(1.0, -5000));
    assert_eq!(f32::from_bits(1), Math::scalb(1.0f32, -149));
}
