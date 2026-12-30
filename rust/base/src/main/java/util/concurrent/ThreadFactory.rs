use crate::java::lang::{Runnable, Thread};

/// Emulation of `java.util.concurrent.ThreadFactory`: makes the threads of an
/// executor, i.e. to give them a name or the room of their stack.
pub trait ThreadFactory {
    /// `task`: what the thread runs. Gives a thread that is not started yet.
    fn newThread(&mut self, task: Box<dyn Runnable + Send>) -> Thread;
}
