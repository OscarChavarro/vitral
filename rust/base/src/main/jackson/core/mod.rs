//! Package `jackson.core`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "JsonProcessingException.rs"]
mod JsonProcessingException_module;

pub use JsonProcessingException_module::*;
