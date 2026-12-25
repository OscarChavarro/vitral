#ifndef __DIALOG_TREE_ROWS__
#define __DIALOG_TREE_ROWS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "java/util/TreeSet.h"

class DialogTreeNode;

/**
Rows shown by a tree view of `DialogTreeNode`: the children of the root
(which is not shown), each followed by its own rows if it is expanded.
Shared by the tree views of the toolkits that draw their rows themselves
(Xt, GTK 4).

C++ counterpart of Java's `vsdk.toolkit.gui.dialog.components.DialogTreeRows`.
C++ port note: Java's `Set<DialogTreeNode>` is the set of the addresses of
the nodes, as the C++ tree views keep them.
*/
class DialogTreeRows {
public:
    /**
    A shown node and its depth (0 for the children of the root).
    */
    class Row {
    public:
        /// Empty row, only for `ArrayList` storage
        // Only used by ArrayList
        Row();
        /// BORROW: `nodeRef`: kept in attribute `nodeRef` (see its owner); never deleted here.
        Row(const DialogTreeNode* nodeRef, int depth);

        /// BORROW (return): attribute `nodeRef`; never deleted by the caller.
        const DialogTreeNode* getNode() const;
        int getDepth() const;

    private:
        /// BORROW: node of the tree given to build the rows; valid while that tree lives and is not
        /// changed.
        const DialogTreeNode* nodeRef;
        int depth;
    };

    /**
    @param rootRef root of the tree (not shown), or null
    @param expandedRef the expanded nodes, or null
    @return the shown rows, in order
    */
    /// BORROW: `rootRef`, `expandedRef`: valid during the call; never deleted here.
    static ArrayList<Row> flatten(
        const DialogTreeNode* rootRef,
        const TreeSet<const DialogTreeNode*>* expandedRef);

private:
    DialogTreeRows();

    /// BORROW: `nodeRef`, `expandedRef`: valid during the call; never deleted here.
    static void addRows(const DialogTreeNode* nodeRef, int depth,
                        const TreeSet<const DialogTreeNode*>* expandedRef,
                        ArrayList<Row>& rows);
};

#endif
