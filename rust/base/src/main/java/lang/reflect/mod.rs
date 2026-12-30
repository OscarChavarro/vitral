//! Package `java.lang.reflect`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Method.rs"]
mod Method_module;

pub use Method_module::*;
