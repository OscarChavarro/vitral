use vitral_base::java::lang::{IllegalStateException, Object, String, ThrowableType};
use vitral_base::java::util::regex::{Pattern, PatternSyntaxException};
use vitral_base::java::util::{
    _LinkedHashTable, _NaturalOrderComparator, ArrayList, Collection, Comparator, HashMap, HashSet, Iterator,
    LinkedHashMap, LinkedHashSet, List, Map, Objects, Set, Stack, TreeMap, TreeSet,
};

// The expected values are the ones that JDK 17 gives

// HashSetTest

#[test]
fn given_numbers_when_iterating_then_theOrderIsTheOneOfJava() {
    // Arrange
    let expected = [
        289, 34, 323, 68, 102, 136, 170, 204, 238, 272, 17, 306, 51, 340, 85, 119, 153, 187, 221, 255,
    ];
    let mut set = HashSet::new();

    // Act
    for i in (1..=20).rev() {
        assert!(set.add(i * 17));
    }

    // Assert
    let mut i = 0;
    let mut iterator = set.iterator();
    while iterator.hasNext() {
        assert_eq!(expected[i], *iterator.next().unwrap());
        i += 1;
    }
    assert!(iterator.next().is_err());
    assert_eq!(20, i);
    assert!(set.iter().eq(&expected));
    assert_eq!(3570, set.hashCode());
    assert!(!set.add(17));
    assert!(set.remove(&17));
    assert!(!set.remove(&17));
    assert!(!set.contains(&17));
}

#[test]
fn given_anotherCollection_when_copying_then_theyAreEqual() {
    // Arrange
    let names: ArrayList<String> = ["a", "b", "a"].into_iter().map(String::from).collect();

    // Act
    let mut set = HashSet::new_Collection(&names);
    let mut other = set.clone();

    // Assert
    assert_eq!(2, set.size());
    assert!(set.containsAll(&names));
    assert!(set.equals(&other));
    assert!(!set.addAll(&names));
    other.clear();
    assert!(!set.equals(&other));
    assert!(HashSet::<i32>::new_long(-1).is_err());
}

#[test]
fn given_anIterator_when_itRemoves_then_theSetChanges() {
    // Arrange
    let mut set = HashSet::new();
    set.add(1);
    set.add(2);
    set.add(3);
    let mut iterator = set.iterator_mut();

    // Act / Assert
    assert!(iterator.remove().unwrap_err().isInstanceOf::<IllegalStateException>());
    iterator.next().unwrap();
    iterator.remove().unwrap();
    assert!(iterator.remove().is_err());
    assert_eq!(2, *iterator.next().unwrap());
    assert!(iterator.hasNext());
    assert_eq!(2, set.size());
}

// StackTest

#[test]
fn given_elements_when_pushingAndPopping_then_theLastOneIsFirst() {
    // Arrange
    let mut stack = Stack::new();
    stack.push(1);
    stack.push(2);
    assert_eq!(1, *stack.push(1));

    // Act / Assert
    assert_eq!(1, stack.search(&1));
    assert_eq!(2, stack.search(&2));
    assert_eq!(-1, stack.search(&9));
    assert_eq!(1, *stack.peek().unwrap());
    assert_eq!(1, stack.pop().unwrap());
    assert_eq!(2, stack.size());
    let problem = stack.get(2).unwrap_err();
    assert_eq!("Array index out of range: 2", *problem.getMessage());
    stack.clear();
    assert!(stack.empty());
    assert!(stack.pop().is_err());
    assert!(stack.peek().is_err());
}

#[test]
fn given_aStack_when_iterating_then_theTopIsTheLastOne() {
    let mut stack: Stack<i32> = (1..4).collect();
    *stack.peek_mut().unwrap() = 9;
    *stack.get_mut(0).unwrap() = 7;

    let mut iterator = stack.iterator();

    assert_eq!(7, *iterator.next().unwrap());
    assert!(stack.iter().eq(&[7, 2, 9]));
}

// CollectionInterfacesTest

fn fillList(list: &mut dyn List<i32>) {
    list.add(3);
    list.add(4);
    assert_eq!(3, list.set(0, 5).unwrap());
    assert_eq!(5, *list.get(0).unwrap());
    assert_eq!(4, list.remove(1).unwrap());
    assert_eq!(1, list.size());
    assert!(list.contains(&5));
    assert!(list.get(1).is_err());
    assert!(list.get_mut(-1).is_err());
    *list.get_mut(0).unwrap() += 1;
    let collection: &dyn Collection<i32> = list;
    assert!(!collection.isEmpty());
    assert_eq!([6], collection.toArray()._asSlice());
    list.clear();
    assert!(list.isEmpty());
}

#[test]
fn given_theLists_when_usedAsAList_then_theyBehaveTheSame() {
    let mut list = ArrayList::new();
    let mut stack = Stack::new();
    fillList(&mut list);
    fillList(&mut stack);
}

fn fillSet(set: &mut dyn Set<i32>) {
    assert!(set.add(2));
    assert!(!set.add(2));
    assert!(set.add(1));
    assert!(set.remove(&2));
    let collection: &dyn Collection<i32> = set;
    assert!(!collection.isEmpty());
    assert!(collection.contains(&1));
    assert!(!collection.contains(&2));
    assert_eq!([1], collection.toArray()._asSlice());
    set.clear();
    assert_eq!(0, set.size());
}

#[test]
fn given_theSets_when_usedAsASet_then_theyBehaveTheSame() {
    fillSet(&mut HashSet::new());
    fillSet(&mut LinkedHashSet::new());
    fillSet(&mut TreeSet::new());
}

fn fillMap(map: &mut dyn Map<String, i32>) {
    let key = String::from("a");
    assert!(map.put(key.clone(), 1).isEmpty());
    assert_eq!(1, *map.put(key.clone(), 2).get().unwrap());
    assert_eq!(2, *map.get(&key).unwrap());
    *map.get_mut(&key).unwrap() += 1;
    assert!(map.containsKey(&key));
    assert_eq!(1, map.size());
    assert_eq!(3, *map.remove(&key).get().unwrap());
    assert!(map.get_mut(&key).is_none());
    assert!(map.isEmpty());
    map.put(key, 4);
    map.clear();
    assert!(map.isEmpty());
}

#[test]
fn given_theMaps_when_usedAsAMap_then_theyBehaveTheSame() {
    fillMap(&mut HashMap::new());
    fillMap(&mut LinkedHashMap::new());
    fillMap(&mut TreeMap::new());
}

/// It has a size, so that two objects have different addresses.
struct Unequal(#[expect(dead_code, reason = "only its address matters")] i32);

impl Object for Unequal {}

#[test]
fn given_aTypeWithoutEquals_when_comparing_then_onlyTheSameObjectIsEqual() {
    let a = Unequal(1);
    let b = Unequal(1);
    assert!(Objects::equals(&a, &a));
    assert!(!Objects::equals(&a, &b));
}

/// The traits of Rust: `Default`, `Debug`, `FromIterator` and the copy of an iterator.
#[test]
fn given_theCollections_when_usedAsTheOnesOfRust_then_theirElements() {
    // Arrange: the order of the sets with a hash is the one of Java
    let hashSet: HashSet<i32> = [35, 2, 18, 2].into_iter().collect();
    let linkedSet: LinkedHashSet<i32> = [35, 2, 18, 2].into_iter().collect();
    let treeSet: TreeSet<i32> = [35, 2, 18, 2].into_iter().collect();
    let stack: Stack<i32> = [35, 2, 18].into_iter().collect();
    let pairs = [(35, 'a'), (2, 'b'), (18, 'c')];
    let hashMap: HashMap<i32, char> = pairs.into_iter().collect();
    let linkedMap: LinkedHashMap<i32, char> = pairs.into_iter().collect();
    let treeMap: TreeMap<i32, char> = pairs.into_iter().collect();

    // Act / Assert
    assert_eq!("{2, 18, 35}", format!("{hashSet:?}"));
    assert_eq!("{35, 2, 18}", format!("{linkedSet:?}"));
    assert_eq!("{2, 18, 35}", format!("{treeSet:?}"));
    assert_eq!("[35, 2, 18]", format!("{stack:?}"));
    assert_eq!("{2: 'b', 18: 'c', 35: 'a'}", format!("{hashMap:?}"));
    assert_eq!("{2: 'b', 18: 'c', 35: 'a'}", format!("{treeMap:?}"));

    let mut hashPairs = hashMap.iter();
    let mut linkedPairs = linkedMap.iter();
    let mut treePairs = treeMap.iter();
    assert_eq!(Some((&2, &'b')), hashPairs.next());
    assert_eq!(Some((&35, &'a')), linkedPairs.next());
    assert_eq!(Some((&2, &'b')), treePairs.next());
    // The copies go on from the same place
    assert!(hashPairs.clone().eq([(&18, &'c'), (&35, &'a')]));
    assert!(linkedPairs.clone().eq([(&2, &'b'), (&18, &'c')]));
    assert!(treePairs.clone().eq([(&18, &'c'), (&35, &'a')]));
    assert_eq!((2, 2, 2), (hashPairs.len(), linkedPairs.len(), treePairs.len()));

    assert_eq!([35, 2, 18], stack.toArray()._asSlice());
    let mut sum = 0;
    for element in &stack {
        sum += element;
    }
    assert_eq!(55, sum);
    assert!(stack.into_iter().eq([35, 2, 18]));
    assert!(hashSet.into_iter().eq([2, 18, 35]));

    assert!(HashSet::<i32>::default().isEmpty());
    assert!(LinkedHashSet::<i32>::default().isEmpty());
    assert!(TreeSet::<i32>::default().isEmpty());
    assert!(Stack::<i32>::default().isEmpty());
    assert!(HashMap::<i32, i32>::default().isEmpty());
    assert!(LinkedHashMap::<i32, i32>::default().isEmpty());
    assert!(TreeMap::<i32, i32>::default().isEmpty());
    assert_eq!(0, _LinkedHashTable::<i32, i32>::default().size());
}

#[test]
fn given_aCopyOfTheNaturalOrder_when_sorting_then_theSameOrder() {
    let order = _NaturalOrderComparator::new();
    let mut list: ArrayList<i32> = [3, 1, 2].into_iter().collect();
    list.sort(order.clone());
    assert_eq!([1, 2, 3], list._asSlice());
    assert_eq!(-1, order.compare(&1, &5));
}

// TimSortTest

#[test]
fn given_aComparatorThatIsNotConsistent_when_sorting_then_theOrderIsTheOneOfJava() {
    // Arrange
    let expected = [
        0, 47, 20, 53, 26, 37, 10, 6, 33, 60, 3, 30, 57, 43, 16, 12, 39, 9, 36, 63, 49, 22, 56, 29, 2, 59, 50, 32, 5,
        46, 23, 40, 19, 21, 48, 15, 42, 41, 14, 44, 17, 55, 28, 1, 58, 31, 4, 62, 35, 8, 38, 11, 52, 25, 24, 18, 51,
        61, 34, 7, 45, 27, 54, 13,
    ];
    let mut list: ArrayList<i32> = (0..64).map(|i| (i * 37) % 64).collect();

    // Act
    list.sort(|p: &i32, q: &i32| if (p * 7 + q * 13) % 3 == 0 { -1 } else { 1 });

    // Assert
    assert_eq!(expected, list._asSlice());
}

#[test]
fn given_aPredicateAndAComparator_when_sorting_then_bothAreStableAndEqual() {
    // Arrange: the tens are the order, and the units tell apart equal elements
    let mut byPredicate: ArrayList<i32> = (0..500).map(|i| (i * 7919 % 13) * 1000 + i).collect();
    let mut byComparator = byPredicate.clone();

    // Act
    byPredicate.sort(|a: &i32, b: &i32| a / 1000 < b / 1000);
    byComparator.sort(|a: &i32, b: &i32| a / 1000 - b / 1000);

    // Assert
    assert!(byPredicate.equals(&byComparator));
    for i in 1..500 {
        assert!(byPredicate[i - 1] < byPredicate[i]);
    }
}

#[test]
fn given_anIndex_when_getMessage_then_aMarkBelowTheExpression() {
    let messageOf = |index| {
        PatternSyntaxException::new_String_int("d", "re", index)
            .getMessage()
            .to_string()
    };
    assert_eq!("d\nre", messageOf(-1));
    assert_eq!("d near index 1\nre\n ^", messageOf(1));
    assert_eq!("d near index 2\nre", messageOf(2));
    assert!(Pattern::compile("a(b").is_err());
}
