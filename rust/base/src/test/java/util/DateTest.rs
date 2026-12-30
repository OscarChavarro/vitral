use vitral_base::java::lang::System;
use vitral_base::java::util::Date;

#[test]
fn given_twoDates_when_comparing_then_theirOrder() {
    let early = Date::new_long(-5);
    let mut late = Date::new_long(1234567890123);
    assert!(early.before(&late) && late.after(&early));
    assert!(!early.before(&early) && !early.after(&early));
    assert_eq!(
        (-1, 1, 0),
        (early.compareTo(&late), late.compareTo(&early), late.compareTo(&late))
    );
    assert!(!early.equals(&late));
    // As JDK 17
    assert_eq!(1912276436, late.hashCode());
    assert_eq!(705032702, Date::new_long(-5000000000).hashCode());
    late.setTime(-5);
    assert_eq!(-5, late.getTime());
    assert!(early.equals(&late));
}

#[test]
fn given_noTime_when_constructing_then_thePresentInstant() {
    let before = System::currentTimeMillis();
    let time = Date::new().getTime();
    assert!((before..=System::currentTimeMillis()).contains(&time));
}
