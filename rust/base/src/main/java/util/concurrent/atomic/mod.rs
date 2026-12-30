//! Package `java.util.concurrent.atomic`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "AtomicBoolean.rs"]
mod AtomicBoolean_module;
#[path = "AtomicInteger.rs"]
mod AtomicInteger_module;
#[path = "AtomicLong.rs"]
mod AtomicLong_module;
#[path = "AtomicReference.rs"]
mod AtomicReference_module;
#[path = "LongAdder.rs"]
mod LongAdder_module;

pub use AtomicBoolean_module::*;
pub use AtomicInteger_module::*;
pub use AtomicLong_module::*;
pub use AtomicReference_module::*;
pub use LongAdder_module::*;
