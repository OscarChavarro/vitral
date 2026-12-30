use std::sync::Arc;

/// Emulation of `java.util.function.Consumer`: a function of one argument returning nothing.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct Consumer<T> {
    function: Arc<dyn Fn(T) + Send + Sync>,
}

impl<T> Consumer<T> {
    pub fn new(function: impl Fn(T) + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn accept(&self, value: T) {
        (self.function)(value)
    }
}

impl<T> Clone for Consumer<T> {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
