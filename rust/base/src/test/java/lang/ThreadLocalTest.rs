use std::rc::Rc;
use std::sync::Arc;

use vitral_base::java::lang::{Thread, ThreadLocal};
use vitral_base::java::util::concurrent::atomic::AtomicInteger;
use vitral_base::java::util::function::Supplier;

#[test]
fn given_twoThreads_when_setting_then_eachOneHasItsValue() {
    // Arrange
    let variable = Arc::new(ThreadLocal::new_Supplier(Supplier::new(|| 5)));
    let first = Arc::new(AtomicInteger::new());
    let last = Arc::new(AtomicInteger::new());
    let mut thread = Thread::new({
        let (variable, first, last) = (Arc::clone(&variable), Arc::clone(&first), Arc::clone(&last));
        move || {
            first.set(variable.get());
            variable.set(first.get() + 1);
            last.set(variable.get());
        }
    });

    // Act
    variable.set(100);
    thread.start().unwrap();
    thread.join();

    // Assert
    assert_eq!(5, first.get());
    assert_eq!(6, last.get());
    assert_eq!(100, variable.get());
    variable.remove();
    assert_eq!(5, variable.get());
}

#[test]
fn given_noInitialValue_when_getting_then_itIsNull() {
    let variable: ThreadLocal<Option<&str>> = ThreadLocal::new();
    assert_eq!(None, variable.get());
}

#[test]
fn given_severalVariables_when_oneIsDestroyed_then_onlyItsValueIs() {
    // Arrange
    let value = Rc::new(1);
    let kept: ThreadLocal<Option<Rc<i32>>> = ThreadLocal::new();
    let destroyed: ThreadLocal<Option<Rc<i32>>> = ThreadLocal::new();
    kept.set(Some(Rc::clone(&value)));
    destroyed.set(Some(Rc::clone(&value)));

    // Act
    drop(destroyed);

    // Assert
    assert_eq!(2, Rc::strong_count(&value));
    assert!(Rc::ptr_eq(&value, &kept.get().unwrap()));
}

#[test]
fn given_aValue_when_itsThreadEnds_then_itIsDestroyed() {
    // Arrange
    let value = Arc::new(1);
    let variable: Arc<ThreadLocal<Option<Arc<i32>>>> = Arc::new(ThreadLocal::new());
    let mut thread = Thread::new({
        let (variable, value) = (Arc::clone(&variable), Arc::clone(&value));
        move || variable.set(Some(Arc::clone(&value)))
    });

    // Act
    thread.start().unwrap();
    thread.join();
    drop(thread);

    // Assert
    assert_eq!(1, Arc::strong_count(&value));
    assert!(variable.get().is_none());
}

/// The destruction of a value may use the same variable and others.
#[test]
fn given_aValueThatUsesVariables_when_destroyed_then_theyAreFree() {
    #[derive(Clone)]
    struct User {
        other: Arc<ThreadLocal<i32>>,
    }
    impl Drop for User {
        fn drop(&mut self) {
            self.other.set(self.other.get() + 1);
        }
    }

    // Arrange
    let other = Arc::new(ThreadLocal::new());
    let variable: ThreadLocal<Option<User>> = ThreadLocal::new();
    variable.set(Some(User {
        other: Arc::clone(&other),
    }));

    // Act
    variable.set(None);
    variable.set(Some(User {
        other: Arc::clone(&other),
    }));
    variable.remove();

    // Assert
    assert_eq!(2, other.get());
}

#[test]
fn given_noInitialValue_when_madeByDefault_then_itIsTheOneOfTheType() {
    let number: ThreadLocal<i32> = ThreadLocal::default();

    assert_eq!(0, number.get());
    number.set(4);

    assert_eq!(4, number.get());
}
