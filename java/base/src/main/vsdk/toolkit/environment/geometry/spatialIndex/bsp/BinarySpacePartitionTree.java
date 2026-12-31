package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;

/**
A binary space partition (BSP): each node splits space with a plane, and each
leaf is a convex cell, the part of space that no plane splits. This class is
the whole interface of the partition: a program names its nodes and leaves
with `BinarySpacePartitionElement`, and never uses the classes that hold them.

It has geometry alone. What a program knows of a node or of a leaf is in tables
of the program, by the index of the element.

The front of a plane is the side its normal points to. As the half-space of
`InfinitePlane` includes its border, a point on a plane is behind it, and a box
that only touches a plane is on the side where the box is.

The same planes and leaves can have several trees, one for each rigid part of a
scene. The root of each one is an element without parent; the first tree starts
in the node 0, and the program keeps the roots of the others.

A leaf can be shared by several nodes, as when a program has only one for all
its solid space. Then it is not a convex cell but their union, and only one of
its nodes is its parent.

To make one, add its planes, nodes and leaves, in any order, and call `finish`.
After it, the tree does not change, and several threads can read it.
*/
public final class BinarySpacePartitionTree {
    /** Bits of the sides of a plane that a box touches */
    public static final int FRONT = 1;
    public static final int BACK = 2;

    private final ArrayList<InfinitePlane> planes;
    private final ArrayList<_BinarySpacePartitionNode> nodes;
    private final ArrayList<_BinarySpacePartitionLeaf> leaves;
    private final ArrayList<BinarySpacePartitionElement> nodeParents;
    private final ArrayList<BinarySpacePartitionElement> leafParents;
    private boolean finished;

    public BinarySpacePartitionTree()
    {
        planes = new ArrayList<>();
        nodes = new ArrayList<>();
        leaves = new ArrayList<>();
        nodeParents = new ArrayList<>();
        leafParents = new ArrayList<>();
        finished = false;
    }

    private void checkNotFinished()
    {
        if ( finished ) {
            throw new IllegalStateException("The binary space partition is finished");
        }
    }

    // Construction. Each one gives the index of what it adds
    /**
    The tree keeps a copy of the plane.
    @throws IllegalStateException if the tree is finished, as the next two
    */
    public int addPlane(InfinitePlane plane)
    {
        checkNotFinished();
        planes.add(new InfinitePlane(plane));
        return getPlaneCount() - 1;
    }

    public int addNode(int planeIndex, BinarySpacePartitionElement front, BinarySpacePartitionElement back,
        AxisAlignedBoundingBox bounds)
    {
        checkNotFinished();
        nodes.add(new _BinarySpacePartitionNode(planeIndex, front, back, bounds));
        nodeParents.add(new BinarySpacePartitionElement());
        return getNodeCount() - 1;
    }

    public int addLeaf(AxisAlignedBoundingBox bounds)
    {
        checkNotFinished();
        leaves.add(new _BinarySpacePartitionLeaf(bounds));
        leafParents.add(new BinarySpacePartitionElement());
        return getLeafCount() - 1;
    }

    /**
    @throws IllegalArgumentException if there are no leaves, if an index does
    not exist, if a node is the child of two nodes, if the node 0 is not a
    root, or if some nodes are in no tree, because they form a cycle. A
    partition that is rejected cannot be used nor repaired
    */
    public void finish()
    {
        checkNotFinished();
        if ( leaves.isEmpty() ) {
            throw new IllegalArgumentException("A binary space partition needs at least one leaf");
        }
        for ( int i = 0; i < getNodeCount(); i++ ) {
            final int planeIndex = nodes.get(i).getPlaneIndex();
            if ( planeIndex < 0 || planeIndex >= getPlaneCount() ) {
                throw new IllegalArgumentException(
                    String.format("The node %d has the plane %d, of %d", i, planeIndex, getPlaneCount()));
            }
            setParent(nodes.get(i).getChild(0), i);
            setParent(nodes.get(i).getChild(1), i);
        }
        checkRoots();
        finished = true;
    }

    private void checkRoots()
    {
        // All the nodes below the ones without a parent: those of a cycle are not
        final ArrayList<Integer> reached = new ArrayList<>(getNodeCount());
        for ( int i = 0; i < getNodeCount(); i++ ) {
            if ( nodeParents.get(i).isNone() ) {
                reached.add(i);
            }
        }
        if ( getNodeCount() > 0 && !nodeParents.get(0).isNone() ) {
            throw new IllegalArgumentException("The node 0 is not the root of a tree");
        }
        for ( int i = 0; i < reached.size(); i++ ) {
            for ( int side = 0; side < 2; side++ ) {
                final BinarySpacePartitionElement child = nodes.get(reached.get(i)).getChild(side);
                if ( child.isNode() ) {
                    reached.add(child.getIndex());
                }
            }
        }
        if ( reached.size() != getNodeCount() ) {
            throw new IllegalArgumentException("Some nodes are in no tree: they form a cycle");
        }
    }

    private void setParent(BinarySpacePartitionElement child, int parentIndex)
    {
        final int count = child.isLeaf() ? getLeafCount() : getNodeCount();
        if ( child.isNone() || child.getIndex() >= count ) {
            throw new IllegalArgumentException(
                String.format("The node %d has a child that does not exist", parentIndex));
        }
        if ( child.isLeaf() ) {
            leafParents.set(child.getIndex(), BinarySpacePartitionElement.ofNode(parentIndex));
            return;
        }
        if ( !getParent(child).isNone() ) {
            throw new IllegalArgumentException(
                String.format("The node %d is the child of two nodes", child.getIndex()));
        }
        nodeParents.set(child.getIndex(), BinarySpacePartitionElement.ofNode(parentIndex));
    }

    public int getPlaneCount()
    {
        return planes.size();
    }

    public int getNodeCount()
    {
        return nodes.size();
    }

    public int getLeafCount()
    {
        return leaves.size();
    }

    // Planes
    /** The plane of the tree itself, as `getPlaneOf`: only to be read */
    public InfinitePlane getPlane(int index)
    {
        return planes.get(index);
    }

    /** The index of the plane that splits a node. Several nodes can have the same one */
    public int getPlaneIndexOf(BinarySpacePartitionElement node)
    {
        return nodes.get(node.getIndex()).getPlaneIndex();
    }

    public InfinitePlane getPlaneOf(BinarySpacePartitionElement node)
    {
        return planes.get(getPlaneIndexOf(node));
    }

    // Structure
    /** The root of the first tree: the node 0, or the leaf 0 if there are no nodes */
    public BinarySpacePartitionElement getRoot()
    {
        return nodes.isEmpty() ? BinarySpacePartitionElement.ofLeaf(0) : BinarySpacePartitionElement.ofNode(0);
    }

    /** @param side 0 for the front of the plane of the node, 1 for its back */
    public BinarySpacePartitionElement getChild(BinarySpacePartitionElement node, int side)
    {
        return nodes.get(node.getIndex()).getChild(side);
    }

    /**
    The node above an element, or no element for a root. A leaf that several
    nodes share, as one for all the solid space, has the last of them.
    */
    public BinarySpacePartitionElement getParent(BinarySpacePartitionElement element)
    {
        return element.isLeaf() ? leafParents.get(element.getIndex()) : nodeParents.get(element.getIndex());
    }

    public AxisAlignedBoundingBox getBounds(BinarySpacePartitionElement element)
    {
        return element.isLeaf() ? leaves.get(element.getIndex()).getBounds() : nodes.get(element.getIndex()).getBounds();
    }

    // Queries
    /** The sides of the plane of a node where a box is: `FRONT`, `BACK`, or both */
    public int getSidesOfBox(BinarySpacePartitionElement node, AxisAlignedBoundingBox box)
    {
        final InfinitePlane plane = getPlaneOf(node);
        final Vector3Dd normal = plane.getCoefficients();
        final double constant = plane.getConstantCoefficient();
        if ( box.isBehindPlane(normal.multiply(-1), -constant) ) {
            return FRONT;
        }
        return box.isBehindPlane(normal, constant) ? BACK : FRONT | BACK;
    }

    /** The index of the leaf of a point, in the branch that starts in `start` */
    public int findLeaf(Vector3Dd point, BinarySpacePartitionElement start)
    {
        BinarySpacePartitionElement element = start;
        while ( !element.isLeaf() ) {
            element = getChild(element, getPlaneOf(element).pointDistance(point) > 0 ? 0 : 1);
        }
        return element.getIndex();
    }

    /** The index of the leaf of a point, in the first tree */
    public int findLeaf(Vector3Dd point)
    {
        return findLeaf(point, getRoot());
    }
}
