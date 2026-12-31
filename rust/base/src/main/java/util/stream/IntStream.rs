use crate::java::util::concurrent::_CommonPool;
use crate::java::util::function::{_ActionResult, IntConsumer};

/// Emulation of `java.util.stream.IntStream`: the part that makes the loops, i.e.
/// `IntStream::range(0, n).parallel().forEach(|i: i32| { ... })`.
///
/// A parallel loop runs in the threads of `_CommonPool`, one for each processor, and
/// returns when all its calls have finished. As in Java:
///
/// - The calling thread takes part in the loop, so the action can have parallel loops
///   inside.
/// - The calls have no order, and which thread makes each one is not known. An action
///   that needs data of its own for each worker loops over the workers, which take the
///   work from a shared counter.
/// - What the action throws reaches the caller, with its own type. When several calls
///   throw, only one exception does, and the calls not started are not made.
/// - A stream is used once.
///
/// Rust port note: `forEach` takes the stream, so the compiler rejects its second use,
/// that in C++ is an `IllegalStateException`.
pub struct IntStream {
    start: i32,
    end: i32,
    parallelMode: bool,
}

impl IntStream {
    /// The numbers from `startInclusive` to `endExclusive` - 1, none when it is not
    /// greater.
    pub fn range(startInclusive: i32, endExclusive: i32) -> IntStream {
        IntStream {
            start: startInclusive,
            end: endExclusive,
            parallelMode: false,
        }
    }

    pub fn parallel(mut self) -> IntStream {
        self.parallelMode = true;
        self
    }

    pub fn sequential(mut self) -> IntStream {
        self.parallelMode = false;
        self
    }

    pub fn isParallel(&self) -> bool {
        self.parallelMode
    }

    /// Calls `action.accept(i)` for each number. With an action that returns a `Result`,
    /// gives its `Err`; with one that returns nothing, nothing.
    pub fn forEach<A: IntConsumer + Sync>(self, action: A) -> A::Result {
        if self.parallelMode {
            return _CommonPool::getInstance().forRange(self.start, self.end, &action);
        }
        for i in self.start..self.end {
            let result = action.accept(i);
            if result._isFailure() {
                return result;
            }
        }
        A::Result::_completed()
    }
}
