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
