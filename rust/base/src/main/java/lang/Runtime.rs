use std::thread::available_parallelism;

/// Emulation of `java.lang.Runtime`: the part about the processors.
pub struct Runtime(());

impl Runtime {
    pub fn getRuntime() -> &'static Runtime {
        static THE_RUNTIME: Runtime = Runtime(());
        &THE_RUNTIME
    }

    /// The processors that the program can use, never less than one. As the virtual
    /// machine of Java, only the ones that the process may use.
    ///
    /// Rust port note: the quota of a container also counts, as in Java, and not in
    /// C++.
    pub fn availableProcessors(&self) -> i32 {
        available_parallelism().map_or(1, |count| i32::try_from(count.get()).unwrap_or(i32::MAX))
    }
}
