use vitral_base::java::lang::{
    ArrayIndexOutOfBoundsException, Comparable, Double, IllegalArgumentException, ThrowableType,
};
use vitral_base::java::util::Arrays;

/// Compared only by its key.
#[derive(Clone)]
struct Numbered {
    key: i32,
    place: i32,
}

impl Numbered {
    fn new(key: i32, place: i32) -> Numbered {
        Numbered { key, place }
    }
}

impl Comparable for Numbered {
    fn compareTo(&self, other: &Self) -> i32 {
        self.key - other.key
    }
}

#[test]
fn SortChangesOnlyTheRange() {
    let mut values = [5.0, 4.0, 3.0, 2.0, 1.0];
    Arrays::sort(&mut values, 1, 4).unwrap();
    assert_eq!([5.0, 2.0, 3.0, 4.0, 1.0], values);
    Arrays::sort(&mut values, 2, 2).unwrap();
    assert_eq!(values[2], 3.0);
    let problem = Arrays::sort(&mut values, 3, 2).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
}

#[test]
fn SortOfObjectsIsStable() {
    let mut objects = [
        Numbered::new(2, 0),
        Numbered::new(1, 1),
        Numbered::new(2, 2),
        Numbered::new(1, 3),
        Numbered::new(2, 4),
    ];
    Arrays::sort(&mut objects, 0, 5).unwrap();
    assert_eq!([1, 3, 0, 2, 4], objects.map(|object| object.place));
}

#[test]
fn SortWithAComparator() {
    let mut values = [1, 3, 2, 5, 4];
    Arrays::sort_Comparator(&mut values, 0, 5, |a: &i32, b: &i32| b - a).unwrap();
    assert_eq!([5, 4, 3, 2, 1], values);
    Arrays::sort_Comparator(&mut values, 0, 5, |a: &i32, b: &i32| a < b).unwrap();
    assert_eq!([1, 2, 3, 4, 5], values);
}

#[test]
fn FillChangesOnlyTheRange() {
    let mut values = [1, 1, 1, 1];
    Arrays::fill(&mut values, 1, 3, 7).unwrap();
    assert_eq!([1, 7, 7, 1], values);
    let problem = Arrays::fill(&mut values, 2, 1, 0).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
}

#[test]
fn SortOfNumbersIsTheOneOfDoubleCompareTo() {
    let nan = Double::NaN;
    let mut values = [nan, 0.0, 2.0, -0.0, nan, -1.0, 0.0, -0.0];
    Arrays::sort(&mut values, 0, 8).unwrap();
    assert_eq!(values[0], -1.0);
    assert!(values[1].is_sign_negative() && values[2].is_sign_negative());
    assert!(!(values[3].is_sign_negative() || values[4].is_sign_negative()));
    assert_eq!(values[5], 2.0);
    assert!(values[6].is_nan() && values[7].is_nan());
}

#[test]
fn WrongRanges() {
    let mut values = [1, 2];
    let problem = Arrays::sort(&mut values, 2, 1).unwrap_err();
    assert!(problem.isInstanceOf::<IllegalArgumentException>());
    assert_eq!("fromIndex(2) > toIndex(1)", *problem.getMessage());
    let problem = Arrays::fill(&mut values, -1, 1, 0).unwrap_err();
    assert!(problem.isInstanceOf::<ArrayIndexOutOfBoundsException>());
    assert_eq!("Array index out of range: -1", *problem.getMessage());
    let problem = Arrays::sort(&mut values, 0, 3).unwrap_err();
    assert!(problem.isInstanceOf::<ArrayIndexOutOfBoundsException>());
    assert_eq!("Array index out of range: 3", *problem.getMessage());
}

#[test]
fn NullComparatorIsTheNaturalOrder() {
    let mut values = [3, 1, 2];
    Arrays::sort_null(&mut values, 0, 3).unwrap();
    assert_eq!([1, 2, 3], values);
}

#[test]
fn SortOfALongArray() {
    let count = 1000;
    let mut objects: Vec<Numbered> = (0..count).map(|i| Numbered::new((i * 7919) % 100, i)).collect();
    let mut numbers: Vec<f64> = (0..count).map(|i| f64::from((i * 7919) % count)).collect();
    Arrays::sort(&mut objects, 0, 1000).unwrap();
    Arrays::sort(&mut numbers, 0, 1000).unwrap();
    for pair in objects.windows(2) {
        assert!(pair[0].key <= pair[1].key);
        assert!(pair[0].key != pair[1].key || pair[0].place < pair[1].place);
    }
    assert!(numbers.windows(2).all(|pair| pair[0] < pair[1]));
}

/// The two halves are already one after the other.
#[test]
fn given_aSortedLongArray_when_sorting_then_itDoesNotChange() {
    let mut elements: Vec<i32> = (0..100).collect();
    Arrays::sort(&mut elements, 0, 100).unwrap();
    assert!(elements.into_iter().eq(0..100));
}
