#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"

DialogTreeNode::DialogTreeNode(const java::String& label, const void* identityRef)
    : label(label), identityRef(identityRef)
{
}

const java::String& DialogTreeNode::getLabel() const
{
    return label;
}

const void* DialogTreeNode::getIdentity() const
{
    return identityRef;
}

const java::ArrayList<DialogTreeNode>& DialogTreeNode::getChildren() const
{
    return children;
}

DialogTreeNode& DialogTreeNode::add(const DialogTreeNode& child)
{
    children.add(child);
    return children.get(children.size() - 1);
}

java::String DialogTreeNode::toString() const
{
    return label;
}
