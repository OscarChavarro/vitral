//! Package `java.util.stream`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "IntStream.rs"]
mod IntStream_module;

pub use IntStream_module::*;
