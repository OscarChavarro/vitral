use vitral_base::java::lang::String;
use vitral_base::java::util::{ArrayList, Iterator, TreeSet};

#[test]
fn IteratorFirstLastAndCopyToList() {
    // Arrange
    let mut set: TreeSet<i64> = TreeSet::new();
    let mut expected = 10;
    let mut values = TreeSet::new();
    values.add(2.5);
    values.add(-1.0);
    let list = ArrayList::new_Iterator(values.iterator());
    let empty: TreeSet<i32> = TreeSet::new();

    // Act
    set.add(30);
    set.add(10);
    set.add(20);

    // Assert
    assert_eq!(10, *set.first().unwrap());
    assert_eq!(30, *set.last().unwrap());

    // Act
    let mut iterator = set.iterator();

    // Act / Assert
    while iterator.hasNext() {
        assert_eq!(expected, *iterator.next().unwrap());
        expected += 10;
    }
    assert!(iterator.next().is_err());

    // Assert
    assert_eq!([-1.0, 2.5], list._asSlice());
    assert!(empty.first().is_err());
}

#[test]
fn given_twoSets_when_comparing_then_theyAreEqualByTheirElements() {
    // Arrange
    let mut set: TreeSet<String> = ["b", "a", "c"].into_iter().map(String::from).collect();
    let other: TreeSet<String> = ["c", "b", "a"].into_iter().map(String::from).collect();

    // Act / Assert
    assert!(set.equals(&other));
    assert!(set.remove("b"));
    assert!(!set.remove("b"));
    assert!(!set.contains("b"));
    assert!(!set.equals(&other));
    set.add(String::from("d"));
    assert!(!set.equals(&other));
    assert_eq!("[\"a\", \"c\", \"d\"]", format!("{:?}", set.toArray()));
}

#[test]
fn given_decimals_when_adding_then_theyHaveTheOrderOfFloatCompareTo() {
    let mut set: TreeSet<f32> = TreeSet::new();

    assert!(set.add(f32::NAN));
    assert!(set.add(0.0));
    assert!(set.add(-0.0));
    assert!(!set.add(f32::NAN));
    assert!(!set.add(-0.0));
    assert_eq!(3, set.size());
    assert!(!set.contains(&1.0));
    assert!(set.remove(&-0.0));
    assert!(set.contains(&0.0));
}

#[test]
fn given_aSet_when_elementsAreRemoved_then_theOtherOnesKeepTheirOrder() {
    // Arrange
    let mut set: TreeSet<i32> = (0..100).map(|i| i * 37 % 100).collect();
    let copy = set.clone();

    // Act
    for i in (0..100).step_by(2) {
        assert!(set.remove(&i));
        assert!(!set.remove(&i));
    }

    // Assert
    let odd: Vec<i32> = (0..50).map(|i| 2 * i + 1).collect();
    assert_eq!(odd, set.iter().copied().collect::<Vec<_>>());
    assert_eq!(odd, set.toArray().into_iter().collect::<Vec<_>>());
    assert_eq!(odd, set.clone().into_iter().collect::<Vec<_>>());
    assert_eq!((1, 99), (*set.first().unwrap(), *set.last().unwrap()));
    assert_eq!(100, copy.size());
    assert!(!set.equals(&copy));
    for i in (0..100).step_by(2) {
        set.add(i);
    }
    assert!(set.equals(&copy));
}
