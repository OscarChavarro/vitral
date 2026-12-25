#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeRows.h"

DialogTreeRows::Row::Row() : nodeRef(nullptr), depth(0)
{
}

DialogTreeRows::Row::Row(const DialogTreeNode* nodeRef, int depth) :
    nodeRef(nodeRef), depth(depth)
{
}

const DialogTreeNode* DialogTreeRows::Row::getNode() const
{
    return nodeRef;
}

int DialogTreeRows::Row::getDepth() const
{
    return depth;
}

java::ArrayList<DialogTreeRows::Row> DialogTreeRows::flatten(
    const DialogTreeNode* rootRef,
    const java::TreeSet<const DialogTreeNode*>* expandedRef)
{
    java::ArrayList<Row> rows;

    if ( rootRef != nullptr ) {
        addRows(rootRef, 0, expandedRef, rows);
    }
    return rows;
}

void DialogTreeRows::addRows(
    const DialogTreeNode* nodeRef, int depth,
    const java::TreeSet<const DialogTreeNode*>* expandedRef,
    java::ArrayList<Row>& rows)
{
    const java::ArrayList<DialogTreeNode>& children = nodeRef->getChildren();
    for ( long i = 0; i < children.size(); i++ ) {
        /// BORROW: `get`; valid in this function; never deleted here.
        const DialogTreeNode* childRef = &children.get(i);
        rows.add(Row(childRef, depth));
        if ( expandedRef != nullptr && expandedRef->contains(childRef) ) {
            addRows(childRef, depth + 1, expandedRef, rows);
        }
    }
}
