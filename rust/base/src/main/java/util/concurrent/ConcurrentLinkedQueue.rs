use std::sync::{Mutex, MutexGuard, PoisonError};

use crate::java::util::{ArrayDeque, List};

/// Emulation of `java.util.concurrent.ConcurrentLinkedQueue`: a queue that several
/// threads can use at the same time.
///
/// Rust port note: `poll` gives the element as an `Option`, where C++ writes it in
/// its parameter.
pub struct ConcurrentLinkedQueue<T> {
    data_: Mutex<ArrayDeque<T>>,
}

impl<T> ConcurrentLinkedQueue<T> {
    pub fn new() -> ConcurrentLinkedQueue<T> {
        ConcurrentLinkedQueue {
            data_: Mutex::new(ArrayDeque::new()),
        }
    }

    /// A queue with the elements of a list, in its order.
    pub fn new_List(initial: &impl List<T>) -> ConcurrentLinkedQueue<T>
    where
        T: Clone,
    {
        let queue = ConcurrentLinkedQueue::new();
        for element in (0..initial.size()).filter_map(|i| initial.get(i).ok()) {
            queue.add(element.clone());
        }
        queue
    }

    fn getData(&self) -> MutexGuard<'_, ArrayDeque<T>> {
        self.data_.lock().unwrap_or_else(PoisonError::into_inner)
    }

    /// Gives true, as Java.
    pub fn add(&self, item: T) -> bool {
        self.getData().addLast(item);
        true
    }

    /// Takes the first element out of the queue, or gives `None` when it is empty.
    pub fn poll(&self) -> Option<T> {
        self.getData().pollFirst()
    }

    pub fn isEmpty(&self) -> bool {
        self.getData().isEmpty()
    }
}

impl<T> Default for ConcurrentLinkedQueue<T> {
    fn default() -> Self {
        ConcurrentLinkedQueue::new()
    }
}
