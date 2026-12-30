//! Package `javax.xml.transform`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Transformer.rs"]
mod Transformer_module;

pub use Transformer_module::*;
