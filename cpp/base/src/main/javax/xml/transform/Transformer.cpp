#include <cstdio>

#include "java/util/ArrayList.txx"
#include "javax/xml/transform/Transformer.h"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "org/w3c/dom/NamedNodeMap.h"
#include "org/w3c/dom/NodeList.h"

namespace javax {
namespace xml {
namespace transform {

const char* const Transformer::DOCTYPE_SYSTEM = "doctype-system";
const char* const Transformer::INDENT = "indent";
const char* const Transformer::ENCODING = "encoding";

namespace {

java::String escape(const java::String& in, bool inAttribute)
{
    java::String out;
    char buffer[2] = {'\0', '\0'};
    int i;
    for ( i = 0; i < in.length(); i++ ) {
        char c = in.charAt(i);
        if ( c == '<' ) {
            out += "&lt;";
        }
        else if ( c == '>' ) {
            out += "&gt;";
        }
        else if ( c == '&' ) {
            out += "&amp;";
        }
        else if ( c == '"' && inAttribute ) {
            out += "&quot;";
        }
        else if ( c == '\r' ) {
            // A reader would change it, as the next ones in an attribute
            out += "&#13;";
        }
        else if ( c == '\n' && inAttribute ) {
            out += "&#10;";
        }
        else if ( c == '\t' && inAttribute ) {
            out += "&#9;";
        }
        else {
            buffer[0] = c;
            out += buffer;
        }
    }
    return out;
}

void writeIndent(java::String& out, bool indent, int level)
{
    if ( !indent ) {
        return;
    }
    int i;
    for ( i = 0; i < level; i++ ) {
        out += "    ";
    }
}

/// BORROW: `nodeRef`: valid during the call; never deleted here.
void writeNode(java::String& out, const org::w3c::dom::Node* nodeRef,
               bool indent, int level)
{
    if ( nodeRef->getNodeType() == org::w3c::dom::Node::TEXT_NODE ) {
        out += escape(nodeRef->getNodeValue(), false);
        return;
    }
    if ( nodeRef->getNodeType() != org::w3c::dom::Node::ELEMENT_NODE ) {
        return;
    }

    writeIndent(out, indent, level);
    out += "<";
    out += nodeRef->getNodeName();
    /// BORROW: result of `Node::getAttributes`; valid in this function; never deleted here.
    const org::w3c::dom::NamedNodeMap* attributesRef = nodeRef->getAttributes();
    int i;
    for ( i = 0; attributesRef != nullptr && i < attributesRef->getLength(); i++ ) {
        out += " ";
        out += attributesRef->item(i)->getNodeName();
        out += "=\"";
        out += escape(attributesRef->item(i)->getNodeValue(), true);
        out += "\"";
    }

    org::w3c::dom::NodeList children = nodeRef->getChildNodes();
    if ( children.getLength() == 0 ) {
        out += "/>";
        if ( indent ) {
            out += "\n";
        }
        return;
    }

    bool onlyText = true;
    for ( i = 0; i < children.getLength(); i++ ) {
        if ( children.item(i)->getNodeType() !=
             org::w3c::dom::Node::TEXT_NODE ) {
            onlyText = false;
        }
    }

    out += ">";
    if ( onlyText ) {
        for ( i = 0; i < children.getLength(); i++ ) {
            writeNode(out, children.item(i), indent, level + 1);
        }
    }
    else {
        if ( indent ) {
            out += "\n";
        }
        for ( i = 0; i < children.getLength(); i++ ) {
            writeNode(out, children.item(i), indent, level + 1);
        }
        writeIndent(out, indent, level);
    }
    out += "</";
    out += nodeRef->getNodeName();
    out += ">";
    if ( indent ) {
        out += "\n";
    }
}

}

Transformer::Transformer() : doctypeSystem(""), indent(false),
    encoding("UTF-8")
{
}

void Transformer::setOutputProperty(const java::String& name,
                                    const java::String& value)
{
    if ( name.equals(DOCTYPE_SYSTEM) ) {
        doctypeSystem = value;
    }
    else if ( name.equals(INDENT) ) {
        indent = value.equals("yes");
    }
    else if ( name.equals(ENCODING) ) {
        encoding = value;
    }
}

java::String Transformer::toXmlText(
    const org::w3c::dom::Document* documentRef) const
{
    java::String out;
    out += "<?xml version=\"1.0\" encoding=\"";
    out += encoding;
    out += "\" standalone=\"no\"?>";
    /// BORROW: result of `Document::getDocumentElement`; valid in this function; never deleted
    /// here.
    const org::w3c::dom::Element* rootRef = nullptr;
    if ( documentRef != nullptr ) {
        rootRef = documentRef->getDocumentElement();
    }
    if ( rootRef != nullptr && !doctypeSystem.isEmpty() ) {
        if ( indent ) {
            out += "\n";
        }
        out += "<!DOCTYPE ";
        out += rootRef->getNodeName();
        out += " SYSTEM \"";
        out += doctypeSystem;
        out += "\">";
    }
    if ( indent ) {
        out += "\n";
    }
    if ( rootRef != nullptr ) {
        writeNode(out, rootRef, indent, 0);
    }
    return out;
}

bool Transformer::transform(const org::w3c::dom::Document* documentRef,
                            const java::File& file) const
{
    java::String xmlText = toXmlText(documentRef);
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* fdRef = std::fopen(file.getPath().c_str(), "wb");
    if ( fdRef == nullptr ) {
        return false;
    }
    size_t n = (size_t)xmlText.length();
    const bool isWritten = std::fwrite(xmlText.c_str(), 1, n, fdRef) == n;
    // The last bytes are written here
    return std::fclose(fdRef) == 0 && isWritten;
}

}
}
}
