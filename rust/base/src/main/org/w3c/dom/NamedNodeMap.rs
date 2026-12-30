use crate::java::util::ArrayList;
use crate::org::w3c::dom::Node;

/// Minimal emulation of `org.w3c.dom.NamedNodeMap`: references to the attribute nodes
/// that an element had when it was asked for them.
pub struct NamedNodeMap {
    nodes: ArrayList<Node>,
}

impl NamedNodeMap {
    pub fn new(nodes: ArrayList<Node>) -> NamedNodeMap {
        NamedNodeMap { nodes }
    }

    pub fn getLength(&self) -> i32 {
        self.nodes.size() as i32
    }

    /// The attribute at a position, or `None` if it is out of range.
    pub fn item(&self, index: i32) -> Option<&Node> {
        self.nodes.get(i64::from(index)).ok()
    }

    /// The attribute node with the given name, or `None` if it is not present.
    pub fn getNamedItem(&self, name: impl AsRef<[u8]>) -> Option<&Node> {
        self.nodes.iter().find(|node| node.getNodeName().equals(name.as_ref()))
    }
}
