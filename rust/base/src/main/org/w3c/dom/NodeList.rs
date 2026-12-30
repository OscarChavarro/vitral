use crate::java::util::ArrayList;
use crate::org::w3c::dom::Node;

/// Minimal emulation of `org.w3c.dom.NodeList`: references to nodes. It does not
/// change with the document.
#[derive(Default)]
pub struct NodeList {
    nodes: ArrayList<Node>,
}

impl NodeList {
    pub fn new(nodes: ArrayList<Node>) -> NodeList {
        NodeList { nodes }
    }

    pub fn getLength(&self) -> i32 {
        self.nodes.size() as i32
    }

    /// The node at a position, or `None` if it is out of range.
    pub fn item(&self, index: i32) -> Option<&Node> {
        self.nodes.get(i64::from(index)).ok()
    }

    pub fn iter(&self) -> std::slice::Iter<'_, Node> {
        self.nodes.iter()
    }
}

impl<'a> IntoIterator for &'a NodeList {
    type Item = &'a Node;
    type IntoIter = std::slice::Iter<'a, Node>;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}
