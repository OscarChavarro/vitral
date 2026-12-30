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
fn RoundTakesTheMiddleAwayFromZero() {
    assert_eq!(3, Math::round(2.5));
    assert_eq!(-3, Math::round(-2.5));
    assert_eq!(0, Math::round(0.49999999999999994));
}

#[test]
fn NextAfterGivesTheNeighbour() {
    assert_eq!(1.0 + f64::EPSILON, Math::nextAfter(1.0, 2.0));
    assert_eq!(f64::from_bits(1), Math::nextAfter(0.0, 1.0));
    assert_eq!(-f64::from_bits(1), Math::nextAfter(0.0, -1.0));
    assert_eq!(5.0, Math::nextAfter(5.0, 5.0));
}

#[test]
fn GetExponentAlsoOfSubnormals() {
    assert_eq!(0, Math::getExponent(1.5));
    assert_eq!(3, Math::getExponent(8.0f32));
    assert_eq!(-1074, Math::getExponent(f64::from_bits(1)));
    assert_eq!(-1023, Math::getExponent(f64::MIN_POSITIVE / 2.0));
}

#[test]
fn ScalbRoundsOnce() {
    assert_eq!(12.0, Math::scalb(1.5, 3));
    assert_eq!(f64::INFINITY, Math::scalb(1.0, 1024));
    assert_eq!(f64::from_bits(1), Math::scalb(1.0, -1074));
    assert_eq!(1.0, Math::scalb(f64::from_bits(1), 1074));
    // The middle of two subnormals goes to the even one, only with one rounding
    assert_eq!(f64::from_bits(2), Math::scalb(1.5, -1074));
    assert_eq!(0.0, Math::scalb(1.0, -1075));
    assert_eq!(f64::from_bits(1), Math::scalb(1.0 + f64::EPSILON, -1075));
    assert_eq!(0.0, Math::scalb(1.0, -5000));
    assert_eq!(f32::from_bits(1), Math::scalb(1.0f32, -149));
}
