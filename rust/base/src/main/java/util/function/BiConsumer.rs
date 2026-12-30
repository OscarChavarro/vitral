use std::sync::Arc;

/// Emulation of `java.util.function.BiConsumer`: a function of two arguments returning nothing.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct BiConsumer<T, U> {
    function: Arc<dyn Fn(T, U) + Send + Sync>,
}

impl<T, U> BiConsumer<T, U> {
    pub fn new(function: impl Fn(T, U) + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn accept(&self, first: T, second: U) {
        (self.function)(first, second)
    }
}

impl<T, U> Clone for BiConsumer<T, U> {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
