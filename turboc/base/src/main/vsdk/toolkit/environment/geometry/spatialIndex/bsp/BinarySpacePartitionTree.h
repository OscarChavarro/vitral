#ifndef __BSP_TREE__
#define __BSP_TREE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionLeaf.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionNode.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"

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
class BinarySpacePartitionTree {
  public:
    /** Bits of the sides of a plane that a box touches */
    enum { FRONT = 1, BACK = 2 };

  private:
    /// OWN: its planes, deleted in the destructor.
    ArrayList<InfinitePlane *> planes;
    ArrayList<_BinarySpacePartitionNode> nodes;
    ArrayList<_BinarySpacePartitionLeaf> leaves;
    ArrayList<BinarySpacePartitionElement> nodeParents;
    ArrayList<BinarySpacePartitionElement> leafParents;
    BOOLEAN finished;

    void checkNotFinished() const;
    void setParent(const BinarySpacePartitionElement &child, int parentIndex);
    void checkRoots() const;

    // Not copyable: declared and not defined
    BinarySpacePartitionTree(const BinarySpacePartitionTree &other);
    BinarySpacePartitionTree &operator=(const BinarySpacePartitionTree &other);

  public:
    BinarySpacePartitionTree(): finished(FALSE) {}
    ~BinarySpacePartitionTree();

    // Construction. Each one gives the index of what it adds
    /** @throws IllegalStateException if the tree is finished, as the next two */
    int addPlane(const InfinitePlane &plane);
    int addNode(int planeIndex, const BinarySpacePartitionElement &front, const BinarySpacePartitionElement &back,
        const AxisAlignedBoundingBox &bounds);
    int addLeaf(const AxisAlignedBoundingBox &bounds);
    /**
    @throws IllegalArgumentException if there are no leaves, if an index does
    not exist, if a node is the child of two nodes, if the node 0 is not a
    root, or if some nodes are in no tree, because they form a cycle. A
    partition that is rejected cannot be used nor repaired
    */
    void finish();

    int getPlaneCount() const { return (int)planes.size(); }
    int getNodeCount() const { return (int)nodes.size(); }
    int getLeafCount() const { return (int)leaves.size(); }

    // Planes
    const InfinitePlane &getPlane(int index) const { return *planes.get(index); }
    /** The index of the plane that splits a node. Several nodes can have the same one */
    int getPlaneIndexOf(const BinarySpacePartitionElement &node) const {
        return nodes.get(node.getIndex()).getPlaneIndex();
    }
    const InfinitePlane &getPlaneOf(const BinarySpacePartitionElement &node) const {
        return *planes.get(getPlaneIndexOf(node));
    }

    // Structure
    /** The root of the first tree: the node 0, or the leaf 0 if there are no nodes */
    BinarySpacePartitionElement getRoot() const;
    /** @param side 0 for the front of the plane of the node, 1 for its back */
    const BinarySpacePartitionElement &getChild(const BinarySpacePartitionElement &node, int side) const {
        return nodes.get(node.getIndex()).getChild(side);
    }
    /**
    The node above an element, or no element for a root. A leaf that several
    nodes share, as one for all the solid space, has the last of them.
    */
    const BinarySpacePartitionElement &getParent(const BinarySpacePartitionElement &element) const {
        if ( element.isLeaf() ) {
            return leafParents.get(element.getIndex());
        }
        return nodeParents.get(element.getIndex());
    }
    const AxisAlignedBoundingBox &getBounds(const BinarySpacePartitionElement &element) const {
        if ( element.isLeaf() ) {
            return leaves.get(element.getIndex()).getBounds();
        }
        return nodes.get(element.getIndex()).getBounds();
    }

    // Queries
    /** The sides of the plane of a node where a box is: `FRONT`, `BACK`, or both */
    int getSidesOfBox(const BinarySpacePartitionElement &node, const AxisAlignedBoundingBox &box) const {
        const InfinitePlane &plane = getPlaneOf(node);
        const Vector3Dd normal = plane.getCoefficients();
        const double constant = plane.getConstantCoefficient();
        if ( box.isBehindPlane(normal.multiply(-1), -constant) ) {
            return FRONT;
        }
        return box.isBehindPlane(normal, constant) ? BACK : FRONT | BACK;
    }
    /** The index of the leaf of a point, in the branch that starts in `start` */
    int findLeaf(const Vector3Dd &point, const BinarySpacePartitionElement &start) const;
    /** The index of the leaf of a point, in the first tree */
    int findLeaf(const Vector3Dd &point) const { return findLeaf(point, getRoot()); }
};

#endif
