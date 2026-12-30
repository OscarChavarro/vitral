//! Package `javax.xml.parsers`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "DocumentBuilder.rs"]
mod DocumentBuilder_module;

pub use DocumentBuilder_module::*;
