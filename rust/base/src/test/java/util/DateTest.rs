use vitral_base::java::lang::{Object, System};
use vitral_base::java::util::{ArrayList, Date, HashMap};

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

/// `Date` is a key, and its order is the natural one.
#[test]
fn given_datesAsKeys_when_sorting_then_theOrderOfTheirTimes() {
    // Arrange
    let mut map = HashMap::new();
    let mut dates: ArrayList<Date> = ArrayList::new();

    // Act: the hashes of all of them are 0
    for i in (0..40).rev() {
        let date = Date::new_long((i << 32) + i);
        assert_eq!(0, Object::hashCode(&date));
        map.put(date, i);
        dates.add(date);
    }
    dates.sort_null();

    // Assert
    assert_eq!(40, map.size());
    for i in 0..40 {
        assert_eq!((i << 32) + i, dates[i].getTime());
        assert_eq!(i, *map.get(&dates[i]).unwrap());
    }
}
