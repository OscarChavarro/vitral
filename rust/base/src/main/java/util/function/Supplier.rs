use std::sync::Arc;

/// Emulation of `java.util.function.Supplier`: a function without arguments returning a value.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct Supplier<T> {
    function: Arc<dyn Fn() -> T + Send + Sync>,
}

impl<T> Supplier<T> {
    pub fn new(function: impl Fn() -> T + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn get(&self) -> T {
        (self.function)()
    }
}

impl<T> Clone for Supplier<T> {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
