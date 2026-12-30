use std::rc::Rc;

use vitral_base::java::lang::{Object, String};
use vitral_base::java::util::{Iterator, LinkedHashSet};

#[test]
fn AddContainsAndRemove() {
    let mut set = LinkedHashSet::new();
    assert!(set.isEmpty());
    assert!(set.add(String::from("one")));
    assert!(set.add(String::from("two")));
    assert!(!set.add(String::from("one")));
    assert_eq!(set.size(), 2);
    assert!(set.contains("two"));
    assert!(!set.contains("three"));
    assert!(set.remove("one"));
    assert!(!set.remove("one"));
    assert_eq!(set.size(), 1);
}

#[test]
fn IteratesInTheOrderOfInsertion() {
    let mut set: LinkedHashSet<i64> = LinkedHashSet::new();
    for i in 0..500 {
        set.add((i * 104729) % 1000003);
    }
    let mut expected = 0;
    let mut iterator = set.iterator();
    while iterator.hasNext() {
        assert_eq!(*iterator.next().unwrap(), (expected * 104729) % 1000003);
        expected += 1;
    }
    assert_eq!(expected, 500);
}

#[test]
fn AddAllSaysWhetherTheSetChanged() {
    let mut set = LinkedHashSet::new();
    set.add(1);
    let mut other = LinkedHashSet::new();
    other.add(2);
    other.add(1);
    assert!(set.addAll(&other));
    assert!(!set.addAll(&other));
    assert_eq!(set.size(), 2);
    assert_eq!(*set.iterator().next().unwrap(), 1);
}

#[test]
fn CopyDoesNotShareElements() {
    let mut set: LinkedHashSet<i32> = (0..40).collect();
    let copy = set.clone();
    set.clear();
    assert_eq!(set.size(), 0);
    assert_eq!(copy.size(), 40);
    assert!(copy.contains(&39));
}

#[test]
fn PointersAreComparedByIdentity() {
    let values = [Rc::new(3), Rc::new(3)];
    let mut set = LinkedHashSet::new();
    assert!(set.add(values[0].clone()));
    assert!(set.add(values[1].clone()));
    assert!(!set.add(values[0].clone()));
}

#[test]
fn ContainsAllLooksForEveryElementOfTheOtherSet() {
    let mut all = LinkedHashSet::new();
    let mut some = LinkedHashSet::new();
    assert!(all.containsAll(&some));
    some.add(2);
    assert!(!all.containsAll(&some));
    all.add(1);
    all.add(2);
    assert!(all.containsAll(&some));
    assert!(!some.containsAll(&all));
}

#[test]
fn NegativeCapacityThrows() {
    assert!(LinkedHashSet::<i32>::new_long(-1).is_err());
}

#[test]
fn EqualsAndHashCodeDoNotDependOnTheOrder() {
    let mut a = LinkedHashSet::new();
    let mut b = LinkedHashSet::new();
    a.add(1);
    a.add(2);
    b.add(2);
    assert!(!a.equals(&b));
    b.add(1);
    assert!(a.equals(&b));
    assert_eq!(a.hashCode(), 3);
    assert_eq!(b.hashCode(), 3);
}

#[test]
fn given_aSet_when_itsIteratorRemoves_then_theOthersKeepTheirOrder() {
    // Arrange
    let mut set: LinkedHashSet<i32> = [5, 3, 8, 1].into_iter().collect();

    // Act
    let mut iterator = set.iterator_mut();
    while iterator.hasNext() {
        if *iterator.next().unwrap() == 3 {
            iterator.remove().unwrap();
        }
    }

    // Assert
    assert_eq!([5, 8, 1], set.toArray()._asSlice());
    assert!(set.into_iter().eq([5, 8, 1]));
}
