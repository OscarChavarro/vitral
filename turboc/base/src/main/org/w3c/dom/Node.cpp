#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "org/w3c/dom/Document.h"
#include "org/w3c/dom/Element.h"
#include "org/w3c/dom/NamedNodeMap.h"
#include "org/w3c/dom/Node.h"
#include "org/w3c/dom/NodeList.h"


//= Node ======================================================================

Node::Node(short nodeType, const String& nodeName,
           const String& nodeValue)
    : nodeType(nodeType), nodeName(nodeName), nodeValue(nodeValue),
      parentNodeRef(NULL), attributeMap(NULL)
{
    if ( nodeType == ELEMENT_NODE ) {
        attributeMap = new NamedNodeMap(&attributes);
    }
}

Node::~Node()
{
    long i;
    for ( i = 0; i < children.size(); i++ ) {
        delete children.get(i);
    }
    for ( i = 0; i < attributes.size(); i++ ) {
        delete attributes.get(i);
    }
    delete attributeMap;
}

short Node::getNodeType() const
{
    return nodeType;
}

const String& Node::getNodeName() const
{
    return nodeName;
}

const String* Node::getLocalName() const
{
    if ( nodeType != ELEMENT_NODE && nodeType != ATTRIBUTE_NODE ) {
        return NULL;
    }
    return &nodeName;
}

const String& Node::getNodeValue() const
{
    return nodeValue;
}

void Node::setNodeValue(const String& value)
{
    nodeValue = value;
}

Node* Node::getParentNode() const
{
    return parentNodeRef;
}

Node* Node::getFirstChild() const
{
    if ( children.size() == 0 ) {
        return NULL;
    }
    return children.get(0);
}

NodeList Node::getChildNodes() const
{
    return NodeList(children);
}

Node* Node::appendChild(Node* child)
{
    if ( child == NULL ) {
        return NULL;
    }
    child->parentNodeRef = this;
    children.add(child);
    return child;
}

const NamedNodeMap* Node::getAttributes() const
{
    return attributeMap;
}

String Node::getTextContent() const
{
    if ( nodeType == TEXT_NODE || nodeType == ATTRIBUTE_NODE ) {
        return nodeValue;
    }
    String text;
    long i;
    for ( i = 0; i < children.size(); i++ ) {
        text += children.get(i)->getTextContent();
    }
    return text;
}

void Node::setTextContent(const String& textContent)
{
    if ( nodeType == TEXT_NODE || nodeType == ATTRIBUTE_NODE ) {
        nodeValue = textContent;
        return;
    }
    long i;
    for ( i = 0; i < children.size(); i++ ) {
        delete children.get(i);
    }
    children.clear();
    appendChild(new Node(TEXT_NODE, "#text", textContent));
}

//= NamedNodeMap ==============================================================

int NamedNodeMap::getLength() const
{
    return (int)nodesRef->size();
}

Node* NamedNodeMap::item(int index) const
{
    if ( index < 0 || index >= (int)nodesRef->size() ) {
        return NULL;
    }
    return nodesRef->get(index);
}

Node* NamedNodeMap::getNamedItem(const String& name) const
{
    long i;
    for ( i = 0; i < nodesRef->size(); i++ ) {
        if ( nodesRef->get(i)->getNodeName().equals(name) ) {
            return nodesRef->get(i);
        }
    }
    return NULL;
}

//= Element ===================================================================

Element::Element(const String& tagName)
    : Node(ELEMENT_NODE, tagName, "")
{
}

const String& Element::getTagName() const
{
    return getNodeName();
}

String Element::getAttribute(const String& name) const
{
    /// BORROW: result of `NamedNodeMap::getNamedItem`; valid in this function; never deleted here.
    Node* attributeRef = getAttributes()->getNamedItem(name);
    if ( attributeRef == NULL ) {
        return String("");
    }
    return attributeRef->getNodeValue();
}

BOOLEAN Element::hasAttribute(const String& name) const
{
    return getAttributes()->getNamedItem(name) != NULL;
}

void Element::setAttribute(const String& name,
                           const String& value)
{
    /// BORROW: result of `NamedNodeMap::getNamedItem`; valid in this function; never deleted here.
    Node* attributeRef = getAttributes()->getNamedItem(name);
    if ( attributeRef != NULL ) {
        attributeRef->setNodeValue(value);
        return;
    }
    addAttribute(new Node(ATTRIBUTE_NODE, name, value));
}

void Node::addAttribute(Node* attribute)
{
    attribute->parentNodeRef = this;
    attributes.add(attribute);
}

//= Document ==================================================================

Document::Document() : Node(DOCUMENT_NODE, "#document", "")
{
}

Element* Document::createElement(const String& tagName)
{
    return new Element(tagName);
}

Node* Document::createTextNode(const String& data)
{
    return new Node(TEXT_NODE, "#text", data);
}

Element* Document::getDocumentElement() const
{
    NodeList list = getChildNodes();
    int i;
    for ( i = 0; i < list.getLength(); i++ ) {
        if ( list.item(i)->getNodeType() == ELEMENT_NODE ) {
            return ((Element*)(list.item(i)));
        }
    }
    return NULL;
}

/// BORROW: `nodeRef`: valid during the call; never deleted here.
static void collectElementsByTagName(const Node* nodeRef,
                                     const String& tagName,
                                     ArrayList<Node*>& out)
{
    NodeList list = nodeRef->getChildNodes();
    int i;
    for ( i = 0; i < list.getLength(); i++ ) {
        /// BORROW: result of `NodeList::item`; valid in this function; never deleted here.
        Node* childRef = list.item(i);
        if ( childRef->getNodeType() == Node::ELEMENT_NODE ) {
            if ( childRef->getNodeName().equals(tagName) ) {
                out.add(childRef);
            }
            collectElementsByTagName(childRef, tagName, out);
        }
    }
}

NodeList Document::getElementsByTagName(const String& tagName) const
{
    ArrayList<Node*> out;
    collectElementsByTagName(this, tagName, out);
    return NodeList(out);
}

void Document::normalizeDocument()
{
}

// Integral constants bound to references (i.e. by `?:`) need a
// definition out of the class in C++98
