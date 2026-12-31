use std::cell::Cell;
use std::rc::Rc;

use vitral_base::java::lang::{Object, String};
use vitral_base::java::util::Optional;

#[test]
fn EmptyHasNoValue() {
    let empty: Optional<i32> = Optional::empty();
    assert!(!empty.isPresent());
    assert!(empty.isEmpty());
    assert!(empty.get().is_err());
    assert!(empty.orElseThrow().is_err());
    assert_eq!(empty.clone().orElse(7), 7);
    assert_eq!(empty.clone().orElseGet(|| 8), 8);
    assert_eq!(empty.hashCode(), 0);
    assert!(!Optional::<i32>::default().isPresent());
}

#[test]
fn PresentValue() {
    let mut optional = Optional::of(3);
    assert!(optional.isPresent());
    assert_eq!(*optional.get().unwrap(), 3);
    assert_eq!(optional.clone().orElse(7), 3);
    assert_eq!(optional.clone().orElseGet(|| unreachable!()), 3);
    assert_eq!(optional.hashCode(), 3);
    *optional.get_mut().unwrap() = 5;
    assert_eq!(*optional.orElseThrow().unwrap(), 5);
}

#[test]
fn OfNullableCopiesTheValue() {
    let mut number = 2.5;
    let optional = Optional::ofNullable(Some(number));
    number += 1.0;
    assert_eq!(*optional.get().unwrap(), 2.5);
    assert_eq!(number, 3.5);
    assert!(Optional::<f64>::ofNullable(None).isEmpty());
}

#[test]
fn FunctionsAreCalledOnlyWhenThereIsAValue() {
    let optional = Optional::of(4);
    let empty: Optional<i32> = Optional::empty();
    let mut calls = 0;
    optional.ifPresent(|value| calls += value);
    empty.ifPresent(|value| calls += value);
    assert_eq!(calls, 4);
    let text: Optional<String> = optional.map(|value| String::valueOf(*value));
    assert_eq!(*text.get().unwrap(), "4");
    let doubled: Optional<i32> = empty.map(|value| 2 * value);
    assert!(doubled.isEmpty());
    assert!(optional.clone().filter(|value| *value > 3).isPresent());
    assert!(optional.filter(|value| *value > 4).isEmpty());
    assert!(empty.filter(|_| true).isEmpty());
}

#[test]
fn EqualsComparesTheValues() {
    let of = |text: &str| Optional::of(String::from(text));
    assert!(of("a").equals(&of("a")));
    assert!(!of("a").equals(&of("b")));
    assert!(!of("a").equals(&Optional::empty()));
    assert!(Optional::<String>::empty().equals(&Optional::default()));
    assert_eq!(of("a").hashCode(), 97);
}

/// `of` takes a value that can not be null.
#[test]
fn NullPointersAreNotValues() {
    let number = 3;
    let null: Option<&i32> = None;
    assert!(Optional::ofNullable(null).isEmpty());
    let optional = Optional::of(1);
    let mapped: Optional<&i32> = optional.map(|_| null);
    assert!(mapped.isEmpty());
    let mapped: Optional<&i32> = optional.map(|_| Some(&number));
    assert!(std::ptr::eq(*mapped.get().unwrap(), &number));
}

#[test]
fn IfPresentOrElseCallsOneOfThem() {
    let result = Cell::new(0);
    Optional::of(4).ifPresentOrElse(|value| result.set(*value), || result.set(-1));
    assert_eq!(result.get(), 4);
    Optional::<i32>::empty().ifPresentOrElse(|value| result.set(*value), || result.set(-1));
    assert_eq!(result.get(), -1);
}

/// The objects that are alive are the references of `counted`, apart from it.
#[test]
fn CopiesAndReleasesTheValue() {
    let counted = Rc::new(3);
    {
        let mut optional = Optional::of(counted.clone());
        assert_eq!(Rc::strong_count(&counted), 2);
        let mut copy = optional.clone();
        assert_eq!(Rc::strong_count(&counted), 3);
        optional = Optional::empty();
        assert!(optional.isEmpty());
        assert_eq!(Rc::strong_count(&counted), 2);
        optional.clone_from(&copy);
        assert_eq!(**optional.get().unwrap(), 3);
        copy = Optional::of(Rc::new(4));
        optional.clone_from(&copy);
        assert_eq!(**optional.get().unwrap(), 4);
        assert_eq!(Rc::strong_count(&counted), 1);
    }
    assert_eq!(Rc::strong_count(&counted), 1);
}

#[test]
fn ConvertsToTheOptionOfRustAndBack() {
    assert_eq!(5, *Optional::from(Some(5)).get().unwrap());
    assert!(Optional::<i32>::from(None).isEmpty());
    assert_eq!(Some(5), Option::from(Optional::of(5)));
    assert_eq!(None, Option::<i32>::from(Optional::empty()));
}
