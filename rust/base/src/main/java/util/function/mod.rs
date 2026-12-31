//! Package `java.util.function`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "BiConsumer.rs"]
mod BiConsumer_module;
#[path = "BooleanSupplier.rs"]
mod BooleanSupplier_module;
#[path = "Consumer.rs"]
mod Consumer_module;
#[path = "Function.rs"]
mod Function_module;
#[path = "IntConsumer.rs"]
mod IntConsumer_module;
#[path = "Predicate.rs"]
mod Predicate_module;
#[path = "Supplier.rs"]
mod Supplier_module;

pub use BiConsumer_module::*;
pub use BooleanSupplier_module::*;
pub use Consumer_module::*;
pub use Function_module::*;
pub use IntConsumer_module::*;
pub use Predicate_module::*;
pub use Supplier_module::*;
