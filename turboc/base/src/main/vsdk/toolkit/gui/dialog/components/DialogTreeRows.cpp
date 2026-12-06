#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "java/util/TreeSet.txx"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeNode.h"
#include "vsdk/toolkit/gui/dialog/components/DialogTreeRows.h"

DialogTreeRows::Row::Row() : node(NULL), depth(0)
{
}

DialogTreeRows::Row::Row(const DialogTreeNode* node, int depth) :
    node(node), depth(depth)
{
}

const DialogTreeNode* DialogTreeRows::Row::getNode() const
{
    return node;
}

int DialogTreeRows::Row::getDepth() const
{
    return depth;
}

ArrayList<DialogTreeRows::Row> DialogTreeRows::flatten(
    const DialogTreeNode* root,
    const TreeSet<const DialogTreeNode*>* expanded)
{
    ArrayList<Row> rows;

    if ( root != NULL ) {
        addRows(root, 0, expanded, rows);
    }
    return rows;
}

void DialogTreeRows::addRows(
    const DialogTreeNode* node, int depth,
    const TreeSet<const DialogTreeNode*>* expanded,
    ArrayList<Row>& rows)
{
    const ArrayList<DialogTreeNode>& children = node->getChildren();
    for ( long i = 0; i < children.size(); i++ ) {
        const DialogTreeNode* child = &children.get(i);
        rows.add(Row(child, depth));
        if ( expanded != NULL && expanded->contains(child) ) {
            addRows(child, depth + 1, expanded, rows);
        }
    }
}
