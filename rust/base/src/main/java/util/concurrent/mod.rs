//! Package `java.util.concurrent`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

pub mod atomic;
pub mod locks;

#[path = "Callable.rs"]
mod Callable_module;
#[path = "CompletionStage.rs"]
mod CompletionStage_module;
#[path = "ConcurrentLinkedQueue.rs"]
mod ConcurrentLinkedQueue_module;
#[path = "ExecutionException.rs"]
mod ExecutionException_module;
#[path = "ExecutorService.rs"]
mod ExecutorService_module;
#[path = "Executors.rs"]
mod Executors_module;
#[path = "Future.rs"]
mod Future_module;
#[path = "ThreadFactory.rs"]
mod ThreadFactory_module;
#[path = "_CommonPool.rs"]
mod _CommonPool_module;
#[path = "_ParallelRange.rs"]
mod _ParallelRange_module;

pub use _CommonPool_module::*;
pub use _ParallelRange_module::*;
pub use Callable_module::*;
pub use CompletionStage_module::*;
pub use ConcurrentLinkedQueue_module::*;
pub use ExecutionException_module::*;
pub use ExecutorService_module::*;
pub use Executors_module::*;
pub use Future_module::*;
pub use ThreadFactory_module::*;
