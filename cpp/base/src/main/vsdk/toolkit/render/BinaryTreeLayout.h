#ifndef __BINARY_TREE_LAYOUT__
#define __BINARY_TREE_LAYOUT__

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
C++ port notes: the colors of the boxes are kept, so that getChildColor gives
a pointer to one of them, valid while the layout lives, or nullptr where Java
gives null; the arrays of numbers are given in a parameter, where Java
returns them.
*/
class BinaryTreeLayout {
public:
    static constexpr double NODE_WIDTH = 44.0;
    static constexpr double NODE_HEIGHT = 22.0;
    static constexpr double LEAF_WIDTH = 34.0;
    static constexpr double LEAF_HEIGHT = 16.0;
    static constexpr double LEVEL_HEIGHT = 48.0;
    static constexpr double GAP = 6.0;
    static constexpr int NO_BOX = -1;

private:
    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    java::ArrayList<int> elements;
    java::ArrayList<bool> leaves;
    java::ArrayList<int> parents;
    java::ArrayList<int> depths;
    java::ArrayList<int> boxOfNode;
    java::ArrayList<double> centers;
    java::ArrayList<int> rightBoxes;
    java::ArrayList<int> leftBoxes;
    java::ArrayList<ColorRgb> colors;

    /**
    The boxes of the tree in the order of the levels, from the root, the left
    child of each node before its right one
    */
    void addBoxes(const BinaryTreeSource& tree);

    static bool exists(const BinaryTreeSource& tree,
                       const BinarySpacePartitionElement& element);

    void add(const BinarySpacePartitionElement& element, int parent, int depth);

    /**
    Lays out the subtree of a box, and gives its contour: for each level from
    the one of the box, the left end and the right end of the subtree,
    relative to the center of the box
    @param offsetsRef receives the center of each child relative to the center of
    its parent
    */
    /// BORROW: `offsetsRef`, `outLeftsRef`, `outRightsRef`: valid during the call; never deleted
    /// here.
    void contourOf(int box, java::ArrayList<double>* offsetsRef,
                   java::ArrayList<double>* outLeftsRef,
                   java::ArrayList<double>* outRightsRef) const;

    /**
    A contour below a box of a half width, which adds the level of the box
    */
    /// BORROW: `outLeftsRef`, `outRightsRef`: valid during the call; never deleted here.
    static void withTop(const java::ArrayList<double>& lefts,
                        const java::ArrayList<double>& rights, double half,
                        java::ArrayList<double>* outLeftsRef,
                        java::ArrayList<double>* outRightsRef);

public:
    /// BORROW: `tree`: valid during the call.
    explicit BinaryTreeLayout(const BinaryTreeSource& tree);

    int getNumberOfBoxes() const;

    /**
    The index of the node or of the leaf, each one among those of its kind
    */
    int getElement(int box) const;

    bool isLeaf(int box) const;

    /**
    The box of the parent node, or NO_BOX for the root
    */
    int getParent(int box) const;

    int getDepth(int box) const;

    /**
    The box of a node, or NO_BOX for a node that the root does not reach
    */
    int getBoxOfNode(int node) const;

    /**
    The first box of a leaf, or NO_BOX for a leaf that is not in the drawing
    */
    int getBoxOfLeaf(int leaf) const;

    /**
    The box of the child at the right (side 0) or at the left (side 1) of a
    box, or NO_BOX
    */
    int getChildBox(int box, int side) const;

    /**
    The center of a box: x from the center of the root, y downwards from it
    */
    double getX(int box) const;

    double getY(int box) const;

    double getWidth(int box) const;

    double getHeight(int box) const;

    const ColorRgb& getColor(int box) const;

    /**
    The color of the box of the child at the right (side 0) or at the left
    (side 1) of a node, or nullptr when the node or its child has no box
    */
    /// BORROW (return): color of the list `colors` of this layout, or null; valid while the layout
    /// lives; never deleted by the caller.
    const ColorRgb* getChildColor(int node, int side) const;

    /**
    The node whose box holds a point of the drawing, or -1 for none (the boxes
    of the leaves give none)
    */
    int pickNode(double x, double y) const;

    /**
    The box, of a node or of a leaf, that holds a point of the drawing, or
    NO_BOX for none
    */
    int pickBox(double x, double y) const;

    /**
    The smallest box of the drawing that holds all the boxes
    @param outBoundsRef receives {minimum x, minimum y, maximum x, maximum y}
    */
    /// BORROW: `outBoundsRef`: valid during the call; never deleted here.
    void calculateBounds(double outBoundsRef[4]) const;

    /**
    The color of the box in a place of the order of the levels: the hue goes
    round by the golden angle from red
    */
    static ColorRgb colorOf(int order);
};

#endif
