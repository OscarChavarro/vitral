package vsdk.toolkit.gui.dialog.components;

// Java basic classes
import java.util.ArrayList;
import java.util.List;
import java.util.Set;

/**
Rows shown by a tree view drawn by its host (the Xt and GTK 4 tree views; a
Swing `JTree` keeps its own rows): the children of the root, depth first,
each followed by the rows of its children when it is expanded.
*/
public final class DialogTreeRows
{
    /**
    A shown node and its depth (0 for the children of the root).
    */
    public static final class Row
    {
        /// BORROW: node of the tree given to build the rows; valid while that tree lives and is not
        /// changed.
        private final DialogTreeNode nodeRef;
        private final int depth;

        /// BORROW: `nodeRef`: kept in attribute `nodeRef` (see its owner).
        public Row(DialogTreeNode nodeRef, int depth)
        {
            this.nodeRef = nodeRef;
            this.depth = depth;
        }

        /// BORROW (return): attribute `nodeRef`.
        public DialogTreeNode getNode()
        {
            return nodeRef;
        }

        public int getDepth()
        {
            return depth;
        }
    }

    private DialogTreeRows()
    {
    }

    /**
    @param rootRef root of the tree (not shown), or null
    @param expandedRef the expanded nodes
    @return the shown rows, in order
    */
    /// BORROW: `rootRef`, `expandedRef`: valid during the call.
    public static List<Row> flatten(DialogTreeNode rootRef,
                                    Set<DialogTreeNode> expandedRef)
    {
        ArrayList<Row> rows = new ArrayList<Row>();

        if ( rootRef != null ) {
            addRows(rootRef, 0, expandedRef, rows);
        }
        return rows;
    }

    /// BORROW: `nodeRef`, `expandedRef`: valid during the call.
    private static void addRows(DialogTreeNode nodeRef, int depth,
                                Set<DialogTreeNode> expandedRef,
                                ArrayList<Row> rows)
    {
        /// BORROW: `get`; valid in this method.
        for ( DialogTreeNode childRef : nodeRef.getChildren() ) {
            rows.add(new Row(childRef, depth));
            if ( expandedRef != null && expandedRef.contains(childRef) ) {
                addRows(childRef, depth + 1, expandedRef, rows);
            }
        }
    }
}
