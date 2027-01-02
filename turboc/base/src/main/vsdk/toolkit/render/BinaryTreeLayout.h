#ifndef __BINARY_TREE_LAYOUT__
#define __BINARY_TREE_LAYOUT__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"

class BinarySpacePartitionElement;
class BinaryTreeSource;

/**
The drawing of a binary space partition (BSP) as a binary tree of boxes, in
units of the drawing (a pixel at the scale 1): the box of the root is at the
origin, and each level of the tree goes LEVEL_HEIGHT down (y grows downwards).
A box is a node of the BSP or a leaf. The child of the side 1 of a node is
drawn at its left and the one of the side 0 at its right (BinaryTreeSource).
A leaf that several nodes share has a box under each one. A child that does
not exist, or a node that already has a box, is left out.

The boxes are packed as the tidy trees of Reingold and Tilford: each subtree
is laid out alone, and the two subtrees of a node are put as near as their
contours allow, level by level, with GAP between them, the node centered over
them. A leaf near the root does not reserve its column in the levels below
it, so the levels of the leaves take the least width that keeps the order.

Each box has a color of its own, a pastel hue that goes round the circle by
the golden angle in the order of the levels (the root first, then its
children from left to right...), so that two siblings differ. A viewer of the
space can draw the children of a node with the colors of their boxes
(getChildColor).

C++ port of Java's `vsdk.toolkit.render.BinaryTreeLayout`.
C++ port notes: a contour is two lists (the left ends and the right ends of
its levels) instead of an array of two arrays; getChildColor and
calculateBounds give their results in parameters.
*/
class BinaryTreeLayout
{
  public:
    static const double NODE_WIDTH;
    static const double NODE_HEIGHT;
    static const double LEAF_WIDTH;
    static const double LEAF_HEIGHT;
    static const double LEVEL_HEIGHT;
    static const double GAP;
    enum { NO_BOX = -1 };

  private:

    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    ArrayList<long> elements;
    ArrayList<BOOLEAN> leaves;
    ArrayList<long> parents;
    ArrayList<long> depths;
    ArrayList<long> boxOfNode;
    ArrayList<double> centers;
    ArrayList<long> rightBoxes;
    ArrayList<long> leftBoxes;

    /**
    The boxes of the tree in the order of the levels, from the root, the left child of each node before its right one
    */
    void addBoxes(const BinaryTreeSource &tree);

    static BOOLEAN exists(const BinaryTreeSource &tree, const BinarySpacePartitionElement &element);

    void add(const BinarySpacePartitionElement &element, long parent, long depth);

    /**
    Lays out the subtree of a box, and gives its contour: for each level from the one of the box, the left end and the
    right end of the subtree, relative to the center of the box
    @param offsetsRef receives the center of each child relative to the center of its parent
    */
    /// BORROW: `offsetsRef`, `outLeftsRef`, `outRightsRef`: valid during the call; never deleted
    /// here.
    void contourOf(long box, ArrayList<double> *offsetsRef, ArrayList<double> *outLeftsRef,
                   ArrayList<double> *outRightsRef) const;

    /**
    A contour below a box of a half width, which adds the level of the box
    */
    /// BORROW: `outLeftsRef`, `outRightsRef`: valid during the call; never deleted here.
    static void withTop(const ArrayList<double> &belowLefts, const ArrayList<double> &belowRights, double half,
                        ArrayList<double> *outLeftsRef, ArrayList<double> *outRightsRef);

  public:
    /// BORROW: `tree`: valid during the call; never deleted here.
    explicit BinaryTreeLayout(const BinaryTreeSource &tree);

    long getNumberOfBoxes() const;

    /**
    The index of the node or of the leaf, each one among those of its kind
    */
    long getElement(long box) const;

    BOOLEAN isLeaf(long box) const;

    /**
    The box of the parent node, or NO_BOX for the root
    */
    long getParent(long box) const;

    long getDepth(long box) const;

    /**
    The box of a node, or NO_BOX for a node that the root does not reach
    */
    long getBoxOfNode(long node) const;

    /**
    The first box of a leaf, or NO_BOX for a leaf that is not in the drawing
    */
    long getBoxOfLeaf(long leaf) const;

    /**
    The box of the child at the right (side 0) or at the left (side 1) of a box, or NO_BOX
    */
    long getChildBox(long box, long side) const;

    /**
    The center of a box: x from the center of the root, y downwards from it
    */
    double getX(long box) const;

    double getY(long box) const;
    double getWidth(long box) const;
    double getHeight(long box) const;
    ColorRgb getColor(long box) const;

    /**
    The color of the box of the child at the right (side 0) or at the left (side 1) of a node
    @param outColorRef receives the color
    @return FALSE, where Java gives null, when the node or its child has no box
    */
    /// BORROW: `outColorRef`: valid during the call; never deleted here.
    BOOLEAN getChildColor(long node, long side, ColorRgb *outColorRef) const;

    /**
    The node whose box holds a point of the drawing, or -1 for none (the boxes of the leaves give none)
    */
    long pickNode(double x, double y) const;

    /**
    The box, of a node or of a leaf, that holds a point of the drawing, or NO_BOX for none
    */
    long pickBox(double x, double y) const;

    /**
    The smallest box of the drawing that holds all the boxes
    @param outBoundsRef receives {minimum x, minimum y, maximum x, maximum y}
    */
    /// BORROW: `outBoundsRef`: valid during the call; never deleted here.
    void calculateBounds(double *outBoundsRef) const;

    /**
    The color of the box in a place of the order of the levels: the hue goes round by the golden angle from red
    */
    static ColorRgb colorOf(long order);
};

#endif
