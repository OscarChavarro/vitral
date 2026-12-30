//! Package `org.w3c.dom`. The module of a class has the suffix `_module`, because a class
//! and its module can not share a name; the classes are used without it.

#[path = "Document.rs"]
mod Document_module;
#[path = "Element.rs"]
mod Element_module;
#[path = "NamedNodeMap.rs"]
mod NamedNodeMap_module;
#[path = "NodeList.rs"]
mod NodeList_module;
#[path = "Node.rs"]
mod Node_module;

pub use Document_module::*;
pub use Element_module::*;
pub use NamedNodeMap_module::*;
pub use Node_module::*;
pub use NodeList_module::*;
