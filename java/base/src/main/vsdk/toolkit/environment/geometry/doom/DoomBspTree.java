package vsdk.toolkit.environment.geometry.doom;

import java.util.ArrayList;

/**
The nodes of the BSP of a map arranged as a binary tree: the children of a
node (`DoomBspNode.getRightChild` and `getLeftChild`) are indexes, of another
node or, with `DoomBspNode.LEAF_FLAG`, of a leaf (a sub sector). The root is
the only node that no node names as its child; the node builders write it
last, and the engine starts there (`R_RenderBSPNode(numnodes - 1)`).

A child that names a node out of the list, or a node named by two parents,
does not change the parents already found; a list without a single root has
none (NO_NODE).
*/
public class DoomBspTree
{
    public static final int NO_NODE = -1;

    private final ArrayList<DoomBspNode> nodes;
    private final int[] parents;
    private final int root;

    public DoomBspTree(ArrayList<DoomBspNode> inNodes)
    {
        nodes = new ArrayList<DoomBspNode>(inNodes);
        parents = new int[nodes.size()];
        for ( int i = 0; i < parents.length; i++ ) {
            parents[i] = NO_NODE;
        }
        for ( int i = 0; i < nodes.size(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final int child = getChildNode(i, side);
                if ( child != NO_NODE && child != i && parents[child] == NO_NODE ) {
                    parents[child] = i;
                }
            }
        }
        int found = NO_NODE;
        int orphans = 0;
        for ( int i = 0; i < parents.length; i++ ) {
            if ( parents[i] == NO_NODE ) {
                found = i;
                orphans++;
            }
        }
        root = orphans == 1 ? found : NO_NODE;
    }

    public int getNumberOfNodes()
    {
        return nodes.size();
    }

    public DoomBspNode getNode(int index)
    {
        return nodes.get(index);
    }

    /**
    The index of the root node, or NO_NODE when there is no single root (a map with one leaf has no nodes)
    */
    public int getRoot()
    {
        return root;
    }

    /**
    The index of the node that has a node as its child, or NO_NODE for the root
    */
    public int getParent(int index)
    {
        return parents[index];
    }

    /**
    The index of the node that is the right child (side 0) or the left child (side 1) of a node, or NO_NODE when that
    child is a leaf or names no node of the list
    */
    public int getChildNode(int index, int side)
    {
        final int child = nodes.get(index).getChild(side);
        if ( DoomBspNode.isLeaf(child) || child >= nodes.size() ) {
            return NO_NODE;
        }
        return child;
    }

    /**
    The index of the node that has a leaf (a sub sector) as its child, or NO_NODE when no node names it (a map with a
    single leaf has no nodes)
    */
    public int getLeafParent(int leaf)
    {
        for ( int i = 0; i < nodes.size(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final int child = nodes.get(i).getChild(side);
                if ( DoomBspNode.isLeaf(child) && DoomBspNode.indexOf(child) == leaf ) {
                    return i;
                }
            }
        }
        return NO_NODE;
    }

    /**
    The number of nodes from the root down to a node: 0 for the root, or -1 for a node that the root does not reach
    */
    public int getDepth(int index)
    {
        int depth = 0;
        int node = index;
        while ( parents[node] != NO_NODE && depth <= nodes.size() ) {
            node = parents[node];
            depth++;
        }
        return node == root && depth <= nodes.size() ? depth : -1;
    }

    /**
    The nodes of the subtree of a node, the node first and then the nodes of its right child and of its left child, each
    one once
    */
    public ArrayList<Integer> getSubtreeNodes(int index)
    {
        ArrayList<Integer> found = new ArrayList<Integer>();
        ArrayList<Integer> leaves = new ArrayList<Integer>();
        walkSubtree(index, found, leaves);
        return found;
    }

    /**
    The leaves (sub sectors) of the subtree of a node, each one once: those of a node, the right one first, before those
    of its children
    */
    public ArrayList<Integer> getSubtreeLeaves(int index)
    {
        ArrayList<Integer> found = new ArrayList<Integer>();
        ArrayList<Integer> leaves = new ArrayList<Integer>();
        walkSubtree(index, found, leaves);
        return leaves;
    }

    private void walkSubtree(int index, ArrayList<Integer> found, ArrayList<Integer> leaves)
    {
        boolean[] visited = new boolean[nodes.size()];
        ArrayList<Integer> pending = new ArrayList<Integer>();
        pending.add(index);
        while ( !pending.isEmpty() ) {
            final int node = pending.remove(pending.size() - 1);
            if ( node < 0 || node >= nodes.size() || visited[node] ) {
                continue;
            }
            visited[node] = true;
            found.add(node);
            for ( int side = 0; side < 2; side++ ) {
                final int child = nodes.get(node).getChild(side);
                if ( DoomBspNode.isLeaf(child) ) {
                    leaves.add(DoomBspNode.indexOf(child));
                }
            }
            // The left child is pushed first, so that the right one is walked first
            for ( int side = 1; side >= 0; side-- ) {
                final int child = nodes.get(node).getChild(side);
                if ( !DoomBspNode.isLeaf(child) ) {
                    pending.add(child);
                }
            }
        }
    }
}
