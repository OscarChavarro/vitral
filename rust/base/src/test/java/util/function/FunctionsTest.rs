use std::sync::Arc;

use vitral_base::java::util::concurrent::atomic::AtomicInteger;
use vitral_base::java::util::function::{BiConsumer, BooleanSupplier, Consumer, Function, Predicate, Supplier};

#[test]
fn given_functions_when_calling_then_theirResults() {
    // Arrange
    let length = Function::new(|text: &str| text.len());
    let isEven = Predicate::new(|value: i32| value % 2 == 0);
    let answer = Supplier::new(|| 42);
    let isReady = BooleanSupplier::new(|| true);

    // Act / Assert
    assert_eq!(3, length.apply("abc"));
    assert!(isEven.test(4));
    assert!(!isEven.test(5));
    assert_eq!(42, answer.get());
    assert!(isReady.getAsBoolean());
}

/// As two references of Java to one function.
#[test]
fn given_copiesOfAFunction_when_calling_then_theyShareItsState() {
    // Arrange
    let total = Arc::new(AtomicInteger::new());
    let adding = |total: &Arc<AtomicInteger>| {
        let total = Arc::clone(total);
        move |value: i32| total.addAndGet(value)
    };
    let add = adding(&total);
    let consumer = Consumer::new(move |value: i32| {
        add(value);
    });
    let add = adding(&total);
    let biConsumer = BiConsumer::new(move |first: i32, second: i32| {
        add(first * second);
    });
    let function = Function::new(adding(&total));
    let add = adding(&total);
    let supplier = Supplier::new(move || add(1));
    let add = adding(&total);
    let booleanSupplier = BooleanSupplier::new(move || add(1) > 100);
    let add = adding(&total);
    let predicate = Predicate::new(move |value: i32| add(value) > 100);

    // Act / Assert
    consumer.accept(1);
    consumer.clone().accept(2);
    assert_eq!(3, total.get());
    biConsumer.accept(2, 5);
    biConsumer.clone().accept(3, 5);
    assert_eq!(28, total.get());
    assert_eq!(30, function.apply(2));
    assert_eq!(32, function.clone().apply(2));
    assert_eq!(33, supplier.get());
    assert_eq!(34, supplier.clone().get());
    assert!(!booleanSupplier.getAsBoolean());
    assert!(!booleanSupplier.clone().getAsBoolean());
    assert!(!predicate.test(64));
    assert!(predicate.clone().test(1));
}
