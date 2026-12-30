use vitral_base::java::lang::String;
use vitral_base::java::util::{_EntryIndex, _RedBlackTree, ArrayList, Random, TreeMap};

#[test]
fn KeySetAndValuesFollowKeyOrder() {
    // Arrange
    let mut map = TreeMap::new();
    map.put(String::from("b"), 2);
    map.put(String::from("c"), 3);
    map.put(String::from("a"), 1);

    // Act
    let keys = ArrayList::new_Iterator(map.keySet().iterator());
    let values = map.values();

    // Assert
    assert_eq!(3, keys.size());
    assert_eq!("a", keys[0]);
    assert_eq!("c", keys[2]);
    assert_eq!(1, values[0]);
    assert_eq!(3, values[2]);
    assert_eq!(2, *map.get("b").unwrap());
}

#[test]
fn PutIfAbsentGivesThePreviousValueOrNull() {
    // Arrange
    let mut map = TreeMap::new();
    map.put(String::from("c"), 3);

    // Act / Assert: the answers of the JDK
    assert!(map.putIfAbsent(String::from("b"), 2).is_none());
    assert_eq!(2, *map.putIfAbsent(String::from("b"), 9).unwrap());
    assert_eq!(2, *map.get("b").unwrap());
    assert_eq!(3, *map.putIfAbsent(String::from("c"), 9).unwrap());
    assert_eq!(2, map.size());
}

#[test]
fn PutIfAbsentReplacesANullValue() {
    // Arrange
    let number = 7;
    let mut map: TreeMap<i32, Option<&i32>> = TreeMap::new();

    // Act / Assert: the answers of the JDK
    assert!(map.putIfAbsent_Option(1, None).is_none());
    assert!(map.containsKey(&1));
    assert!(map.putIfAbsent_Option(1, Some(&number)).is_none());
    assert!(std::ptr::eq(&number, *map.putIfAbsent_Option(1, None).unwrap()));
    assert_eq!(1, map.size());
}

#[test]
fn given_aMap_when_itsValuesChange_then_theOrderIsTheOneOfTheKeys() {
    // Arrange
    let mut map: TreeMap<i32, i32> = [(3, 30), (1, 10), (2, 20)].into_iter().collect();

    // Act
    *map.get_mut(&2).unwrap() = 21;
    for (key, value) in &mut map {
        *value += key;
    }
    let copy = map.clone();
    map.remove(&1);

    // Assert
    assert_eq!([(1, 11), (2, 23), (3, 33)], *copy.into_iter().collect::<Vec<_>>());
    assert_eq!("{2: 23, 3: 33}", format!("{map:?}"));
    assert_eq!(-1, *map.getOrDefault(&1, &-1));
    map.clear();
    assert!(map.isEmpty());
}

#[test]
fn given_decimalKeys_when_putting_then_theyHaveTheOrderOfDoubleCompareTo() {
    let mut map: TreeMap<f64, i32> = TreeMap::new();

    for (key, value) in [(0.0, 1), (-0.0, 2), (f64::NAN, 3), (1.0, 4), (f64::NAN, 5)] {
        map.put(key, value);
    }

    let values: Vec<i32> = map.iter().map(|(_, value)| *value).collect();
    assert_eq!(vec![2, 1, 4, 5], values);
    assert!(!map.containsKey(&2.0));
    map.remove(&f64::NAN);
    assert!(!map.containsKey(&f64::NAN));
    assert_eq!(3, map.size());
}

/// The black entries of the ways from an entry down, or `None` when the part of the tree
/// below it breaks a rule of the red-black trees.
fn blackHeight(
    tree: &_RedBlackTree<i32, i32>,
    entryRef: Option<_EntryIndex>,
    parentRef: Option<_EntryIndex>,
) -> Option<i32> {
    let Some(index) = entryRef else {
        return Some(0);
    };
    let node = tree.getEntry(index).getNode();
    let left = blackHeight(tree, node.getChild(true), entryRef)?;
    let right = blackHeight(tree, node.getChild(false), entryRef)?;
    let isWrongRed = node.isRed() && parentRef.is_none_or(|parentRef| tree.getEntry(parentRef).getNode().isRed());
    if left != right || node.getParent() != parentRef || isWrongRed {
        return None;
    }
    Some(if node.isRed() { left } else { left + 1 })
}

#[test]
fn given_randomOperations_when_applied_then_theTreeIsBalancedAndHasTheSameKeys() {
    // Arrange: `expected` has the value of each key
    let mut expected = [None; 150];
    let mut random = Random::new_long(42);
    let mut map: TreeMap<i32, i32> = TreeMap::new();

    for i in 1..=6000 {
        // The map grows, and then goes empty
        let key = random.nextInt_int(150);
        let isPut = random.nextInt_int(10) < (if i <= 3000 { 7 } else { 2 });

        // Act
        let previous = if isPut { map.put(key, i) } else { map.remove(&key) };

        // Assert
        let place = &mut expected[key as usize];
        assert_eq!(place.is_some(), previous.isPresent());
        if let Some(value) = *place {
            assert_eq!(value, *previous.get().unwrap());
        }
        *place = isPut.then_some(i);
        assert!(blackHeight(map._getTree(), map._getTree().getRoot(), None).is_some());
        if i % 100 == 0 {
            let pairs: Vec<(i32, i32)> = map.iter().map(|(key, value)| (*key, *value)).collect();
            let expectedPairs: Vec<(i32, i32)> = (0..).zip(expected).filter_map(|(k, v)| Some((k, v?))).collect();
            assert_eq!(expectedPairs, pairs);
            assert_eq!(pairs.len() as i64, map.size());
            assert!((0..150).all(|k| map.containsKey(&k) == expected[k as usize].is_some()));
        }
    }
}
