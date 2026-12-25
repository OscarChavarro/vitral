#ifndef __ORG_W3C_DOM_NAMED_NODE_MAP__
#define __ORG_W3C_DOM_NAMED_NODE_MAP__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

namespace org {
namespace w3c {
namespace dom {

class Node;

/**
Minimal emulation of `org.w3c.dom.NamedNodeMap`: a non-owning view of the
attribute nodes of an element.
*/
class NamedNodeMap {
private:
    /// BORROW: list of the attributes of the node that owns this map; lives as long as it; never
    /// deleted here.
    const java::ArrayList<Node*>* nodesRef;

public:
    /// BORROW: `nodesRef`: list of the attributes of the node that owns this map; never deleted
    /// here.
    explicit NamedNodeMap(const java::ArrayList<Node*>* nodesRef) : nodesRef(nodesRef) {}

    int getLength() const;
    /// BORROW (return): attribute owned by the node of this map, or null; never deleted by the
    /// caller.
    Node* item(int index) const;

    /**
    @param name attribute name
    @return attribute node with given name, or null if not present
    */
    /// BORROW (return): attribute owned by the node of this map, or null; never deleted by the
    /// caller.
    Node* getNamedItem(const java::String& name) const;
};

}
}
}

#endif
