use std::sync::Arc;

/// Emulation of `java.util.function.Predicate`: a boolean valued function of one argument.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct Predicate<T> {
    function: Arc<dyn Fn(T) -> bool + Send + Sync>,
}

impl<T> Predicate<T> {
    pub fn new(function: impl Fn(T) -> bool + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn test(&self, value: T) -> bool {
        (self.function)(value)
    }
}

impl<T> Clone for Predicate<T> {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
