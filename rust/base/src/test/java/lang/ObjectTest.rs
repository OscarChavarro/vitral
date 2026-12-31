use std::sync::Arc;

use vitral_base::java::lang::Object;

// The expected values are the ones of the classes of the JDK 17 that box the numbers.

/// A class without `equals` nor `hashCode`.
struct Plain {
    _number: i32,
}

impl Object for Plain {}

#[test]
fn given_aClassWithoutEquals_when_comparing_then_itIsOnlyEqualToItself() {
    let objects = [Plain { _number: 1 }, Plain { _number: 1 }];

    assert!(objects[0].equals(&objects[0]));
    assert!(!objects[0].equals(&objects[1]));
    assert_eq!(objects[0].hashCode(), objects[0].hashCode());
    assert_eq!(None, objects[0]._compareKeys(&objects[1]));
}

#[test]
fn given_sharedObjects_when_comparing_then_byIdentity() {
    let first = Arc::new(7);
    let same = Arc::clone(&first);
    let other = Arc::new(7);

    assert!(first.equals(&same));
    assert!(!first.equals(&other));
    assert_eq!(first.hashCode(), same.hashCode());
}

#[test]
fn given_numbers_when_comparing_then_asTheirClassesOfJava() {
    assert!(1.5f32.equals(&1.5));
    assert!(f32::NAN.equals(&f32::NAN));
    assert!(!0.0f32.equals(&-0.0));
    assert_eq!(1069547520, 1.5f32.hashCode());
    assert!(true.equals(&true));
    assert!(!true.equals(&false));
}

/// The order of the keys of a `HashMap` with the same hash.
#[test]
fn given_keys_when_ordering_then_asCompareToOfJava() {
    assert_eq!(Some(-1), 1i32._compareKeys(&2).map(i32::signum));
    assert_eq!(Some(1), 5i64._compareKeys(&-5).map(i32::signum));
    assert_eq!(Some(-1), false._compareKeys(&true).map(i32::signum));
    assert_eq!(Some(1), 0.0f32._compareKeys(&-0.0));
    assert_eq!(Some(0), f64::NAN._compareKeys(&f64::NAN));
    assert_eq!(Some(-1), 1e300f64._compareKeys(&f64::NAN));
}
