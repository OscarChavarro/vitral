package vsdk.toolkit.render;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.color.PastelColors;
import vsdk.toolkit.environment.geometry.spatialIndex.bsp.BinarySpacePartitionElement;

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
*/
public class BinaryTreeLayout
{
    public static final double NODE_WIDTH = 44.0;
    public static final double NODE_HEIGHT = 22.0;
    public static final double LEAF_WIDTH = 34.0;
    public static final double LEAF_HEIGHT = 16.0;
    public static final double LEVEL_HEIGHT = 48.0;
    public static final double GAP = 6.0;
    public static final int NO_BOX = -1;

    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    private final ArrayList<Integer> elements;
    private final ArrayList<Boolean> leaves;
    private final ArrayList<Integer> parents;
    private final ArrayList<Integer> depths;
    private final int[] boxOfNode;
    private double[] centers;
    private int[] rightBoxes;
    private int[] leftBoxes;

    /// BORROW: `tree`: valid during the call.
    public BinaryTreeLayout(BinaryTreeSource tree)
    {
        elements = new ArrayList<Integer>();
        leaves = new ArrayList<Boolean>();
        parents = new ArrayList<Integer>();
        depths = new ArrayList<Integer>();
        boxOfNode = new int[tree.getNodeCount()];
        for ( int i = 0; i < boxOfNode.length; i++ ) {
            boxOfNode[i] = NO_BOX;
        }
        centers = new double[0];
        rightBoxes = new int[0];
        leftBoxes = new int[0];
        if ( !exists(tree, tree.getRoot()) ) {
            return;
        }
        addBoxes(tree);
        final double[] offsets = new double[elements.size()];
        contourOf(0, offsets);
        centers = new double[elements.size()];
        for ( int box = 1; box < elements.size(); box++ ) {
            centers[box] = centers[parents.get(box)] + offsets[box];
        }
    }

    /**
    The boxes of the tree in the order of the levels, from the root, the left child of each node before its right one
    */
    private void addBoxes(BinaryTreeSource tree)
    {
        ArrayList<Integer> rights = new ArrayList<Integer>();
        ArrayList<Integer> lefts = new ArrayList<Integer>();
        add(tree.getRoot(), NO_BOX, 0);
        for ( int box = 0; box < elements.size(); box++ ) {
            rights.add(NO_BOX);
            lefts.add(NO_BOX);
            if ( leaves.get(box) ) {
                continue;
            }
            for ( int side = 1; side >= 0; side-- ) {
                final BinarySpacePartitionElement child = tree.getChild(elements.get(box), side);
                if ( !exists(tree, child) || child.isNode() && boxOfNode[child.getIndex()] != NO_BOX ) {
                    continue;
                }
                if ( side == 0 ) {
                    rights.set(box, elements.size());
                }
                else {
                    lefts.set(box, elements.size());
                }
                add(child, box, depths.get(box) + 1);
            }
        }
        rightBoxes = new int[elements.size()];
        leftBoxes = new int[elements.size()];
        for ( int box = 0; box < elements.size(); box++ ) {
            rightBoxes[box] = rights.get(box);
            leftBoxes[box] = lefts.get(box);
        }
    }

    private static boolean exists(BinaryTreeSource tree, BinarySpacePartitionElement element)
    {
        return element.isLeaf() || element.isNode() && element.getIndex() < tree.getNodeCount();
    }

    private void add(BinarySpacePartitionElement element, int parent, int depth)
    {
        if ( element.isNode() ) {
            boxOfNode[element.getIndex()] = elements.size();
        }
        elements.add(element.getIndex());
        leaves.add(element.isLeaf());
        parents.add(parent);
        depths.add(depth);
    }

    /**
    Lays out the subtree of a box, and gives its contour: for each level from the one of the box, the left end and the
    right end of the subtree, relative to the center of the box
    @param offsetsRef receives the center of each child relative to the center of its parent
    */
    /// BORROW: `offsetsRef`: valid during the call.
    private double[][] contourOf(int box, double[] offsetsRef)
    {
        final double half = getWidth(box) / 2.0;
        final int left = leftBoxes[box];
        final int right = rightBoxes[box];
        if ( left == NO_BOX && right == NO_BOX ) {
            return new double[][] {{-half}, {half}};
        }
        if ( left == NO_BOX || right == NO_BOX ) {
            final int only = left == NO_BOX ? right : left;
            offsetsRef[only] = 0.0;
            return withTop(contourOf(only, offsetsRef), half);
        }
        final double[][] leftContour = contourOf(left, offsetsRef);
        final double[][] rightContour = contourOf(right, offsetsRef);
        double distance = 0.0;
        final int common = Math.min(leftContour[0].length, rightContour[0].length);
        for ( int level = 0; level < common; level++ ) {
            distance = Math.max(distance, leftContour[1][level] - rightContour[0][level] + GAP);
        }
        offsetsRef[left] = -distance / 2.0;
        offsetsRef[right] = distance / 2.0;

        final int levels = Math.max(leftContour[0].length, rightContour[0].length);
        final double[][] merged = new double[2][levels];
        for ( int level = 0; level < levels; level++ ) {
            final boolean hasLeft = level < leftContour[0].length;
            final boolean hasRight = level < rightContour[0].length;
            merged[0][level] = hasLeft ? leftContour[0][level] - distance / 2.0 :
                rightContour[0][level] + distance / 2.0;
            merged[1][level] = hasRight ? rightContour[1][level] + distance / 2.0 :
                leftContour[1][level] - distance / 2.0;
        }
        return withTop(merged, half);
    }

    /**
    A contour below a box of a half width, which adds the level of the box
    */
    private static double[][] withTop(double[][] below, double half)
    {
        final int levels = below[0].length + 1;
        final double[][] contour = new double[2][levels];
        contour[0][0] = -half;
        contour[1][0] = half;
        for ( int level = 1; level < levels; level++ ) {
            contour[0][level] = below[0][level - 1];
            contour[1][level] = below[1][level - 1];
        }
        return contour;
    }

    public int getNumberOfBoxes()
    {
        return elements.size();
    }

    /**
    The index of the node or of the leaf, each one among those of its kind
    */
    public int getElement(int box)
    {
        return elements.get(box);
    }

    public boolean isLeaf(int box)
    {
        return leaves.get(box);
    }

    /**
    The box of the parent node, or NO_BOX for the root
    */
    public int getParent(int box)
    {
        return parents.get(box);
    }

    public int getDepth(int box)
    {
        return depths.get(box);
    }

    /**
    The box of a node, or NO_BOX for a node that the root does not reach
    */
    public int getBoxOfNode(int node)
    {
        return node >= 0 && node < boxOfNode.length ? boxOfNode[node] : NO_BOX;
    }

    /**
    The first box of a leaf, or NO_BOX for a leaf that is not in the drawing
    */
    public int getBoxOfLeaf(int leaf)
    {
        for ( int box = 0; box < elements.size(); box++ ) {
            if ( leaves.get(box) && elements.get(box) == leaf ) {
                return box;
            }
        }
        return NO_BOX;
    }

    /**
    The box of the child at the right (side 0) or at the left (side 1) of a box, or NO_BOX
    */
    public int getChildBox(int box, int side)
    {
        return side == 0 ? rightBoxes[box] : leftBoxes[box];
    }

    /**
    The center of a box: x from the center of the root, y downwards from it
    */
    public double getX(int box)
    {
        return centers[box];
    }

    public double getY(int box)
    {
        return depths.get(box) * LEVEL_HEIGHT;
    }

    public double getWidth(int box)
    {
        return leaves.get(box) ? LEAF_WIDTH : NODE_WIDTH;
    }

    public double getHeight(int box)
    {
        return leaves.get(box) ? LEAF_HEIGHT : NODE_HEIGHT;
    }

    public ColorRgb getColor(int box)
    {
        return colorOf(box);
    }

    /**
    The color of the box of the child at the right (side 0) or at the left (side 1) of a node, or null when the node
    or its child has no box
    */
    public ColorRgb getChildColor(int node, int side)
    {
        final int box = getBoxOfNode(node);
        if ( box == NO_BOX || getChildBox(box, side) == NO_BOX ) {
            return null;
        }
        return getColor(getChildBox(box, side));
    }

    /**
    The node whose box holds a point of the drawing, or -1 for none (the boxes of the leaves give none)
    */
    public int pickNode(double x, double y)
    {
        for ( int box = 0; box < elements.size(); box++ ) {
            if ( !leaves.get(box) && Math.abs(x - getX(box)) <= NODE_WIDTH / 2.0 &&
                 Math.abs(y - getY(box)) <= NODE_HEIGHT / 2.0 ) {
                return elements.get(box);
            }
        }
        return -1;
    }

    /**
    The box, of a node or of a leaf, that holds a point of the drawing, or NO_BOX for none
    */
    public int pickBox(double x, double y)
    {
        for ( int box = 0; box < elements.size(); box++ ) {
            if ( Math.abs(x - getX(box)) <= getWidth(box) / 2.0 && Math.abs(y - getY(box)) <= getHeight(box) / 2.0 ) {
                return box;
            }
        }
        return NO_BOX;
    }

    /**
    The smallest box of the drawing that holds all the boxes: {minimum x, minimum y, maximum x, maximum y}
    */
    public double[] calculateBounds()
    {
        if ( elements.isEmpty() ) {
            return new double[] {0.0, 0.0, 0.0, 0.0};
        }
        double[] bounds = new double[] {Double.MAX_VALUE, Double.MAX_VALUE, -Double.MAX_VALUE, -Double.MAX_VALUE};
        for ( int box = 0; box < elements.size(); box++ ) {
            bounds[0] = Math.min(bounds[0], getX(box) - getWidth(box) / 2.0);
            bounds[1] = Math.min(bounds[1], getY(box) - getHeight(box) / 2.0);
            bounds[2] = Math.max(bounds[2], getX(box) + getWidth(box) / 2.0);
            bounds[3] = Math.max(bounds[3], getY(box) + getHeight(box) / 2.0);
        }
        return bounds;
    }

    /**
    The color of the box in a place of the order of the levels: the hue goes round by the golden angle from red
    */
    public static ColorRgb colorOf(int order)
    {
        return PastelColors.colorOf(0.0, order);
    }
}
