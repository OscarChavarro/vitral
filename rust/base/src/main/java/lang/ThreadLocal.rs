use std::any::Any;
use std::cell::RefCell;
use std::collections::HashMap;
use std::sync::{Arc, Weak};

use crate::java::util::function::Supplier;

/// The value of a thread for one variable.
struct Holder {
    /// Identity of the variable. While this one exists, no other has its address.
    owner: Weak<()>,
    value: Box<dyn Any>,
}

thread_local! {
    /// The values of this thread, by the address of the identity of their variable.
    static VALUES: RefCell<HashMap<usize, Holder>> = RefCell::new(HashMap::new());
}

/// Emulation of `java.lang.ThreadLocal`: a variable with a value for each thread. The
/// first `get` of a thread gives it the initial value.
///
/// Without an initial value, `get` gives a value made by default (`None` for an
/// `Option`, zero for a number), where Java gives null. The value of a thread is
/// destroyed when the thread ends or in `remove`.
///
/// Rust port note: a value never leaves its thread, so it can be of any type, also an
/// `Rc`, and no lock is needed. When this object is destroyed, so is the value of the
/// calling thread; the ones of the others, when these end or give a value to another
/// variable (in C++, at once).
pub struct ThreadLocal<T> {
    identity: Arc<()>,
    supplier: Supplier<T>,
}

impl<T: Clone + 'static> ThreadLocal<T> {
    pub fn new() -> ThreadLocal<T>
    where
        T: Default,
    {
        ThreadLocal::new_Supplier(Supplier::new(T::default))
    }

    /// As Java `ThreadLocal.withInitial`. `supplier`: function that gives the initial
    /// value of each thread.
    pub fn new_Supplier(supplier: Supplier<T>) -> ThreadLocal<T> {
        ThreadLocal {
            identity: Arc::new(()),
            supplier,
        }
    }

    /// The value of this thread, if it has one.
    fn current(&self) -> Option<T> {
        VALUES
            .try_with(|values| {
                let values = values.borrow();
                values.get(&self.getKey())?.value.downcast_ref::<T>().cloned()
            })
            .ok()
            .flatten()
    }

    pub fn get(&self) -> T {
        self.current().unwrap_or_else(|| {
            let value = self.supplier.get();
            self.set(value.clone());
            value
        })
    }

    /// While a thread ends and destroys its values, it does not take new ones.
    pub fn set(&self, value: T) {
        let mut holder = Some(Holder {
            owner: Arc::downgrade(&self.identity),
            value: Box::new(value),
        });
        // What is replaced is destroyed out of the list, as it may use other variables
        let _replaced = VALUES.try_with(|values| {
            let mut values = values.borrow_mut();
            let mut replaced: Vec<Holder> = Vec::new();
            if !values.contains_key(&self.getKey()) {
                let isEnded = |_: &usize, holder: &mut Holder| holder.owner.strong_count() == 0;
                replaced.extend(values.extract_if(isEnded).map(|(_, holder)| holder));
            }
            if let Some(holder) = holder.take() {
                replaced.extend(values.insert(self.getKey(), holder));
            }
            replaced
        });
    }
}

impl<T> ThreadLocal<T> {
    fn getKey(&self) -> usize {
        Arc::as_ptr(&self.identity) as usize
    }

    /// Forgets the value of this thread: its next `get` gives the initial one.
    pub fn remove(&self) {
        // Destroyed out of the list, as it may use other variables
        let _removed = VALUES.try_with(|values| values.borrow_mut().remove(&self.getKey()));
    }
}

impl<T: Clone + Default + 'static> Default for ThreadLocal<T> {
    fn default() -> Self {
        ThreadLocal::new()
    }
}

impl<T> Drop for ThreadLocal<T> {
    fn drop(&mut self) {
        self.remove();
    }
}
