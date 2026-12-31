use std::cell::Cell;

use vitral_base::java::lang::{Object, String, ThrowableType};
use vitral_base::java::util::{ArrayList, Comparator, Iterator};

// Contract tests for `ArrayList`, the emulation of `java.util.ArrayList`: positional
// insertion and removal (with the Java bounds checks), growth from the empty default
// state, value semantics of copies and moves for element types that own memory, and
// the writable element references the hot loops of the toolkit use.

thread_local! {
    static LIVE_INSTANCES: Cell<i32> = const { Cell::new(0) };
}

/// Element that owns heap memory and counts its live instances.
struct OwningItem {
    value: Box<i32>,
}

impl OwningItem {
    fn new(value: i32) -> OwningItem {
        LIVE_INSTANCES.set(LIVE_INSTANCES.get() + 1);
        OwningItem { value: Box::new(value) }
    }

    fn get(&self) -> i32 {
        *self.value
    }

    fn set(&mut self, value: i32) {
        *self.value = value;
    }
}

impl Clone for OwningItem {
    fn clone(&self) -> Self {
        OwningItem::new(self.get())
    }
}

impl Drop for OwningItem {
    fn drop(&mut self) {
        LIVE_INSTANCES.set(LIVE_INSTANCES.get() - 1);
    }
}

fn listOf(count: i32) -> ArrayList<i32> {
    let mut list = ArrayList::new();
    for i in 0..count {
        list.add(i);
    }
    list
}

fn listOfTexts(texts: &[&str]) -> ArrayList<String> {
    let mut list = ArrayList::new();
    for &text in texts {
        list.add(String::from(text));
    }
    list
}

fn orderByKey(a: &String, b: &String) -> bool {
    a.charAt(0) < b.charAt(0)
}

#[test]
fn StringElementsAreComparedWithEquals() {
    // Arrange
    let mut list = listOfTexts(&["one", "two"]);

    // Assert
    assert_eq!(1, list.indexOf(&String::from("two")));
    assert!(list.contains(&String::from("one")));

    // Act
    let removed1 = list.remove_T(&String::from("one"));
    let removed2 = list.remove_T(&String::from("one"));

    // Assert
    assert!(removed1);
    assert!(!removed2);
    assert_eq!(1, list.size());
}

#[test]
fn SortNullUsesCompareTo() {
    // Arrange
    let mut list = listOfTexts(&["pear", "apple", "fig"]);

    // Act
    list.sort_null();

    // Assert
    assert_eq!("apple", list[0]);
    assert_eq!("fig", list[1]);
    assert_eq!("pear", list[2]);
}

#[test]
fn SortWithComparatorAndLambda() {
    // Arrange
    struct Descending;
    impl Comparator<i32> for Descending {
        fn compare(&self, a: &i32, b: &i32) -> i32 {
            b - a
        }
    }
    let mut list = ArrayList::from(vec![2, 5, 1]);

    // Act
    list.sort(Descending);

    // Assert
    assert_eq!(5, list[0]);
    assert_eq!(1, list[2]);

    // Act
    list.sort(|a: &i32, b: &i32| a - b);

    // Assert
    assert_eq!(1, list[0]);
    assert_eq!(5, list[2]);
}

#[test]
fn DefaultListIsEmptyAndGrowsOnAdd() {
    // Arrange
    let mut list = ArrayList::new();

    // Assert
    assert_eq!(0, list.size());
    assert!(list.isEmpty());
    assert!(list._asSlice().is_empty());

    // Act / Assert
    for i in 0..1000 {
        assert!(list.add(i));
    }

    // Assert
    assert_eq!(1000, list.size());
    for i in 0..1000 {
        assert_eq!(i, list[i]);
    }
}

#[test]
fn AddAtIndexOnEmptyListInsertsTheFirstElement() {
    // Arrange
    // A default list has no storage: add(0, e) must allocate it before any access
    let mut list = ArrayList::new();

    // Act
    list.add_long(0, 7).unwrap();

    // Assert
    assert_eq!(1, list.size());
    assert_eq!(7, list[0]);
}

#[test]
fn AddAtIndexShiftsTheFollowingElements() {
    // Arrange
    let mut list = listOf(3); // 0 1 2

    // Act
    list.add_long(0, 10).unwrap(); // 10 0 1 2
    list.add_long(2, 20).unwrap(); // 10 0 20 1 2
    list.add_long(list.size(), 30).unwrap(); // 10 0 20 1 2 30

    // Assert
    assert_eq!([10, 0, 20, 1, 2, 30], list._asSlice());
}

#[test]
fn RepeatedAddFirstReversesTheInsertionOrder() {
    // Arrange
    // As Java 21 `List.addFirst`, across several growths of the storage
    let mut list = ArrayList::new();

    // Act
    for i in 0..100 {
        list.add_long(0, i).unwrap();
    }

    // Assert
    assert_eq!(100, list.size());
    for i in 0..100 {
        assert_eq!(99 - i, list[i]);
    }
}

#[test]
fn AddAtIndexOutOfRangeThrowsAndKeepsTheList() {
    // Arrange
    let mut list = listOf(3);
    let mut empty = ArrayList::new();

    // Act / Assert
    assert!(list.add_long(-1, 5).is_err());
    assert!(list.add_long(4, 5).is_err());
    assert!(empty.add_long(1, 5).is_err());

    // Assert
    assert_eq!(3, list.size());
    assert_eq!(0, list[0]);
    assert_eq!(2, list[2]);
    assert_eq!(0, empty.size());
}

#[test]
fn RemoveAtIndexShiftsAndChecksBounds() {
    // Arrange
    let mut list = listOf(5); // 0 1 2 3 4

    // Act
    list.remove(0).unwrap(); // 1 2 3 4
    list.remove(2).unwrap(); // 1 2 4

    // Assert
    assert_eq!([1, 2, 4], list._asSlice());

    // Act / Assert
    assert!(list.remove(-1).is_err());
    assert!(list.remove(3).is_err());

    // Assert
    assert_eq!(3, list.size());
}

#[test]
fn RemoveElementRemovesTheFirstEqualOne() {
    // Arrange
    let mut list = listOfTexts(&["a", "b", "a"]);

    // Act
    list.remove_T(&String::from("a"));

    // Assert
    assert_eq!(2, list.size());
    assert_eq!("b", list[0]);
    assert_eq!("a", list[1]);

    // Act
    list.remove_T(&String::from("missing"));

    // Assert
    assert_eq!(2, list.size());
}

#[test]
fn SetIndexOfAndContains() {
    // Arrange
    let mut list = listOf(4);

    // Act
    list.set(2, 42).unwrap();

    // Assert
    assert_eq!(2, list.indexOf(&42));
    assert_eq!(-1, list.indexOf(&2));
    assert!(list.contains(&3));
    assert!(!list.contains(&7));
}

#[test]
fn ClearKeepsTheListUsable() {
    // Arrange
    let mut list = listOfTexts(&["first", "second"]);

    // Act
    list.clear();

    // Assert
    assert!(list.isEmpty());

    // Act
    list.add(String::from("third"));

    // Assert
    assert_eq!(1, list.size());
    assert_eq!("third", list[0]);
}

#[test]
fn OperatorBracketGivesAWritableReference() {
    // Arrange
    let mut list = ArrayList::new();
    list.add(OwningItem::new(1));
    list.add(OwningItem::new(2));
    list.get_mut(1).unwrap().set(20);
    let first = &mut list[0];
    first.set(10);

    // Act
    let view = &list;

    // Assert
    assert_eq!(10, list.get(0).unwrap().get());
    assert_eq!(20, list.get(1).unwrap().get());
    assert_eq!(20, view[1].get());
}

#[test]
fn CopiesAreIndependentForOwningElements() {
    // Arrange
    let before = LIVE_INSTANCES.get();

    // Act / Assert
    {
        let mut original = ArrayList::new();
        for i in 0..25 {
            original.add(OwningItem::new(i));
        }
        let mut copy = original.clone();
        let mut assigned = ArrayList::new();
        assigned.add(OwningItem::new(-1));
        assigned.clone_from(&original);
        copy[0].set(100);
        assigned[1].set(200);
        assert_eq!(0, original[0].get());
        assert_eq!(1, original[1].get());
        assert_eq!(100, copy[0].get());
        assert_eq!(200, assigned[1].get());
        assert_eq!(25, copy.size());
        assert_eq!(25, assigned.size());
        assert_eq!(before + 75, LIVE_INSTANCES.get());
    }

    // Assert
    assert_eq!(before, LIVE_INSTANCES.get());
}

#[test]
fn MovesTransferTheStorage() {
    // Arrange
    let mut source = listOfTexts(&["x", "y"]);
    let mut target = listOfTexts(&["z"]);

    // Act
    let moved = std::mem::take(&mut source);

    // Assert
    assert_eq!(0, source.size());
    assert_eq!(2, moved.size());
    assert_eq!("y", moved[1]);
    assert_eq!("z", target[0]);

    // Act
    target = moved;

    // Assert
    assert_eq!(2, target.size());
    assert_eq!("x", target[0]);

    // Act
    source.add(String::from("again")); // A list whose content was taken stays usable

    // Assert
    assert_eq!(1, source.size());
}

#[test]
fn StringElementsKeepTheirOwnCopies() {
    // Arrange
    let mut list = ArrayList::new();
    let mut text = String::from("name");
    list.add(text.clone());
    text = String::from("changed");

    // Act
    list.add_long(0, text).unwrap();

    // Assert
    assert_eq!(2, list.size());
    assert_eq!("changed", list[0]);
    assert_eq!("name", list[1]);
}

#[test]
fn AddAllAppendsAndHandlesSelf() {
    // Arrange
    let mut list = listOf(3);

    // Act
    list.addAll(&list.clone());

    // Assert
    assert_eq!(6, list.size());
    assert_eq!(2, list[5]);
    assert!(list.equals(&list));
}

#[test]
fn AddAllKeepsTheOrderGrowsAndCopiesItselfRepeatedly() {
    // Arrange
    let mut list = ArrayList::from(b"abc".to_vec());
    let other: ArrayList<u8> = (0..1000).map(|i| b'0' + (i % 10) as u8).collect();
    let empty = ArrayList::new();

    // Act
    let changedByOther = list.addAll(&other);
    let changedByEmpty = list.addAll(&empty);
    let mut doubled = ArrayList::from(b"xyz".to_vec());
    for _ in 0..5 {
        doubled.addAll(&doubled.clone());
    }

    // Assert
    assert!(changedByOther);
    assert!(!changedByEmpty);
    assert_eq!(1003, list.size());
    assert_eq!(b'c', list[2]);
    for i in 0..1000 {
        assert_eq!(b'0' + (i % 10) as u8, list[3 + i]);
    }
    assert_eq!(96, doubled.size());
    for i in 0..96 {
        assert_eq!(b'x' + (i % 3) as u8, doubled[i]);
    }
}

#[test]
fn AddAllAtAnIndexInsertsInOrderGrowsAndCopiesItself() {
    // Arrange
    let mut list = listOf(3);
    let other = ArrayList::from(vec![8, 9]);
    let empty = ArrayList::new();
    let mut itself = listOf(3);

    // Act
    let changedInside = list.addAll_long(1, &other).unwrap();
    let changedAtStart = list.addAll_long(0, &other).unwrap();
    let changedAtEnd = list.addAll_long(list.size(), &other).unwrap();
    let changedByEmpty = list.addAll_long(2, &empty).unwrap();
    let changedByItself = itself.addAll_long(1, &itself.clone()).unwrap();

    // Assert: the results of JDK 17
    assert!(changedInside);
    assert!(changedAtStart);
    assert!(changedAtEnd);
    assert!(!changedByEmpty);
    assert!(changedByItself);
    assert_eq!([8, 9, 0, 8, 9, 1, 2, 8, 9], list._asSlice());
    assert_eq!([0, 0, 1, 2, 1, 2], itself._asSlice());
}

#[test]
fn AddAllOutOfRangeThrowsAndLeavesTheListUnchanged() {
    // Arrange
    let mut list = listOf(3);

    // Act
    let before = list.addAll_long(-1, &list.clone()).unwrap_err();
    let after = list.addAll_long(4, &ArrayList::new()).unwrap_err();

    // Assert
    assert_eq!("Index: -1, Size: 3", *before.getMessage());
    assert_eq!("Index: 4, Size: 3", *after.getMessage());
    assert_eq!(3, list.size());
}

#[test]
fn AddAllOfStringsCopiesEachElement() {
    // Arrange
    let mut list = listOfTexts(&["first"]);
    let mut other = listOfTexts(&["second"]);

    // Act
    list.addAll(&other);
    list.addAll(&list.clone());
    other.set(0, String::from("changed")).unwrap();

    // Assert
    assert_eq!(4, list.size());
    assert_eq!("second", list[1]);
    assert_eq!("first", list[2]);
    assert_eq!("second", list[3]);
}

#[test]
fn SortIsStable() {
    // Arrange
    let mut list = listOfTexts(&["b1", "a1", "b2", "a2"]);

    // Act
    list.sort(orderByKey);

    // Assert
    for (expected, text) in ["a1", "a2", "b1", "b2"].iter().zip(&list) {
        assert_eq!(expected, text);
    }
}

#[test]
fn IteratorVisitsTheElementsInOrder() {
    // Arrange
    let list = listOf(5);
    let mut sum = 0;
    let mut expected = 0;

    // Act
    let mut iterator = list.iterator();

    // Act / Assert
    while iterator.hasNext() {
        let value = *iterator.next().unwrap();
        assert_eq!(expected, value);
        expected += 1;
        sum += value;
    }

    // Assert
    assert_eq!(10, sum);
    assert!(iterator.next().is_err());
    assert_eq!("remove", *iterator.remove().unwrap_err().getMessage());
}

#[test]
fn GetAndSetCheckTheirIndex() {
    // Arrange
    let mut list = listOf(3);
    let empty: ArrayList<i32> = ArrayList::new();

    // Act / Assert
    assert!(list.get_mut(-1).is_err());
    assert!(list.get_mut(3).is_err());
    assert!(list.get(3).is_err());
    assert!(list.set(3, 5).is_err());
    assert!(list.set(-1, 5).is_err());
    assert!(empty.get(0).is_err());

    // Assert
    assert_eq!(3, list.size());
}

#[test]
fn OutOfBoundsMessagesAreTheOnesOfJava() {
    // Arrange
    let mut list = listOf(3);

    // Act / Assert
    let problem = list.get(5).unwrap_err();
    assert_eq!("Index 5 out of bounds for length 3", *problem.getMessage());
    let problem = list.add_long(5, 0).unwrap_err();
    assert_eq!("Index: 5, Size: 3", *problem.getMessage());
}

#[test]
fn SetAndRemoveGiveThePreviousElement() {
    // Arrange
    let mut list = listOfTexts(&["a", "b"]);

    // Act
    let replaced = list.set(1, String::from("c")).unwrap();
    let removed = list.remove(0).unwrap();

    // Assert
    assert_eq!("b", replaced);
    assert_eq!("a", removed);
    assert_eq!(1, list.size());
    assert_eq!("c", list[0]);
}

#[test]
fn NegativeCapacityThrows() {
    assert!(ArrayList::<i32>::new_long(-1).is_err());
}

#[test]
fn CapacityIsNotTheSize() {
    let mut list = ArrayList::new_long(5).unwrap();
    assert!(list.isEmpty());
    for i in 0..20 {
        list.add(i);
    }
    assert_eq!(20, list.size());
    assert_eq!(19, list[19]);
}

#[test]
fn ToArrayGivesACopy() {
    let mut list = listOf(3);
    let copy = list.toArray();
    list.set(0, 9).unwrap();
    assert_eq!([0, 1, 2], copy._asSlice());
}

/// The values are the ones of `List.hashCode` of JDK 17.
#[test]
fn HashCodeIsTheOneOfJava() {
    let numbers: ArrayList<i32> = (1..4).collect();
    assert_eq!(30817, numbers.hashCode());
    assert_eq!(4066, listOfTexts(&["a", "b"]).hashCode());
    assert_eq!(1, ArrayList::<i32>::new().hashCode());
    assert_eq!(numbers.hashCode(), numbers.clone().hashCode());
}

#[test]
fn LoopsCanChangeTheElements() {
    let mut list = listOf(3);
    for element in &mut list {
        *element += 1;
    }
    for element in list.iter_mut() {
        *element *= 10;
    }
    assert_eq!([10, 20, 30], list._asSlice());
    assert!(list.into_iter().eq([10, 20, 30]));
}
