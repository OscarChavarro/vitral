use std::cell::Cell;

use vitral_base::java::lang::{IllegalArgumentException, ThrowableType};
use vitral_base::java::util::{ArrayList, Arrays, Random};

// The expected values are the ones that JDK 17 gives for the same arrays and
// comparators, which `java.util.Random` makes equal in both

/// The orders of the test. From the third one on they are not consistent, so that the
/// result depends on which comparisons the sort makes.
fn compare(order: i32, p: i32, q: i32) -> i32 {
    match order {
        0 => p - q,
        1 => p / 10 - q / 10,
        2 if (p * 7 + q * 13) % 23 == 0 => -1,
        2 => p / 3 - q / 3,
        3 => (p * 31 + q * 17) % 7 - 3,
        _ if (p * 79 + q * 47) % 5 == 0 => q - p,
        _ => p - q,
    }
}

/// Arrays that make different merges.
fn elementOf(shape: i32, i: i32, count: i32, random: &mut Random) -> i32 {
    let half = count / 2;
    match shape {
        0 => random.nextInt_int(1000),
        // Runs that take turns by groups
        1 => i / (1 + count / 7) * 3 + i % (1 + count / 7) * 5,
        // Two runs with equal elements
        2 => (if i < half { i } else { i - half }) * 2,
        // Almost in descending order
        3 => count - i + random.nextInt_int(20),
        // One run after the other one, but for some elements
        4 if i < half => 1000 + i,
        4 => i / 2 + if i % 37 == 0 { 900 } else { 0 },
        // The first element of one is in the end of the other
        _ if i == 0 => 5000,
        _ => (i + half) % count,
    }
}

/// Of many arrays with one order: a hash of the results, and how many of them the sort
/// rejects.
fn sortAll(order: i32) -> (i32, i32) {
    let mut random = Random::new_long(i64::from(order));
    let mut hash = 1i32;
    let mut rejected = 0;
    for round in 0..480 {
        let count = 20 + random.nextInt_int(if round % 10 == 0 { 1500 } else { 250 });
        let mut elements: Vec<i32> = (0..count)
            .map(|i| elementOf(round % 6, i, count, &mut random))
            .collect();
        let before = elements.clone();
        let result = Arrays::sort_Comparator(&mut elements, 0, i64::from(count), |p: &i32, q: &i32| {
            compare(order, *p, *q)
        });
        if let Err(problem) = result {
            assert!(problem.isInstanceOf::<IllegalArgumentException>());
            assert_eq!(
                "Comparison method violates its general contract!",
                problem.getMessage().to_string()
            );
            assert_eq!(before, elements);
            rejected += 1;
            continue;
        }
        for element in elements {
            hash = hash.wrapping_mul(31).wrapping_add(element);
        }
    }
    (hash, rejected)
}

#[test]
fn given_manyArrays_when_sorting_then_theOrdersOfJava() {
    let expected = [
        (-1042687855, 0),
        (1141472866, 0),
        (-756476656, 57),
        (1634344331, 80),
        (-1835900477, 137),
    ];
    for (order, expected) in (0..).zip(expected) {
        assert_eq!(expected, sortAll(order), "{order}");
    }
}

/// The elements of an array that is not sorted by an error are as before.
#[test]
fn given_aComparatorThatMakesTheMergeImpossible_when_sortingAList_then_panics() {
    let mut list: ArrayList<i32> = (0..200).map(|i| (i * 37) % 101).collect();
    let copy = list.clone();
    let result = std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
        list.sort(|p: &i32, q: &i32| (p * 31 + q * 17) % 7 - 3);
    }));
    let message = result.unwrap_err();
    assert!(
        message
            .downcast_ref::<String>()
            .unwrap()
            .contains("Comparison method violates its general contract!")
    );
    assert_eq!(copy._asSlice(), list._asSlice());
}

#[test]
fn given_arraysOfZeroAndOneElements_when_sorting_then_noComparison() {
    for count in [0, 1] {
        let mut elements = vec![7; count];
        let never = |_: &i32, _: &i32| -> i32 { panic!("it does not compare") };
        Arrays::sort_Comparator(&mut elements, 0, count as i64, never).unwrap();
        assert_eq!(vec![7; count], elements);
    }
}

/// Runs that are longer than the ones before, so that the merges have to choose. The
/// first number is a hash of the arguments of all the comparisons, in their order.
#[test]
fn given_runsOfDifferentLengths_when_sorting_then_theComparisonsOfJava() {
    // Arrange
    let mut elements: Vec<i32> = [80, 50, 200, 40, 150]
        .into_iter()
        .flat_map(|length| (0..length).map(move |i| i * 1000 / length + length))
        .collect();
    let comparisons = Cell::new(1i64);

    // Act
    let count = elements.len() as i64;
    Arrays::sort_Comparator(&mut elements, 0, count, |p: &i32, q: &i32| {
        comparisons.set(comparisons.get().wrapping_mul(31).wrapping_add(i64::from(p * 1000 + q)));
        p / 20 - q / 20
    })
    .unwrap();

    // Assert
    assert_eq!(-415126456372777096, comparisons.get());
    let hash = elements
        .iter()
        .fold(1i32, |hash, &element| hash.wrapping_mul(31).wrapping_add(element));
    assert_eq!(662016693, hash);
}
