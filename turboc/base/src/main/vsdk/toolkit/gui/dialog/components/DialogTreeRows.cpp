#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeRows.h"

DialogTreeRows::Row::Row() : nodeRef(NULL), depth(0)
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

ArrayList<DialogTreeRows::Row> DialogTreeRows::flatten(
    const DialogTreeNode* rootRef,
    const TreeSet<const DialogTreeNode*>* expandedRef)
{
    ArrayList<Row> rows;

    if ( rootRef != NULL ) {
        addRows(rootRef, 0, expandedRef, rows);
    }
    return rows;
}

void DialogTreeRows::addRows(
    const DialogTreeNode* nodeRef, int depth,
    const TreeSet<const DialogTreeNode*>* expandedRef,
    ArrayList<Row>& rows)
{
    const ArrayList<DialogTreeNode>& children = nodeRef->getChildren();
    for ( long i = 0; i < children.size(); i++ ) {
        /// BORROW: a member, `get`; valid in this function; never deleted here.
        const DialogTreeNode* childRef = &children.get(i);
        rows.add(Row(childRef, depth));
        if ( expandedRef != NULL && expandedRef->contains(childRef) ) {
            addRows(childRef, depth + 1, expandedRef, rows);
        }
    }
}
