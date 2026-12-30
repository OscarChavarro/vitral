use crate::java::lang::Throwable;

/// Emulation of `java.util.concurrent.Callable`: a task with a result. As in Java, it
/// is an interface that a class may implement, and any closure without arguments
/// that returns the `Result` is one.
///
/// Rust port note: the exception that the task throws is its `Err`.
pub trait Callable<T> {
    fn call(&mut self) -> Result<T, Throwable>;
}

impl<T, F: FnMut() -> Result<T, Throwable>> Callable<T> for F {
    fn call(&mut self) -> Result<T, Throwable> {
        self()
    }
}
