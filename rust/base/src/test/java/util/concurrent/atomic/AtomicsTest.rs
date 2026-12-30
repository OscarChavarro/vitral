use std::sync::Arc;

use vitral_base::java::lang::Thread;
use vitral_base::java::util::concurrent::atomic::{
    AtomicBoolean, AtomicInteger, AtomicLong, AtomicReference, LongAdder,
};

/// Runs a task in several threads at the same time, and waits for them.
fn runInThreads(numberOfThreads: i32, task: impl Fn() + Clone + Send + 'static) {
    let mut threads: Vec<Thread> = (0..numberOfThreads).map(|_| Thread::new(task.clone())).collect();
    for thread in &mut threads {
        thread.start().unwrap();
    }
    for thread in &mut threads {
        thread.join();
    }
}

mod AtomicIntegerTest {
    use super::*;

    #[test]
    fn ReturnsTheValueBeforeOrAfterAsTheNameSays() {
        let number = AtomicInteger::new_int(5);
        assert_eq!(number.getAndIncrement(), 5);
        assert_eq!(number.incrementAndGet(), 7);
        assert_eq!(number.getAndDecrement(), 7);
        assert_eq!(number.decrementAndGet(), 5);
        assert_eq!(number.getAndAdd(10), 5);
        assert_eq!(number.addAndGet(-5), 10);
        assert_eq!(number.getAndSet(1), 10);
        assert_eq!(number.get(), 1);
        assert_eq!(AtomicInteger::new().get(), 0);
    }

    #[test]
    fn ChangesOnlyTheExpectedValue() {
        let number = AtomicInteger::new_int(5);
        assert!(!number.compareAndSet(4, 9));
        assert_eq!(number.compareAndExchange(4, 9), 5);
        assert_eq!(number.get(), 5);
        assert_eq!(number.compareAndExchange(5, 9), 5);
        assert!(number.compareAndSet(9, 2));
        assert_eq!(number.getAcquire(), 2);
    }

    #[test]
    fn CountsWithSeveralThreads() {
        let number = Arc::new(AtomicInteger::new());
        let numberOfTask = Arc::clone(&number);
        runInThreads(2, move || {
            for _ in 0..20000 {
                numberOfTask.incrementAndGet();
            }
        });
        assert_eq!(number.get(), 40000);
    }

    #[test]
    fn WrapsAsAnIntegerOfJava() {
        let number = AtomicInteger::new_int(i32::MAX);
        assert_eq!(number.incrementAndGet(), i32::MIN);
        assert_eq!(number.decrementAndGet(), i32::MAX);
        assert_eq!(number.intValue(), i32::MAX);
    }

    #[test]
    fn ReadsAndExchangesWithEachModeOfAccess() {
        let number = AtomicInteger::new();
        number.setPlain(1);
        assert_eq!(number.getPlain(), 1);
        number.setOpaque(2);
        assert_eq!(number.getOpaque(), 2);
        number.setRelease(3);
        assert_eq!(number.getAcquire(), 3);
        number.lazySet(4);
        assert_eq!(number.compareAndExchangeAcquire(4, 5), 4);
        assert_eq!(number.compareAndExchangeRelease(0, 6), 5);
        assert!(!number.weakCompareAndSetPlain(0, 6));
        // The weak operations may fail without a reason, so they are repeated
        while !number.weakCompareAndSetPlain(5, 6) {}
        while !number.weakCompareAndSetVolatile(6, 7) {}
        while !number.weakCompareAndSetAcquire(7, 8) {}
        while !number.weakCompareAndSetRelease(8, 9) {}
        assert_eq!(number.get(), 9);
    }

    #[test]
    fn AWeakExchangeInALoopLosesNothingWithSeveralThreads() {
        let number = Arc::new(AtomicInteger::new());
        let numberOfTask = Arc::clone(&number);
        runInThreads(4, move || {
            for _ in 0..2000 {
                loop {
                    let current = numberOfTask.get();
                    if numberOfTask.weakCompareAndSetVolatile(current, current + 1) {
                        break;
                    }
                }
            }
        });
        assert_eq!(number.get(), 8000);
    }
}

mod AtomicBooleanTest {
    use super::*;

    #[test]
    fn StartsFalseAndExchanges() {
        let flag = AtomicBoolean::new();
        assert!(!flag.get());
        assert!(!flag.getAndSet(true));
        assert!(flag.getAndSet(true));
        assert!(flag.compareAndSet(true, false));
        flag.setRelease(true);
        assert!(flag.getAcquire());
    }

    #[test]
    fn ReadsAndExchangesWithEachModeOfAccess() {
        let flag = AtomicBoolean::new_boolean(true);
        assert!(flag.getPlain());
        flag.setPlain(false);
        assert!(!flag.getOpaque());
        flag.setOpaque(true);
        assert!(flag.compareAndExchange(true, false));
        assert!(!flag.compareAndExchangeAcquire(true, false));
        assert!(!flag.compareAndExchangeRelease(false, true));
        flag.lazySet(false);
        assert!(!flag.weakCompareAndSetPlain(true, false));
        while !flag.weakCompareAndSetPlain(false, true) {}
        while !flag.weakCompareAndSetVolatile(true, false) {}
        while !flag.weakCompareAndSetAcquire(false, true) {}
        while !flag.weakCompareAndSetRelease(true, false) {}
        assert!(!flag.get());
    }

    #[test]
    fn OnlyOneThreadChangesIt() {
        let flag = Arc::new(AtomicBoolean::new());
        let winners = Arc::new(AtomicInteger::new());
        let (flagOfTask, winnersOfTask) = (Arc::clone(&flag), Arc::clone(&winners));
        runInThreads(4, move || {
            if flagOfTask.compareAndSet(false, true) {
                winnersOfTask.incrementAndGet();
            }
        });
        assert_eq!(winners.get(), 1);
    }
}

mod AtomicLongTest {
    use super::*;

    #[test]
    fn ReadsWhatIsWrittenWithEachModeOfAccess() {
        let big = 1i64 << 40;
        let number = AtomicLong::new_long(5);
        assert_eq!(number.getPlain(), 5);
        number.setPlain(big);
        assert_eq!(number.getPlain(), big);
        number.setOpaque(-2);
        assert_eq!(number.getOpaque(), -2);
        number.setRelease(7);
        assert_eq!(number.getAcquire(), 7);
        assert_eq!(number.get(), 7);
    }

    #[test]
    fn ChangesOnlyTheExpectedValueAndWraps() {
        let number = AtomicLong::new_long(i64::MAX);
        assert!(!number.compareAndSet(0, 1));
        assert_eq!(number.incrementAndGet(), i64::MIN);
        assert!(number.compareAndSet(i64::MIN, 3));
        assert_eq!(number.decrementAndGet(), 2);
        assert_eq!(number.addAndGet(-4), -2);
    }
}

mod AtomicReferenceTest {
    use super::*;

    #[test]
    fn StartsNullAndComparesIdentity() {
        let one = Arc::new(1);
        let other = Arc::new(1);
        let reference = AtomicReference::new();
        assert!(reference.get().is_none());
        assert!(reference.compareAndSet(None, Some(Arc::clone(&one))));
        assert!(!reference.compareAndSet(Some(&other), None));
        assert!(Arc::ptr_eq(
            &reference.getAndSet(Some(Arc::clone(&other))).unwrap(),
            &one
        ));
        assert!(Arc::ptr_eq(&reference.get().unwrap(), &other));
    }

    #[test]
    fn ReadsAndExchangesWithEachModeOfAccess() {
        let first = Arc::new(1);
        let second = Arc::new(2);
        let reference = AtomicReference::new_V(Some(Arc::clone(&first)));
        let newSecond = || Some(Arc::clone(&second));
        assert_eq!(reference.getPlain().as_deref(), Some(&1));
        reference.setPlain(None);
        assert!(reference.getOpaque().is_none());
        reference.setOpaque(newSecond());
        assert_eq!(reference.getAcquire().as_deref(), Some(&2));
        reference.setRelease(None);
        reference.lazySet(newSecond());
        assert_eq!(reference.compareAndExchange(None, None).as_deref(), Some(&2));
        assert_eq!(
            reference.compareAndExchangeAcquire(Some(&second), None).as_deref(),
            Some(&2)
        );
        assert!(reference.compareAndExchangeRelease(None, newSecond()).is_none());
        assert!(!reference.weakCompareAndSetPlain(None, None));
        while !reference.weakCompareAndSetPlain(Some(&second), None) {}
        while !reference.weakCompareAndSetVolatile(None, newSecond()) {}
        while !reference.weakCompareAndSetAcquire(Some(&second), None) {}
        while !reference.weakCompareAndSetRelease(None, newSecond()) {}
        reference.set(None);
        assert_eq!(Arc::strong_count(&second), 1);
        assert_eq!(Arc::strong_count(&first), 1);
    }

    /// The usual loop that makes a new object from the current one.
    #[test]
    fn NoChangeIsLostWithSeveralThreads() {
        let reference = Arc::new(AtomicReference::new_V(Some(Arc::new(0))));
        let referenceOfTask = Arc::clone(&reference);
        runInThreads(4, move || {
            for _ in 0..1000 {
                loop {
                    let current = referenceOfTask.get().unwrap();
                    if referenceOfTask.compareAndSet(Some(&current), Some(Arc::new(*current + 1))) {
                        break;
                    }
                }
            }
        });
        assert_eq!(reference.get().as_deref(), Some(&4000));
    }

    /// The destruction of an object may use the reference that had it.
    #[test]
    fn AnObjectIsDestroyedOutOfTheLock() {
        struct User {
            reference: Arc<AtomicReference<User>>,
        }
        impl Drop for User {
            fn drop(&mut self) {
                assert!(self.reference.get().is_none());
            }
        }
        let reference = Arc::new(AtomicReference::new());
        let newUser = || {
            Some(Arc::new(User {
                reference: Arc::clone(&reference),
            }))
        };
        reference.set(newUser());
        reference.set(None);
        assert!(!reference.compareAndSet(newUser().as_ref(), newUser()));
        assert!(reference.compareAndSet(None, newUser()));
        assert!(reference.getAndSet(None).is_some());
    }
}

mod LongAdderTest {
    use super::*;

    #[test]
    fn AddsAndStartsAgain() {
        let adder = LongAdder::new();
        adder.add(5);
        adder.increment();
        adder.decrement();
        adder.decrement();
        assert_eq!(adder.sum(), 4);
        assert_eq!("4", adder.toString());
        assert_eq!(adder.sumThenReset(), 4);
        assert_eq!(adder.sum(), 0);
        adder.add(1);
        adder.reset();
        assert_eq!(adder.sum(), 0);
    }

    #[test]
    fn AddsWithSeveralThreads() {
        let adder = Arc::new(LongAdder::new());
        let adderOfTask = Arc::clone(&adder);
        runInThreads(4, move || {
            for _ in 0..5000 {
                adderOfTask.add(2);
            }
        });
        assert_eq!(adder.sum(), 40000);
    }
}

#[test]
fn given_additions_when_summing_then_theTotal() {
    let adder = LongAdder::new();
    adder.add(5);
    adder.increment();
    adder.decrement();
    assert_eq!("5", adder.toString());
    assert_eq!(5, adder.sumThenReset());
    assert_eq!(0, adder.sum());
}
