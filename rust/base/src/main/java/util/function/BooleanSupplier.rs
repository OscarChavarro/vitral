use std::sync::Arc;

/// Emulation of `java.util.function.BooleanSupplier`: a function without arguments returning a boolean.
///
/// Rust port note: as in C++, it holds a closure, made with `new`. Its copies share
/// it, and any thread may call it. A null one is an `Option`.
pub struct BooleanSupplier {
    function: Arc<dyn Fn() -> bool + Send + Sync>,
}

impl BooleanSupplier {
    pub fn new(function: impl Fn() -> bool + Send + Sync + 'static) -> Self {
        Self {
            function: Arc::new(function),
        }
    }

    pub fn getAsBoolean(&self) -> bool {
        (self.function)()
    }
}

impl Clone for BooleanSupplier {
    fn clone(&self) -> Self {
        Self {
            function: Arc::clone(&self.function),
        }
    }
}
