use std::fs;

use crate::java::io::File;
use crate::java::lang::String;
use crate::org::w3c::dom::{Document, Node};

/// Minimal emulation of an identity `javax.xml.transform.Transformer` that serializes
/// a DOM document into an XML file. Supported output properties are the ones of
/// `OutputKeys`: `doctype-system`, `indent` and `encoding`.
pub struct Transformer {
    doctypeSystem: String,
    indent: bool,
    encoding: String,
}

fn escape(input: &String, inAttribute: bool) -> String {
    let mut out = String::new();
    for &c in input.c_str() {
        match c {
            b'<' => out += "&lt;",
            b'>' => out += "&gt;",
            b'&' => out += "&amp;",
            b'"' if inAttribute => out += "&quot;",
            // A reader would change it, as the next ones in an attribute
            b'\r' => out += "&#13;",
            b'\n' if inAttribute => out += "&#10;",
            b'\t' if inAttribute => out += "&#9;",
            _ => out += c,
        }
    }
    out
}

fn writeIndent(out: &mut String, indent: bool, level: i32) {
    if indent {
        for _ in 0..level {
            *out += "    ";
        }
    }
}

fn writeNode(out: &mut String, node: &Node, indent: bool, level: i32) {
    if node.getNodeType() == Node::TEXT_NODE {
        *out += escape(&node.getNodeValue(), false);
        return;
    }
    let Some(attributes) = node.getAttributes() else {
        return;
    };
    let lineEnd = if indent { "\n" } else { "" };

    writeIndent(out, indent, level);
    *out += "<";
    *out += node.getNodeName();
    for i in 0..attributes.getLength() {
        if let Some(attribute) = attributes.item(i) {
            *out += " ";
            *out += attribute.getNodeName();
            *out += "=\"";
            *out += escape(&attribute.getNodeValue(), true);
            *out += "\"";
        }
    }
    let children = node.getChildNodes();
    if children.getLength() == 0 {
        *out += "/>";
        *out += lineEnd;
        return;
    }
    let onlyText = children.iter().all(|child| child.getNodeType() == Node::TEXT_NODE);
    *out += ">";
    if !onlyText {
        *out += lineEnd;
    }
    for child in &children {
        writeNode(out, child, indent, level + 1);
    }
    if !onlyText {
        writeIndent(out, indent, level);
    }
    *out += "</";
    *out += node.getNodeName();
    *out += ">";
    *out += lineEnd;
}

impl Transformer {
    pub const DOCTYPE_SYSTEM: &'static str = "doctype-system";
    pub const INDENT: &'static str = "indent";
    pub const ENCODING: &'static str = "encoding";

    pub fn new() -> Transformer {
        Transformer {
            doctypeSystem: String::new(),
            indent: false,
            encoding: String::from("UTF-8"),
        }
    }

    pub fn setOutputProperty(&mut self, name: impl AsRef<[u8]>, value: impl AsRef<[u8]>) {
        let name = String::from(name.as_ref());
        let value = String::from(value.as_ref());
        if name.equals(Transformer::DOCTYPE_SYSTEM) {
            self.doctypeSystem = value;
        } else if name.equals(Transformer::INDENT) {
            self.indent = value.equals("yes");
        } else if name.equals(Transformer::ENCODING) {
            self.encoding = value;
        }
    }

    /// XML text of the document.
    pub fn toXmlText(&self, document: &Document) -> String {
        let mut out = String::from("<?xml version=\"1.0\" encoding=\"");
        out += &self.encoding;
        out += "\" standalone=\"no\"?>";
        let root = document.getDocumentElement();
        if let Some(root) = root.as_ref().filter(|_| !self.doctypeSystem.isEmpty()) {
            if self.indent {
                out += "\n";
            }
            out += "<!DOCTYPE ";
            out += root.getNodeName();
            out += " SYSTEM \"";
            out += &self.doctypeSystem;
            out += "\">";
        }
        if self.indent {
            out += "\n";
        }
        if let Some(root) = root {
            writeNode(&mut out, &root, self.indent, 0);
        }
        out
    }

    /// Writes the document to a file, and tells if it could.
    pub fn transform(&self, document: &Document, file: &File) -> bool {
        fs::write(&*file.getPath()._asStr(), self.toXmlText(document)).is_ok()
    }
}
