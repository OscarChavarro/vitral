use vitral_base::java::lang::String;
use vitral_base::java::util::{ArrayList, TreeMap};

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
