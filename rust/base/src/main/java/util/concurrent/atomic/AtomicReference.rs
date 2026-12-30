use std::sync::atomic::{Ordering, fence};
use std::sync::{Arc, PoisonError, RwLock};

/// Emulation of `java.util.concurrent.atomic.AtomicReference<V>`: the methods without
/// a mode in their name are sequentially consistent, as the volatile variables of
/// Java. The references are compared by identity, and a null one is `None`.
///
/// Rust port note: in C++ the object is not owned. Here the reference is an `Arc`,
/// which keeps the object alive while a thread uses it. Safe Rust has no atomic
/// operations for an `Arc`, so a lock, taken only to copy or to change the
/// reference, makes them: the modes weaker than the volatile one are as strong as
/// acquire and release, and the weak operations do not fail without a reason.
pub struct AtomicReference<V: ?Sized> {
    valueRef: RwLock<Option<Arc<V>>>,
}

/// Runs an operation in the total order of the sequentially consistent ones, which
/// the lock alone does not give between two references.
fn sequentiallyConsistent<R>(operation: impl FnOnce() -> R) -> R {
    fence(Ordering::SeqCst);
    let result = operation();
    fence(Ordering::SeqCst);
    result
}

fn isSame<V: ?Sized>(first: Option<&Arc<V>>, second: Option<&Arc<V>>) -> bool {
    match (first, second) {
        (None, None) => true,
        (Some(first), Some(second)) => Arc::ptr_eq(first, second),
        _ => false,
    }
}

impl<V: ?Sized> AtomicReference<V> {
    pub const fn new() -> AtomicReference<V> {
        AtomicReference {
            valueRef: RwLock::new(None),
        }
    }

    pub const fn new_V(initialValueRef: Option<Arc<V>>) -> AtomicReference<V> {
        AtomicReference {
            valueRef: RwLock::new(initialValueRef),
        }
    }

    fn load(&self) -> Option<Arc<V>> {
        self.valueRef.read().unwrap_or_else(PoisonError::into_inner).clone()
    }

    /// The previous reference is given back, so that its object is never destroyed
    /// inside the lock.
    fn exchange(&self, newValueRef: Option<Arc<V>>) -> Option<Arc<V>> {
        let mut valueRef = self.valueRef.write().unwrap_or_else(PoisonError::into_inner);
        std::mem::replace(&mut *valueRef, newValueRef)
    }

    /// The reference before the call: as `Ok` if it was the expected one, and then
    /// it is the new one.
    fn compareExchange(
        &self,
        expectedValueRef: Option<&Arc<V>>,
        newValueRef: Option<Arc<V>>,
    ) -> Result<Option<Arc<V>>, Option<Arc<V>>> {
        let mut valueRef = self.valueRef.write().unwrap_or_else(PoisonError::into_inner);
        if !isSame(valueRef.as_ref(), expectedValueRef) {
            let found = valueRef.clone();
            // Before `newValueRef`, which may be the last reference to its object
            drop(valueRef);
            return Err(found);
        }
        Ok(std::mem::replace(&mut *valueRef, newValueRef))
    }

    pub fn get(&self) -> Option<Arc<V>> {
        sequentiallyConsistent(|| self.load())
    }

    pub fn getPlain(&self) -> Option<Arc<V>> {
        self.load()
    }

    pub fn getOpaque(&self) -> Option<Arc<V>> {
        self.load()
    }

    pub fn getAcquire(&self) -> Option<Arc<V>> {
        self.load()
    }

    pub fn set(&self, newValueRef: Option<Arc<V>>) {
        sequentiallyConsistent(|| self.exchange(newValueRef));
    }

    pub fn setPlain(&self, newValueRef: Option<Arc<V>>) {
        self.exchange(newValueRef);
    }

    pub fn setOpaque(&self, newValueRef: Option<Arc<V>>) {
        self.exchange(newValueRef);
    }

    pub fn setRelease(&self, newValueRef: Option<Arc<V>>) {
        self.exchange(newValueRef);
    }

    pub fn lazySet(&self, newValueRef: Option<Arc<V>>) {
        self.exchange(newValueRef);
    }

    pub fn getAndSet(&self, newValueRef: Option<Arc<V>>) -> Option<Arc<V>> {
        sequentiallyConsistent(|| self.exchange(newValueRef))
    }

    /// True if the value was the expected one, and then it is the new one.
    pub fn compareAndSet(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> bool {
        sequentiallyConsistent(|| self.compareExchange(expectedValueRef, newValueRef)).is_ok()
    }

    pub fn weakCompareAndSetPlain(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> bool {
        self.compareExchange(expectedValueRef, newValueRef).is_ok()
    }

    pub fn weakCompareAndSetVolatile(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> bool {
        sequentiallyConsistent(|| self.compareExchange(expectedValueRef, newValueRef)).is_ok()
    }

    pub fn weakCompareAndSetAcquire(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> bool {
        self.compareExchange(expectedValueRef, newValueRef).is_ok()
    }

    pub fn weakCompareAndSetRelease(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> bool {
        self.compareExchange(expectedValueRef, newValueRef).is_ok()
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchange(&self, expectedValueRef: Option<&Arc<V>>, newValueRef: Option<Arc<V>>) -> Option<Arc<V>> {
        sequentiallyConsistent(|| self.compareExchange(expectedValueRef, newValueRef)).unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeAcquire(
        &self,
        expectedValueRef: Option<&Arc<V>>,
        newValueRef: Option<Arc<V>>,
    ) -> Option<Arc<V>> {
        self.compareExchange(expectedValueRef, newValueRef)
            .unwrap_or_else(|found| found)
    }

    /// The value before the call, equal to the expected one if it was changed.
    pub fn compareAndExchangeRelease(
        &self,
        expectedValueRef: Option<&Arc<V>>,
        newValueRef: Option<Arc<V>>,
    ) -> Option<Arc<V>> {
        self.compareExchange(expectedValueRef, newValueRef)
            .unwrap_or_else(|found| found)
    }
}

impl<V: ?Sized> Default for AtomicReference<V> {
    fn default() -> Self {
        AtomicReference::new()
    }
}
