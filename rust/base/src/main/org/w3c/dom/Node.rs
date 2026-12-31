use std::cell::RefCell;
use std::fmt;
use std::rc::{Rc, Weak};

use crate::java::lang::String;
use crate::java::util::ArrayList;
use crate::org::w3c::dom::{Element, NamedNodeMap, NodeList};

/// Minimal emulation of the `org.w3c.dom.Node` interface: element, attribute, text
/// and document nodes, as used by Vitral XML persistence classes. A node owns its
/// children and its attributes.
///
/// Rust port note: a `Node` is a reference to a node, as in Java: its copies, made
/// with `clone`, are the same node, and `==` compares the identity. The node lives
/// while there is a reference to it or to one of its ancestors. A child does not keep
/// its parent, so `getParentNode` gives `None` when only the child remains.
#[derive(Clone)]
pub struct Node {
    content: Rc<Content>,
}

struct Content {
    nodeType: i16,
    nodeName: String,
    nodeValue: RefCell<String>,
    parentNodeRef: RefCell<Weak<Content>>,
    children: RefCell<ArrayList<Node>>,
    attributes: RefCell<ArrayList<Node>>,
}

impl Node {
    pub const ELEMENT_NODE: i16 = 1;
    pub const ATTRIBUTE_NODE: i16 = 2;
    pub const TEXT_NODE: i16 = 3;
    pub const DOCUMENT_NODE: i16 = 9;

    pub fn new(nodeType: i16, nodeName: impl AsRef<[u8]>, nodeValue: impl AsRef<[u8]>) -> Node {
        Node {
            content: Rc::new(Content {
                nodeType,
                nodeName: String::from(nodeName.as_ref()),
                nodeValue: RefCell::new(String::from(nodeValue.as_ref())),
                parentNodeRef: RefCell::new(Weak::new()),
                children: RefCell::new(ArrayList::new()),
                attributes: RefCell::new(ArrayList::new()),
            }),
        }
    }

    pub fn getNodeType(&self) -> i16 {
        self.content.nodeType
    }

    pub fn getNodeName(&self) -> &String {
        &self.content.nodeName
    }

    /// The local name for element and attribute nodes, `None` otherwise.
    pub fn getLocalName(&self) -> Option<&String> {
        match self.content.nodeType {
            Node::ELEMENT_NODE | Node::ATTRIBUTE_NODE => Some(&self.content.nodeName),
            _ => None,
        }
    }

    /// Node value for attribute and text nodes, empty otherwise.
    pub fn getNodeValue(&self) -> String {
        self.content.nodeValue.borrow().clone()
    }

    pub fn setNodeValue(&self, nodeValue: impl AsRef<[u8]>) {
        *self.content.nodeValue.borrow_mut() = String::from(nodeValue.as_ref());
    }

    pub fn getParentNode(&self) -> Option<Node> {
        let content = self.content.parentNodeRef.borrow().upgrade()?;
        Some(Node { content })
    }

    pub fn getFirstChild(&self) -> Option<Node> {
        self.content.children.borrow().get(0).ok().cloned()
    }

    pub fn getChildNodes(&self) -> NodeList {
        NodeList::new(self.content.children.borrow().clone())
    }

    /// Appends a child, which must not have a parent, and gives it.
    pub fn appendChild(&self, child: impl Into<Node>) -> Node {
        let child = child.into();
        child.setParent(Rc::downgrade(&self.content));
        self.content.children.borrow_mut().add(child.clone());
        child
    }

    /// Attributes of element nodes, `None` for other node types.
    pub fn getAttributes(&self) -> Option<NamedNodeMap> {
        (self.content.nodeType == Node::ELEMENT_NODE)
            .then(|| NamedNodeMap::new(self.content.attributes.borrow().clone()))
    }

    /// Concatenation of the values of all descendant text nodes.
    pub fn getTextContent(&self) -> String {
        if self.hasOnlyAValue() {
            return self.getNodeValue();
        }
        let mut text = String::new();
        for child in &*self.content.children.borrow() {
            text += child.getTextContent();
        }
        text
    }

    /// Replaces all children with a single text node, or with nothing when the text is
    /// empty.
    pub fn setTextContent(&self, textContent: impl AsRef<[u8]>) {
        if self.hasOnlyAValue() {
            self.setNodeValue(textContent);
            return;
        }
        for child in &std::mem::take(&mut *self.content.children.borrow_mut()) {
            child.setParent(Weak::new());
        }
        let text = String::from(textContent.as_ref());
        if !text.isEmpty() {
            self.appendChild(Node::new(Node::TEXT_NODE, "#text", text));
        }
    }

    /// This node as an element, which is a cast in Java.
    pub fn _asElement(&self) -> Option<Element> {
        Element::_of(self.clone())
    }

    /// Adds an attribute node owned by this node (and sets its parent).
    pub(super) fn addAttribute(&self, attribute: Node) {
        attribute.setParent(Rc::downgrade(&self.content));
        self.content.attributes.borrow_mut().add(attribute);
    }

    fn setParent(&self, parentRef: Weak<Content>) {
        *self.content.parentNodeRef.borrow_mut() = parentRef;
    }

    fn hasOnlyAValue(&self) -> bool {
        matches!(self.content.nodeType, Node::TEXT_NODE | Node::ATTRIBUTE_NODE)
    }
}

impl PartialEq for Node {
    fn eq(&self, other: &Self) -> bool {
        Rc::ptr_eq(&self.content, &other.content)
    }
}

impl fmt::Debug for Node {
    fn fmt(&self, formatter: &mut fmt::Formatter<'_>) -> fmt::Result {
        write!(formatter, "[{}: {}]", self.getNodeName(), self.getNodeValue())
    }
}
