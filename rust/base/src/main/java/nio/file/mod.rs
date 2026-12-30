//! Package `java.nio.file`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Files.rs"]
mod Files_module;
#[path = "Path.rs"]
mod Path_module;
#[path = "StandardCopyOption.rs"]
mod StandardCopyOption_module;

pub use Files_module::*;
pub use Path_module::*;
pub use StandardCopyOption_module::*;
