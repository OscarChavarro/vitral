/// Emulation of `java.util.function.IntConsumer`: a function of one `i32`. As in C++,
/// it is an interface that a class may implement, and any closure of one `i32` is
/// one: `|i: i32| ...`.
///
/// Rust port note: the exception that the action throws is its `Err`, so an action
/// returns nothing or a `Result<(), E>`. It may use by reference what the caller has.
pub trait IntConsumer {
    /// `()`, or `Result<(), E>` for an action that throws `E`.
    type Result: _ActionResult;

    fn accept(&self, value: i32) -> Self::Result;
}

impl<R: _ActionResult, F: Fn(i32) -> R> IntConsumer for F {
    type Result = R;

    fn accept(&self, value: i32) -> R {
        self(value)
    }
}

/// What an action gives: whether it threw. The result of a loop is of the same type.
pub trait _ActionResult: Send {
    /// The result of an action that did not throw.
    fn _completed() -> Self;

    fn _isFailure(&self) -> bool;
}

impl _ActionResult for () {
    fn _completed() {}

    fn _isFailure(&self) -> bool {
        false
    }
}

impl<E: Send> _ActionResult for Result<(), E> {
    fn _completed() -> Result<(), E> {
        Ok(())
    }

    fn _isFailure(&self) -> bool {
        self.is_err()
    }
}
