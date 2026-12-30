//! Package `java.util.concurrent.locks`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Condition.rs"]
mod Condition_module;
#[path = "ReentrantLock.rs"]
mod ReentrantLock_module;
#[path = "ReentrantReadWriteLock.rs"]
mod ReentrantReadWriteLock_module;
#[path = "_ReadHolds.rs"]
mod _ReadHolds_module;
#[path = "_ThreadIdentity.rs"]
mod _ThreadIdentity_module;

pub use _ReadHolds_module::*;
pub use _ThreadIdentity_module::*;
pub use Condition_module::*;
pub use ReentrantLock_module::*;
pub use ReentrantReadWriteLock_module::*;
