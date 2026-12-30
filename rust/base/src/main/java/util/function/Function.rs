use std::sync::Arc;

/// Emulation of `java.util.function.Function`: a function of one argument returning a value.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct Function<T, R> {
    function: Arc<dyn Fn(T) -> R + Send + Sync>,
}

impl<T, R> Function<T, R> {
    pub fn new(function: impl Fn(T) -> R + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn apply(&self, value: T) -> R {
        (self.function)(value)
    }
}

impl<T, R> Clone for Function<T, R> {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
