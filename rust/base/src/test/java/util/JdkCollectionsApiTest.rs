use vitral_base::java::lang::{IndexOutOfBoundsException, Object, String, ThrowableType};
use vitral_base::java::util::{ArrayDeque, ArrayList, Collections, TreeMap, TreeSet};

#[test]
fn NCopiesGivesNEqualElements() {
    // Arrange
    let lengths = [0, 1, 2, 3, 7, 8, 9, 1000, 1024, 1025];

    for length in lengths {
        // Act
        let chars = Collections::nCopies(length, b'z').unwrap();
        let texts = Collections::nCopies(length, String::from("sky")).unwrap();

        // Assert
        assert_eq!(length, chars.size());
        assert_eq!(length, texts.size());
        for i in 0..length {
            assert_eq!(b'z', chars[i]);
            assert_eq!("sky", texts[i]);
        }
    }
}

#[test]
fn NCopiesGivesAListThatCanBeModified() {
    // Arrange
    let mut list = Collections::nCopies(3, String::from("a")).unwrap();

    // Act
    list.set(1, String::from("b")).unwrap();
    list.add(String::from("c"));

    // Assert
    assert_eq!(4, list.size());
    assert_eq!("a", list[0]);
    assert_eq!("b", list[1]);
    assert_eq!("a", list[2]);
}

#[test]
fn NCopiesOfANegativeLengthThrows() {
    let problem = Collections::nCopies(-1, 0).unwrap_err();

    assert_eq!("List length = -1", *problem.getMessage());
}

#[test]
fn SwapExchangesTwoPositions() {
    // Arrange
    let mut list = ArrayList::from(vec![1, 2, 3]);

    // Act
    Collections::swap(&mut list, 0, 2).unwrap();

    // Assert
    assert_eq!(3, list[0]);
    assert_eq!(1, list[2]);
    assert!(
        Collections::swap(&mut list, 0, 3)
            .unwrap_err()
            .isInstanceOf::<IndexOutOfBoundsException>()
    );
}

#[test]
fn ReverseExchangesTheEnds() {
    // Arrange
    let mut odd: ArrayList<i64> = (0..5).collect();
    let mut even = ArrayList::from(vec![1, 2]);
    let mut empty: ArrayList<i32> = ArrayList::new();

    // Act
    Collections::reverse(&mut odd);
    Collections::reverse(&mut even);
    Collections::reverse(&mut empty);

    // Assert
    for i in 0..5 {
        assert_eq!(4 - i, odd[i]);
    }
    assert_eq!(2, even[0]);
    assert_eq!(1, even[1]);
    assert_eq!(0, empty.size());
}

#[test]
fn SortUsesTheComparator() {
    let mut list = ArrayList::from(vec![2, 3, 1]);

    Collections::sort(&mut list, |a: &i32, b: &i32| b - a);

    assert_eq!([3, 2, 1], list._asSlice());
}

#[test]
fn ListsAreEqualByTheirElements() {
    // Arrange
    let mut first = ArrayList::new();
    let mut second = ArrayList::new();
    first.add(1);
    first.add(2);
    second.add(1);

    // Act / Assert
    assert!(!first.equals(&second));
    second.add(3);
    assert!(!first.equals(&second));
    second.set(1, 2).unwrap();
    assert!(first.equals(&second));
}

#[test]
fn CopyOfATreeSetIsIndependent() {
    // Arrange
    let mut original = TreeSet::new();
    original.add(3);
    original.add(1);

    // Act
    let copy = original.clone();
    original.add(9);

    // Assert
    assert_eq!(2, copy.size());
    assert_eq!(3, *copy.last().unwrap());
    assert_eq!(9, *original.last().unwrap());
    assert!(TreeSet::<i32>::new().last().is_err());
}

/// Java gives null for an empty deque.
#[test]
fn EmptyDeque() {
    let mut deque = ArrayDeque::new();
    assert!(deque.pop().is_err());
    assert!(deque.removeFirst().is_err());
    assert!(deque.removeLast().is_err());
    deque.push(5);
    assert_eq!(5, deque.pop().unwrap());
    assert!(deque.peekFirst().is_none());
    assert!(deque.peekLast().is_none());
    assert_eq!(0, deque.size());
}

#[test]
fn TreeMapGivesThePreviousValue() {
    let mut map = TreeMap::new();
    assert!(map.put(1, 10).isEmpty());
    assert_eq!(10, *map.put(1, 11).get().unwrap());
    assert_eq!(11, *map.remove(&1).get().unwrap());
    assert!(map.remove(&1).isEmpty());
}
