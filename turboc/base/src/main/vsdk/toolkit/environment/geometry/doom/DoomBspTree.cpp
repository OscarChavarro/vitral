#include "vsdk/toolkit/environment/geometry/doom/DoomBspTree.h"

DoomBspTree::DoomBspTree(const ArrayList<DoomBspNode> &inNodes)
    : nodes(inNodes), parents(), root(NO_NODE)
{
    long i;
    long side;
    long found = NO_NODE;
    long orphans = 0;

    for (i = 0; i < nodes.size(); i++)
    {
        parents.add(NO_NODE);
    }
    for (i = 0; i < nodes.size(); i++)
    {
        for (side = 0; side < 2; side++)
        {
            const long child = getChildNode(i, side);
            if (child != NO_NODE && child != i && parents.get(child) == NO_NODE)
            {
                parents.set(child, i);
            }
        }
    }
    for (i = 0; i < parents.size(); i++)
    {
        if (parents.get(i) == NO_NODE)
        {
            found = i;
            orphans++;
        }
    }
    root = orphans == 1 ? found : (long)NO_NODE;
}

long DoomBspTree::getChildNode(long index, long side) const
{
    const long child = nodes.get(index).getChild(side);

    if (DoomBspNode::isLeaf(child) || child >= nodes.size())
    {
        return NO_NODE;
    }
    return child;
}

long DoomBspTree::getLeafParent(long leaf) const
{
    long i;
    long side;

    for (i = 0; i < nodes.size(); i++)
    {
        for (side = 0; side < 2; side++)
        {
            const long child = nodes.get(i).getChild(side);
            if (DoomBspNode::isLeaf(child) && DoomBspNode::indexOf(child) == leaf)
            {
                return i;
            }
        }
    }
    return NO_NODE;
}

long DoomBspTree::getDepth(long index) const
{
    long depth = 0;
    long node = index;

    while (parents.get(node) != NO_NODE && depth <= nodes.size())
    {
        node = parents.get(node);
        depth++;
    }
    return node == root && depth <= nodes.size() ? depth : -1;
}

ArrayList<long> DoomBspTree::getSubtreeNodes(long index) const
{
    ArrayList<long> found;
    ArrayList<long> leaves;

    walkSubtree(index, &found, &leaves);
    return found;
}

ArrayList<long> DoomBspTree::getSubtreeLeaves(long index) const
{
    ArrayList<long> found;
    ArrayList<long> leaves;

    walkSubtree(index, &found, &leaves);
    return leaves;
}

void DoomBspTree::walkSubtree(long index, ArrayList<long> *foundRef, ArrayList<long> *leavesRef) const
{
    long i;
    long side;
    ArrayList<BOOLEAN> visited;
    // C++ port note: a stack of its own height, as remove(long) of a list of long is ambiguous
    ArrayList<long> pending;
    long pendingCount = 0;

    for (i = 0; i < nodes.size(); i++)
    {
        visited.add(FALSE);
    }
    pending.add(index);
    pendingCount = 1;
    while (pendingCount > 0)
    {
        pendingCount--;
        const long node = pending.get(pendingCount);
        if (node < 0 || node >= nodes.size() || visited.get(node))
        {
            continue;
        }
        visited.set(node, TRUE);
        foundRef->add(node);
        for (side = 0; side < 2; side++)
        {
            const long child = nodes.get(node).getChild(side);
            if (DoomBspNode::isLeaf(child))
            {
                leavesRef->add(DoomBspNode::indexOf(child));
            }
        }
        // The left child is pushed first, so that the right one is walked first
        for (side = 1; side >= 0; side--)
        {
            const long child = nodes.get(node).getChild(side);
            if (!DoomBspNode::isLeaf(child))
            {
                if (pendingCount < pending.size())
                {
                    pending.set(pendingCount, child);
                }
                else
                {
                    pending.add(child);
                }
                pendingCount++;
            }
        }
    }
}
