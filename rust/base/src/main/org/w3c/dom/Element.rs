use std::ops::Deref;

use crate::java::lang::String;
use crate::org::w3c::dom::Node;

/// Minimal emulation of `org.w3c.dom.Element`: a `Node`, whose methods it has.
#[derive(Clone, Debug, PartialEq)]
pub struct Element {
    node: Node,
}

impl Element {
    pub fn new(tagName: impl AsRef<[u8]>) -> Element {
        Element {
            node: Node::new(Node::ELEMENT_NODE, tagName, ""),
        }
    }

    /// Internal to `Node::_asElement`.
    pub fn _of(node: Node) -> Option<Element> {
        (node.getNodeType() == Node::ELEMENT_NODE).then_some(Element { node })
    }

    pub fn getTagName(&self) -> &String {
        self.getNodeName()
    }

    /// The value of an attribute, or an empty string if it is not present.
    pub fn getAttribute(&self, name: impl AsRef<[u8]>) -> String {
        self.findAttribute(name)
            .map_or(String::new(), |attribute| attribute.getNodeValue())
    }

    pub fn hasAttribute(&self, name: impl AsRef<[u8]>) -> bool {
        self.findAttribute(name).is_some()
    }

    pub fn setAttribute(&self, name: impl AsRef<[u8]>, value: impl AsRef<[u8]>) {
        match self.findAttribute(name.as_ref()) {
            Some(attribute) => attribute.setNodeValue(value),
            None => self.addAttribute(Node::new(Node::ATTRIBUTE_NODE, name, value)),
        }
    }

    fn findAttribute(&self, name: impl AsRef<[u8]>) -> Option<Node> {
        self.getAttributes()?.getNamedItem(name).cloned()
    }
}

impl Deref for Element {
    type Target = Node;

    fn deref(&self) -> &Node {
        &self.node
    }
}

impl From<Element> for Node {
    fn from(element: Element) -> Node {
        element.node
    }
}

impl From<&Element> for Node {
    fn from(element: &Element) -> Node {
        element.node.clone()
    }
}
