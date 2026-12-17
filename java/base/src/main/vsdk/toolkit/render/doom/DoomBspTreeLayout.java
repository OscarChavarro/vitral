package vsdk.toolkit.render.doom;

import java.util.ArrayList;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.environment.geometry.doom.DoomBspNode;
import vsdk.toolkit.environment.geometry.doom.DoomBspTree;

/**
The drawing of the BSP of a map of the Doom engine (DoomBspTree) as a binary
tree of boxes, in units of the drawing (a pixel at the scale 1): the box of
the root is at the origin, and each level of the tree goes LEVEL_HEIGHT down
(y grows downwards). A box is a node of the BSP or a leaf, which is a sub
sector that a node has as a child. The left child of a node is drawn at its
left and the right child at its right.

The boxes are packed as the tidy trees of Reingold and Tilford: each subtree
is laid out alone, and the two subtrees of a node are put as near as their
contours allow, level by level, with GAP between them, the node centered over
them. A leaf near the root does not reserve its column in the levels below
it, so the levels of the leaves take the least width that keeps the order.

Each box has a color of its own, a pastel hue that goes round the circle by
the golden angle in the order of the levels (the root first, then its
children from left to right...), so that two siblings differ. The viewers of
the map draw the box of the children of a node (its `rightBounds` and its
`leftBounds`) with the colors of their boxes (getChildColor).
*/
public class DoomBspTreeLayout
{
    public static final double NODE_WIDTH = 44.0;
    public static final double NODE_HEIGHT = 22.0;
    public static final double LEAF_WIDTH = 34.0;
    public static final double LEAF_HEIGHT = 16.0;
    public static final double LEVEL_HEIGHT = 48.0;
    public static final double GAP = 6.0;
    public static final int NO_BOX = -1;
    private static final double GOLDEN_ANGLE = 137.508;
    private static final double SATURATION = 0.65;
    private static final double LIGHTNESS = 0.75;

    // The boxes, in the order of the levels: the index, whether it is a leaf, its parent and where it is
    private final ArrayList<Integer> elements;
    private final ArrayList<Boolean> leaves;
    private final ArrayList<Integer> parents;
    private final ArrayList<Integer> depths;
    private final int[] boxOfNode;
    private double[] centers;
    private int[] rightBoxes;
    private int[] leftBoxes;

    public DoomBspTreeLayout(DoomBspTree tree)
    {
        elements = new ArrayList<Integer>();
        leaves = new ArrayList<Boolean>();
        parents = new ArrayList<Integer>();
        depths = new ArrayList<Integer>();
        boxOfNode = new int[tree.getNumberOfNodes()];
        for ( int i = 0; i < boxOfNode.length; i++ ) {
            boxOfNode[i] = NO_BOX;
        }
        centers = new double[0];
        rightBoxes = new int[0];
        leftBoxes = new int[0];
        if ( tree.getRoot() == DoomBspTree.NO_NODE ) {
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
    private void addBoxes(DoomBspTree tree)
    {
        ArrayList<Integer> rights = new ArrayList<Integer>();
        ArrayList<Integer> lefts = new ArrayList<Integer>();
        add(tree.getRoot(), false, NO_BOX, 0);
        for ( int box = 0; box < elements.size(); box++ ) {
            rights.add(NO_BOX);
            lefts.add(NO_BOX);
            if ( leaves.get(box) ) {
                continue;
            }
            final DoomBspNode node = tree.getNode(elements.get(box));
            for ( int side = 1; side >= 0; side-- ) {
                final int child = node.getChild(side);
                final boolean leaf = DoomBspNode.isLeaf(child);
                final int index = DoomBspNode.indexOf(child);
                if ( !leaf && (index >= tree.getNumberOfNodes() || boxOfNode[index] != NO_BOX) ) {
                    continue;
                }
                if ( side == 0 ) {
                    rights.set(box, elements.size());
                }
                else {
                    lefts.set(box, elements.size());
                }
                add(index, leaf, box, depths.get(box) + 1);
            }
        }
        rightBoxes = new int[elements.size()];
        leftBoxes = new int[elements.size()];
        for ( int box = 0; box < elements.size(); box++ ) {
            rightBoxes[box] = rights.get(box);
            leftBoxes[box] = lefts.get(box);
        }
    }

    private void add(int index, boolean leaf, int parent, int depth)
    {
        if ( !leaf ) {
            boxOfNode[index] = elements.size();
        }
        elements.add(index);
        leaves.add(leaf);
        parents.add(parent);
        depths.add(depth);
    }

    /**
    Lays out the subtree of a box, and gives its contour: for each level from the one of the box, the left end and the
    right end of the subtree, relative to the center of the box
    @param offsets receives the center of each child relative to the center of its parent
    */
    private double[][] contourOf(int box, double[] offsets)
    {
        final double half = getWidth(box) / 2.0;
        final int left = leftBoxes[box];
        final int right = rightBoxes[box];
        if ( left == NO_BOX && right == NO_BOX ) {
            return new double[][] {{-half}, {half}};
        }
        if ( left == NO_BOX || right == NO_BOX ) {
            final int only = left == NO_BOX ? right : left;
            offsets[only] = 0.0;
            return withTop(contourOf(only, offsets), half);
        }
        final double[][] leftContour = contourOf(left, offsets);
        final double[][] rightContour = contourOf(right, offsets);
        double distance = 0.0;
        final int common = Math.min(leftContour[0].length, rightContour[0].length);
        for ( int level = 0; level < common; level++ ) {
            distance = Math.max(distance, leftContour[1][level] - rightContour[0][level] + GAP);
        }
        offsets[left] = -distance / 2.0;
        offsets[right] = distance / 2.0;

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
    The index of the node, or of the sub sector for a leaf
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
    The box of a leaf (a sub sector), or NO_BOX for a leaf that no node of the drawing names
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
    The box of the right child (side 0) or of the left child (side 1) of a box, or NO_BOX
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
    The color of the box of the right child (side 0) or of the left child (side 1) of a node, or null when the node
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
        final double hue = (order * GOLDEN_ANGLE) % 360.0 / 360.0;
        final double q = LIGHTNESS < 0.5 ? LIGHTNESS * (1.0 + SATURATION) :
            LIGHTNESS + SATURATION - LIGHTNESS * SATURATION;
        final double p = 2.0 * LIGHTNESS - q;
        return new ColorRgb(channel(p, q, hue + 1.0 / 3.0), channel(p, q, hue), channel(p, q, hue - 1.0 / 3.0));
    }

    private static double channel(double p, double q, double hue)
    {
        double t = hue;
        if ( t < 0.0 ) {
            t += 1.0;
        }
        if ( t > 1.0 ) {
            t -= 1.0;
        }
        if ( t < 1.0 / 6.0 ) {
            return p + (q - p) * 6.0 * t;
        }
        if ( t < 1.0 / 2.0 ) {
            return q;
        }
        if ( t < 2.0 / 3.0 ) {
            return p + (q - p) * (2.0 / 3.0 - t) * 6.0;
        }
        return p;
    }
}
