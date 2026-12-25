#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "java/util/ArrayList.txx"

DialogTreeNode::DialogTreeNode()
    : label(""), identityRef(NULL)
{
}

DialogTreeNode::DialogTreeNode(const String& label, const void* identityRef)
    : label(label), identityRef(identityRef)
{
}

const String& DialogTreeNode::getLabel() const
{
    return label;
}

const void* DialogTreeNode::getIdentity() const
{
    return identityRef;
}

const ArrayList<DialogTreeNode>& DialogTreeNode::getChildren() const
{
    return children;
}

DialogTreeNode& DialogTreeNode::add(const DialogTreeNode& child)
{
    children.add(child);
    return children.get(children.size() - 1);
}

String DialogTreeNode::toString() const
{
    return label;
}
