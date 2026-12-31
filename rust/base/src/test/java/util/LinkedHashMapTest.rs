use std::rc::Rc;

use vitral_base::java::lang::{Double, Object, String};
use vitral_base::java::util::{Iterator, LinkedHashMap, Map_Entry};

/// A key with the methods of a Java class; all of them are in the same bucket.
struct CollidingKey {
    value: i32,
}

impl Object for CollidingKey {
    fn equals(&self, other: &Self) -> bool {
        self.value == other.value
    }

    fn hashCode(&self) -> i32 {
        7
    }
}

#[test]
fn IteratesInTheOrderOfInsertion() {
    let mut map = LinkedHashMap::new();
    for i in 0..1000 {
        assert!(!map.put((i * 7919) % 100003, i).isPresent());
    }
    assert_eq!(map.size(), 1000);
    let mut expected = 0;
    let mut iterator = map.entrySet().iterator();
    while iterator.hasNext() {
        let entry = iterator.next().unwrap();
        assert_eq!(*entry.getKey(), (expected * 7919) % 100003);
        assert_eq!(*entry.getValue(), expected);
        expected += 1;
    }
    assert_eq!(expected, 1000);
}

#[test]
fn PutOfAPresentKeyChangesTheValueAndKeepsThePlace() {
    let mut map = LinkedHashMap::new();
    assert!(!map.put(String::from("a"), 1).isPresent());
    assert!(!map.put(String::from("b"), 2).isPresent());
    assert_eq!(1, *map.put(String::from("a"), 3).get().unwrap());
    assert_eq!(map.size(), 2);
    assert_eq!(*map.get("a").unwrap(), 3);
    assert_eq!(*map.keySet().iterator().next().unwrap(), "a");
}

#[test]
fn PutIfAbsentGivesThePreviousValueOrNull() {
    let mut map = LinkedHashMap::new();
    assert!(map.putIfAbsent(String::from("b"), 2).is_none());
    assert_eq!(*map.putIfAbsent(String::from("b"), 9).unwrap(), 2);
    assert_eq!(*map.get("b").unwrap(), 2);
    assert_eq!(map.size(), 1);
}

#[test]
fn PutIfAbsentReplacesANull() {
    let mut map = LinkedHashMap::new();
    assert!(map.putIfAbsent_Option(1, None).is_none());
    assert!(map.containsKey(&1));
    assert!(map.putIfAbsent_Option(1, Some(5)).is_none());
    assert_eq!(*map.get(&1).unwrap(), Some(5));
    assert_eq!(map.putIfAbsent_Option(1, None), Some(&mut 5));
}

/// The function can not change the map, so there is no
/// `ConcurrentModificationException`.
#[test]
fn ComputeIfAbsentGivesTheValueOfTheKey() {
    let mut map = LinkedHashMap::new();
    assert_eq!(*map.computeIfAbsent(3, |key| key * 10), 30);
    assert_eq!(*map.computeIfAbsent(3, |_| unreachable!()), 30);
    let mut pointers: LinkedHashMap<i32, Option<i32>> = LinkedHashMap::new();
    assert!(pointers.computeIfAbsent_Option(1, |_| None).is_none());
    assert!(!pointers.containsKey(&1));
    pointers.put(1, None);
    assert_eq!(pointers.computeIfAbsent_Option(1, |key| Some(key + 1)), Some(&mut 2));
    assert_eq!(pointers.computeIfAbsent_Option(1, |_| unreachable!()), Some(&mut 2));
    assert_eq!(pointers.computeIfAbsent_Option(5, |key| Some(key + 1)), Some(&mut 6));
}

#[test]
fn NegativeCapacityThrows() {
    assert!(LinkedHashMap::<i32, i32>::new_long(-1).is_err());
    assert!(LinkedHashMap::<i32, i32>::new_long(0).is_ok());
}

#[test]
fn EqualsAndHashCode() {
    let mut a = LinkedHashMap::new();
    let mut b = LinkedHashMap::new();
    assert!(a.equals(&b));
    assert_eq!(a.hashCode(), 0);
    a.put(String::from("a"), 1);
    a.put(String::from("b"), 2);
    b.put(String::from("b"), 2);
    assert!(!a.equals(&b));
    b.put(String::from("a"), 1);
    assert!(a.equals(&b));
    assert_eq!(a.hashCode(), b.hashCode());
    assert_eq!(a.hashCode(), (97 ^ 1) + (98 ^ 2));
    b.put(String::from("a"), 3);
    assert!(!a.equals(&b));
    let entryOfA = a.entrySet().iterator().next().unwrap();
    let entryOfB = b.entrySet().iterator().next().unwrap();
    assert!(!entryOfA.equals(entryOfB));
}

#[test]
fn RemovedKeyGoesToTheEndWhenItIsPutAgain() {
    let mut map = LinkedHashMap::new();
    map.put(1, 1);
    map.put(2, 2);
    map.put(3, 3);
    assert!(map.remove(&1).isPresent());
    assert!(!map.remove(&1).isPresent());
    map.put(1, 4);
    let mut iterator = map.keySet().iterator();
    assert_eq!(*iterator.next().unwrap(), 2);
    assert_eq!(*iterator.next().unwrap(), 3);
    assert_eq!(*iterator.next().unwrap(), 1);
    assert!(!iterator.hasNext());
    assert!(iterator.next().is_err());
}

#[test]
fn GetOfAnAbsentKey() {
    let mut map = LinkedHashMap::new();
    assert!(map.get(&1).is_none());
    assert!(!map.containsKey(&1));
    assert_eq!(*map.getOrDefault(&1, &2.5), 2.5);
    map.put(1, 1.5);
    assert_eq!(*map.getOrDefault(&1, &2.5), 1.5);
    assert!(map.containsKey(&1));
}

#[test]
fn KeysOfTheSameBucket() {
    let mut map = LinkedHashMap::new();
    for value in 0..50 {
        map.put(CollidingKey { value }, value);
    }
    for value in (0..50).step_by(2) {
        assert!(map.remove(&CollidingKey { value }).isPresent());
    }
    assert_eq!(map.size(), 25);
    for value in 0..50 {
        assert_eq!(map.containsKey(&CollidingKey { value }), value % 2 == 1);
    }
}

#[test]
fn IteratorRemoves() {
    let mut map: LinkedHashMap<i32, i32> = (0..10).map(|i| (i, i)).collect();
    let mut iterator = map.entrySet_mut().iterator();
    assert!(iterator.remove().is_err());
    while iterator.hasNext() {
        if iterator.next().unwrap().getKey() % 3 != 0 {
            iterator.remove().unwrap();
            assert!(iterator.remove().is_err());
        }
    }
    assert_eq!(map.size(), 4);
    assert!(map.containsKey(&9));
    assert!(!map.containsKey(&8));
}

#[test]
fn ViewsFollowTheMapAndTheirValuesCanBeChanged() {
    let mut map = LinkedHashMap::new();
    assert!(map.values().isEmpty());
    map.put(4, 40);
    map.put(5, 50);
    assert_eq!(map.values().size(), 2);
    *map.values_mut().iterator().next().unwrap() = 41;
    assert_eq!(*map.get(&4).unwrap(), 41);
    let previous = map.entrySet_mut().iterator().next().unwrap().setValue(42);
    assert_eq!(previous, 41);
    assert_eq!(*map.get(&4).unwrap(), 42);
}

#[test]
fn CopyAndMove() {
    let mut map = LinkedHashMap::new();
    for i in (1..=20).rev() {
        map.put(i, i * i);
    }
    let copy = map.clone();
    map.clear();
    assert!(map.isEmpty());
    assert!(!map.entrySet().iterator().hasNext());
    assert_eq!(copy.size(), 20);
    assert_eq!(*copy.keySet().iterator().next().unwrap(), 20);
    map.clone_from(&copy);
    map.put(100, 1);
    assert_eq!(copy.size(), 20);
    assert_eq!(map.size(), 21);
    let moved = map;
    assert_eq!(moved.size(), 21);
    let mut all = LinkedHashMap::new();
    all.put(3, 0);
    all.putAll(&copy);
    assert_eq!(all.size(), 20);
    assert_eq!(*all.keySet().iterator().next().unwrap(), 3);
    assert_eq!(*all.get(&3).unwrap(), 9);
}

#[test]
fn ReleasesTheRemovedValues() {
    let counted = Rc::new(());
    {
        let mut map = LinkedHashMap::new_long(0).unwrap();
        for i in 0..100 {
            map.put(i, counted.clone());
        }
        assert_eq!(Rc::strong_count(&counted), 101);
        map.remove(&50);
        assert_eq!(Rc::strong_count(&counted), 100);
        map.clear();
        assert_eq!(Rc::strong_count(&counted), 1);
        map.put(1, counted.clone());
    }
    assert_eq!(Rc::strong_count(&counted), 1);
}

/// As the keys `Double` of Java.
#[test]
fn NumbersAreComparedAsTheirBoxes() {
    let nan = Double::NaN;
    let mut map = LinkedHashMap::new();
    map.put(0.0, 1);
    assert!(!map.put(-0.0, 2).isPresent());
    assert!(!map.put(nan, 3).isPresent());
    assert_eq!(3, *map.put(nan, 4).get().unwrap());
    assert_eq!(map.size(), 3);
    assert_eq!(*map.get(&nan).unwrap(), 4);
}

#[test]
fn given_aMap_when_traversedByLoops_then_theOrderIsTheOneOfInsertion() {
    // Arrange
    let mut map: LinkedHashMap<i32, i32> = [(9, 1), (2, 2), (5, 3)].into_iter().collect();

    // Act
    for (key, value) in &mut map {
        *value += key;
    }
    for value in map.values_mut() {
        *value *= 10;
    }
    map.keySet_mut().iterator().next().unwrap();

    // Assert
    assert!(map.keySet().into_iter().eq(&[9, 2, 5]));
    assert!(map.values().iter().eq(&[100, 40, 80]));
    assert_eq!("{9: 100, 2: 40, 5: 80}", format!("{map:?}"));
    assert!(map.into_iter().eq([(9, 100), (2, 40), (5, 80)]));
}

/// Any capacity gives the same order.
#[test]
fn given_aCapacity_when_puttingAndClearing_then_theOrderOfInsertion() {
    let mut map = LinkedHashMap::new_long(100).unwrap();
    map.clear();
    assert!(map.isEmpty());
    for i in (0..200).rev() {
        map.put(i, i);
    }
    assert!(map.keySet().into_iter().copied().eq((0..200).rev()));
}

#[test]
fn given_anEntryAsMapEntry_when_changing_then_theMapHasTheValue() {
    fn change(entry: &mut dyn Map_Entry<String, i32>) {
        assert_eq!("a", *entry.getKey());
        assert_eq!(1, entry.setValue(2));
        *entry.getValue_mut() += 1;
        assert_eq!(3, *entry.getValue());
    }
    let mut map = LinkedHashMap::new();
    map.put(String::from("a"), 1);
    change(map.entrySet_mut().iterator().next().unwrap());
    assert_eq!(3, *map.get("a").unwrap());
    *map.get_mut("a").unwrap() = 4;
    assert_eq!(4, *map.get("a").unwrap());
    assert!(map.get_mut("b").is_none());
}
