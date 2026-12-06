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
        private final DialogTreeNode node;
        private final int depth;

        public Row(DialogTreeNode node, int depth)
        {
            this.node = node;
            this.depth = depth;
        }

        public DialogTreeNode getNode()
        {
            return node;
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
    @param root root of the tree (not shown), or null
    @param expanded the expanded nodes
    @return the shown rows, in order
    */
    public static List<Row> flatten(DialogTreeNode root,
                                    Set<DialogTreeNode> expanded)
    {
        ArrayList<Row> rows = new ArrayList<Row>();

        if ( root != null ) {
            addRows(root, 0, expanded, rows);
        }
        return rows;
    }

    private static void addRows(DialogTreeNode node, int depth,
                                Set<DialogTreeNode> expanded,
                                ArrayList<Row> rows)
    {
        for ( DialogTreeNode child : node.getChildren() ) {
            rows.add(new Row(child, depth));
            if ( expanded != null && expanded.contains(child) ) {
                addRows(child, depth + 1, expanded, rows);
            }
        }
    }
}
