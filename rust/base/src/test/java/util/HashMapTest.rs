use vitral_base::java::lang::{Object, String, ThrowableType};
use vitral_base::java::util::{ArrayList, HashMap, HashSet, Random};

// Contract tests for `HashMap`, the emulation of `java.util.HashMap`, with the
// `String` keys used by the readers: insertion, replacement, removal, growth and
// copies.

fn keyFor(i: i32) -> String {
    String::from("key") + String::valueOf(i)
}

/// Text of 8 characters from "Aa" and "BB", which have the same hash: all the
/// texts of this function have it too.
fn collidingKeyFor(i: i32) -> String {
    let mut key = String::new();
    for bit in (0..4).rev() {
        key += if ((i >> bit) & 1) == 0 { "Aa" } else { "BB" };
    }
    key
}

/// Key whose equal values can have different bytes.
#[derive(Clone)]
struct ToleratedKey {
    id: i32,
    note: i32,
}

impl Object for ToleratedKey {
    fn equals(&self, other: &Self) -> bool {
        self.id == other.id
    }

    fn hashCode(&self) -> i32 {
        self.id
    }
}

fn expectElements<T: PartialEq + std::fmt::Debug>(expected: &[T], list: ArrayList<T>) {
    assert_eq!(expected, list._asSlice());
}

#[test]
fn StringKeysAreComparedWithEquals() {
    // Arrange
    let mut map = HashMap::new();
    let key = String::from("key");

    // Act
    map.put(key, 7);

    // Assert
    assert!(map.containsKey(&String::from("key")));
    assert_eq!(7, *map.get(&String::from("key")).unwrap());
}

#[test]
fn NewMapIsEmpty() {
    // Arrange
    let map: HashMap<String, i32> = HashMap::new();

    // Act / Assert
    assert_eq!(0, map.size());
    assert!(map.isEmpty());
    assert!(map.get("none").is_none());
    assert!(!map.containsKey("none"));
}

#[test]
fn PutGetReplaceAndRemove() {
    // Arrange
    let mut map = HashMap::new();

    // Act / Assert
    assert!(map.put(String::from("one"), 1).isEmpty());
    assert!(map.put(String::from("two"), 2).isEmpty());
    assert_eq!(2, map.size());
    assert_eq!(1, *map.get("one").unwrap());

    // Act
    let previousValue3 = map.put(String::from("one"), 11);

    // Assert
    assert_eq!(1, *previousValue3.get().unwrap());
    assert_eq!(2, map.size());
    assert_eq!(11, *map.get("one").unwrap());

    // Act
    let removed1 = map.remove("one");
    let removed2 = map.remove("one");

    // Assert
    assert_eq!(11, *removed1.get().unwrap());
    assert!(removed2.isEmpty());
    assert_eq!(1, map.size());
    assert!(map.get("one").is_none());
    assert_eq!(2, *map.get("two").unwrap());
}

#[test]
fn GetGivesAWritableValue() {
    // Arrange
    let mut map = HashMap::new();
    map.put(String::from("counter"), 0);

    // Act
    *map.get_mut("counter").unwrap() = 5;

    // Assert
    assert_eq!(5, *map.get("counter").unwrap());
}

#[test]
fn EqualTextFromDistinctStringsFindsTheSameEntry() {
    // Arrange
    let mut map = HashMap::new();
    let mut buffer = *b"vertex\0\0";

    // Act
    map.put(String::from(&buffer[..]), 3);
    buffer[0] = b'V'; // The map keeps its own copy of the key

    // Assert
    assert!(map.get(&String::from(&buffer[..])).is_none());
    assert_eq!(3, *map.get("vertex").unwrap());
}

#[test]
fn ManyKeysSurviveRehashing() {
    // Arrange
    let mut map = HashMap::new();

    // Act / Assert
    for i in 0..5000 {
        assert!(!map.put(keyFor(i), i).isPresent());
    }

    // Assert
    assert_eq!(5000, map.size());
    for i in 0..5000 {
        assert_eq!(Some(&i), map.get(&keyFor(i)));
    }

    // Act / Assert
    for i in (0..5000).step_by(2) {
        assert!(map.remove(&keyFor(i)).isPresent());
    }

    // Assert
    assert_eq!(2500, map.size());
    assert!(!map.containsKey(&keyFor(10)));
    assert!(map.containsKey(&keyFor(11)));
}

#[test]
fn ClearKeepsTheMapUsable() {
    // Arrange
    let mut map = HashMap::new();
    map.put(String::from("a"), 1);

    // Act
    map.clear();

    // Assert
    assert!(map.isEmpty());
    assert!(map.get("a").is_none());

    // Act
    let previousValue = map.put(String::from("b"), 2);

    // Assert
    assert!(previousValue.isEmpty());
    assert_eq!(2, *map.get("b").unwrap());
}

#[test]
fn CopiesAreIndependent() {
    // Arrange
    let mut original = HashMap::new();
    for i in 0..100 {
        original.put(keyFor(i), i);
    }
    let mut copy = original.clone();
    let mut assigned = HashMap::new();
    assigned.put(String::from("other"), -1);
    assigned.clone_from(&original);
    *copy.get_mut(&keyFor(1)).unwrap() = 1000;

    // Act
    assigned.remove(&keyFor(2));

    // Assert
    assert_eq!(1, *original.get(&keyFor(1)).unwrap());
    assert_eq!(1000, *copy.get(&keyFor(1)).unwrap());
    assert!(original.containsKey(&keyFor(2)));
    assert!(!assigned.containsKey("other"));
    assert_eq!(100, copy.size());
    assert_eq!(99, assigned.size());
}

#[test]
fn TryGetAndGetOrDefault() {
    // Arrange
    let mut map = HashMap::new();

    // Act
    map.put(String::from("present"), 9);

    // Assert
    assert!(map.containsKey("present"));
    assert_eq!(9, *map.get("present").unwrap());
    assert!(!map.containsKey("absent"));
    assert!(map.get("absent").is_none());
    assert_eq!(9, *map.getOrDefault("present", &-1));
    assert_eq!(-1, *map.getOrDefault("absent", &-1));
}

#[test]
fn PointerValuesAreNotOwnedByTheMap() {
    // Arrange
    let first = 1;
    let second = 2;
    let mut map = HashMap::new();

    // Act
    map.put(String::from("first"), &first);
    map.put(String::from("second"), &second);

    // Assert
    assert!(std::ptr::eq(&first, *map.get("first").unwrap()));

    // Act
    map.clear(); // Clearing does not touch the pointed objects

    // Assert
    assert_eq!(1, first);
    assert_eq!(2, second);
}

/// A shared pointer is an identity key, as an object reference is in Java.
#[test]
fn PointerKeysCompareByAddress() {
    // Arrange
    let storedName = std::rc::Rc::new(String::from("name"));
    let sameText = std::rc::Rc::new(String::from("name"));
    let mut map = HashMap::new();

    // Act
    map.put(storedName.clone(), 1);

    // Assert
    assert!(map.get(&storedName).is_some());
    assert!(map.get(&sameText).is_none());
}

#[test]
fn KeysAreFoundByTheirHashCodeAndEqualsNotByTheirBytes() {
    // Arrange
    let mut map = HashMap::new();

    // Act
    map.put(ToleratedKey { id: 7, note: 1 }, 10);
    map.put(ToleratedKey { id: 7, note: 2 }, 20);

    // Assert
    assert_eq!(1, map.size());
    assert_eq!(20, *map.get(&ToleratedKey { id: 7, note: 3 }).unwrap());
    // As in Java, `put` keeps the first key
    assert_eq!(1, map.keySet()[0].note);
}

// The expected orders of the following tests come from a JVM (JDK 17)

#[test]
fn IterationOrderIsTheOneOfTheJavaTable() {
    // Arrange
    let keys = [100, 17, 33, 1, -5, 65536, 16, 49];
    let mut map = HashMap::new();

    // Act
    for (i, key) in keys.into_iter().enumerate() {
        map.put(key, i as i32);
    }

    // Assert
    expectElements(&[16, 17, 33, 1, 65536, 49, 100, -5], map.keySet());
    expectElements(&[6, 1, 2, 3, 5, 7, 0, 4], map.values());

    // Act
    map.remove(&33);
    map.put(33, 99);
    for key in 200..206 {
        map.put(key, key);
    }

    // Assert
    expectElements(
        &[1, 65536, 33, 100, -5, 200, 201, 202, 203, 204, 205, 16, 17, 49],
        map.keySet(),
    );
}

#[test]
fn LongKeysHaveTheHashOfJava() {
    // Arrange
    let keys: [i64; 6] = [(1 << 32) | 2, (2 << 32) | 1, 3, -1, -2, 1 << 40];
    let mut map = HashMap::new();

    // Act
    for key in keys {
        map.put(key, 0);
    }

    // Assert
    expectElements(&[-1, 1 << 40, -2, (1 << 32) | 2, (2 << 32) | 1, 3], map.keySet());
}

#[test]
fn CollidingKeysMakeATreeAndGoBackToAList() {
    // Arrange
    let mut map = HashMap::new_long(64).unwrap();

    // Act
    for i in 0..12 {
        map.put(collidingKeyFor(i), i);
    }

    // Assert
    expectElements(&[3, 0, 1, 2, 4, 5, 6, 7, 8, 9, 10, 11], map.values());

    // Act
    for i in (0..12).step_by(5) {
        assert!(map.remove(&collidingKeyFor(i)).isPresent());
    }

    // Assert
    expectElements(&[7, 3, 1, 2, 4, 6, 8, 9, 11], map.values());

    // Act
    for i in [1, 2, 3, 4, 6] {
        assert!(map.remove(&collidingKeyFor(i)).isPresent());
    }

    // Assert
    expectElements(&[7, 8, 9, 11], map.values());
    assert_eq!(9, *map.get(&collidingKeyFor(9)).unwrap());
    assert!(!map.containsKey(&collidingKeyFor(3)));
}

#[test]
fn NegativeCapacityThrows() {
    let problem = HashMap::<i32, i32>::new_long(-1).unwrap_err();

    assert_eq!("Illegal initial capacity: -1", *problem.getMessage());
}

/// A key without order: its place in a tree does not tell where it is.
struct Unordered(i32);

impl Object for Unordered {
    fn equals(&self, other: &Self) -> bool {
        self.0 == other.0
    }

    fn hashCode(&self) -> i32 {
        self.0 % 2
    }
}

#[test]
fn given_keysWithoutOrderInATree_when_someAreRemoved_then_theOthersAreFound() {
    // Arrange
    let mut map: HashMap<Unordered, i32> = (0..200).map(|i| (Unordered(i), i)).collect();

    // Act
    for i in (0..200).step_by(3) {
        assert_eq!(i, map.remove(&Unordered(i)).orElse(-1));
    }

    // Assert
    assert_eq!(133, map.size());
    for i in 0..200 {
        assert_eq!(i % 3 != 0, map.containsKey(&Unordered(i)));
    }
    assert_eq!(133, map.iter().count());
}

#[test]
fn given_aMap_when_traversedByALoop_then_theOrderIsTheOneOfKeySet() {
    // Arrange
    let mut map: HashMap<i32, i32> = (0..40).map(|i| (i * 17, i)).collect();
    let keys = map.keySet();

    // Act
    for (_, value) in &mut map {
        *value += 1;
    }

    // Assert
    assert_eq!(40, map.iter().len());
    for ((key, value), expected) in map.iter().zip(&keys) {
        assert_eq!(expected, key);
        assert_eq!(key / 17 + 1, *value);
    }
    let pairs: Vec<(i32, i32)> = map.into_iter().collect();
    assert!(pairs.iter().map(|(key, _)| key).eq(&keys));
}

/// The place of a removed entry is used by the next one, and nothing is lost.
#[test]
fn given_entriesRemovedAndAdded_when_dropped_then_theirValuesAreReleasedOnce() {
    let value = std::rc::Rc::new(());
    let mut map = HashMap::new();
    for i in 0..100 {
        map.put(i % 30, value.clone());
        map.remove(&(i % 7));
    }

    assert_eq!(map.size() as usize + 1, std::rc::Rc::strong_count(&value));
    map.clear();
    assert_eq!(1, std::rc::Rc::strong_count(&value));
}

#[test]
fn given_aSetWithCollisions_when_itsIteratorRemoves_then_noElementIsSkipped() {
    // Twelve texts with the same hash, in a tree
    let mut set: HashSet<String> = HashSet::new();
    for i in 0..12 {
        let parts = [8, 4, 2, 1].map(|bit| if i & bit != 0 { "BB" } else { "Aa" });
        set.add(String::from(parts.concat()));
    }
    assert_eq!(12, set.size());

    let mut visited = 0;
    let mut iterator = set.iterator_mut();
    while iterator.hasNext() {
        iterator.next().unwrap();
        iterator.remove().unwrap();
        visited += 1;
    }

    assert_eq!(12, visited);
    assert!(set.isEmpty());
    assert!(set.add(String::from("AaAaAaAa")));
    assert!(set.contains("AaAaAaAa"));
}

/// Key of one of five hashes, all of them in the first bucket of a table of up to 1024.
#[derive(Clone)]
struct FiveHashesKey {
    id: i32,
}

impl Object for FiveHashesKey {
    fn equals(&self, other: &Self) -> bool {
        self.id == other.id
    }

    fn hashCode(&self) -> i32 {
        self.id % 5 * 1024
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(self.id - other.id)
    }
}

/// The hash is the one that JDK 17 gives with the same operations on keys that are
/// `Comparable`: the values that they give, and the order of the entries.
#[test]
fn given_trees_when_manyEntriesArePutAndRemoved_then_theOrderIsTheOneOfJava() {
    let mut random = Random::new_long(17);
    let mut hash = 1i32;
    let mut mix = |value: i32| hash = hash.wrapping_mul(31).wrapping_add(value);
    for _ in 0..40 {
        // Arrange
        let mut map = HashMap::new();
        let mut set = HashSet::new();
        let range = 20 + random.nextInt_int(180);

        // Act
        for i in 0..500 {
            let key = FiveHashesKey {
                id: random.nextInt_int(range),
            };
            if random.nextInt_int(10) < 6 - i / 250 * 2 {
                mix(map.put(key.clone(), i).orElse(-1));
                set.add(key);
            } else {
                mix(map.remove(&key).orElse(-1));
            }
            if i % 100 == 99 {
                for (key, value) in &map {
                    mix(key.id);
                    mix(*value);
                }
                let step = 2 + random.nextInt_int(3);
                let mut count = 0;
                let mut iterator = set.iterator_mut();
                while iterator.hasNext() {
                    mix(iterator.next().unwrap().id);
                    if count % step != 0 {
                        iterator.remove().unwrap();
                    }
                    count += 1;
                }
            }
        }
        for key in &set {
            mix(key.id);
        }
    }

    // Assert
    assert_eq!(1135056206, hash);
}

/// Key with the hash that it is given.
struct KeyWithHash {
    id: i32,
    hash: i32,
}

impl Object for KeyWithHash {
    fn equals(&self, other: &Self) -> bool {
        self.id == other.id
    }

    fn hashCode(&self) -> i32 {
        self.hash
    }

    fn _compareKeys(&self, other: &Self) -> Option<i32> {
        Some(self.id - other.id)
    }
}

/// The hashes 0 and 64 are in the same bucket until the table has 128. The orders are the
/// ones of JDK 17.
#[test]
fn given_aTreeWithTwoHashes_when_theTableGrows_then_eachPartHasTheOrderOfJava() {
    let first = [4, 7, 2, 0, 9, 3, 11, 10, 6, 5, 1, 8];
    // A part with few entries is a list
    let cases: [(i32, &[i32]); 2] = [
        (4, &[100, 103, 105, 110]),
        (12, &[104, 100, 103, 102, 101, 105, 110, 109, 111, 108, 106, 107]),
    ];
    for (count, second) in cases {
        // Arrange
        let mut map = HashMap::new_long(64).unwrap();
        for i in 0..12 {
            map.put(
                KeyWithHash {
                    id: i * 7 % 12,
                    hash: 0,
                },
                i,
            );
        }
        for i in 0..count {
            let id = 100 + i * 5 % 12;
            map.put(KeyWithHash { id, hash: 64 }, i);
        }

        // Act
        for i in 0..40 {
            map.put(
                KeyWithHash {
                    id: 200 + i,
                    hash: 1 + i,
                },
                i,
            );
        }

        // Assert
        let order: Vec<i32> = map.iter().map(|(key, _)| key.id).filter(|&id| id < 200).collect();
        assert_eq!([&first, second].concat(), order);
        assert_eq!(0, *map.get(&KeyWithHash { id: 100, hash: 64 }).unwrap());
    }
}

#[test]
fn TheCopyOfAnEmptyMapIsEmpty() {
    let map: HashMap<i32, i32> = HashMap::new();
    let mut copy = map.clone();
    assert!(copy.isEmpty());
    copy.put(1, 2);
    assert!(map.isEmpty());
}
