use std::ops::Deref;

use crate::java::util::ArrayList;
use crate::org::w3c::dom::{Element, Node, NodeList};

/// Minimal emulation of `org.w3c.dom.Document`: a `Node`, whose methods it has.
/// The nodes that a document creates are of the caller until appended to a node of the
/// tree.
#[derive(Clone, Debug, PartialEq)]
pub struct Document {
    node: Node,
}

impl Document {
    pub fn new() -> Document {
        Document {
            node: Node::new(Node::DOCUMENT_NODE, "#document", ""),
        }
    }

    /// A new node without parent, to give to `appendChild`.
    pub fn createElement(&self, tagName: impl AsRef<[u8]>) -> Element {
        Element::new(tagName)
    }

    /// A new node without parent, to give to `appendChild`.
    pub fn createTextNode(&self, data: impl AsRef<[u8]>) -> Node {
        Node::new(Node::TEXT_NODE, "#text", data)
    }

    /// The root element, or `None` for an empty document.
    pub fn getDocumentElement(&self) -> Option<Element> {
        self.getChildNodes().iter().find_map(Node::_asElement)
    }

    /// All descendant elements with the given name, in document order.
    pub fn getElementsByTagName(&self, tagName: impl AsRef<[u8]>) -> NodeList {
        let mut out = ArrayList::new();
        collectElementsByTagName(self, tagName.as_ref(), &mut out);
        NodeList::new(out)
    }

    /// Merges adjacent text nodes (it does nothing in this emulation, kept for API
    /// compatibility).
    pub fn normalizeDocument(&self) {}
}

fn collectElementsByTagName(node: &Node, tagName: &[u8], out: &mut ArrayList<Node>) {
    for child in &node.getChildNodes() {
        if child.getNodeType() == Node::ELEMENT_NODE {
            if child.getNodeName().equals(tagName) {
                out.add(child.clone());
            }
            collectElementsByTagName(child, tagName, out);
        }
    }
}

impl Default for Document {
    fn default() -> Self {
        Document::new()
    }
}

impl Deref for Document {
    type Target = Node;

    fn deref(&self) -> &Node {
        &self.node
    }
}
