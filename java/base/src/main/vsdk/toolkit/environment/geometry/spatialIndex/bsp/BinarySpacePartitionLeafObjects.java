package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.boundingVolumeHierarchy.AxisAlignedBoundingBox;

/**
The objects of a scene that are in each leaf of a `BinarySpacePartitionTree`: a
list for each leaf, with the indices of the objects whose boxes touch it. What
an object is, only the program knows.

An object is in all the leaves that its box touches. The lists are in increasing
order. An empty box is in no leaf. Only the first tree is used.

A leaf that several nodes share, as one for all the solid space, is not one place
but several: each of its nodes has a list of its own, and the one of the leaf is
that of its parent, as in `BinarySpacePartitionCell`.

The lists do not change: when the objects move, the program makes new ones over
the same tree.
Immutable value.
*/
public final class BinarySpacePartitionLeafObjects {
    public static final int NO_LIST = -1;

    private final int objectCount;
    // The objects of all the lists, one list after another, and where each one starts
    private final ArrayList<Integer> objects;
    private final ArrayList<Integer> firstOfList;
    // The list of each side of each node, or `NO_LIST` if there is a node there
    private final ArrayList<Integer> listOfSide;

    /**
    @param boxes six values for each object: its minimum x, y, z and its maximum
    x, y, z, as in the other spatial indices
    */
    public BinarySpacePartitionLeafObjects(BinarySpacePartitionTree tree, ArrayList<Double> boxes)
    {
        objectCount = boxes.size()/6;
        objects = new ArrayList<>();
        firstOfList = new ArrayList<>();
        listOfSide = new ArrayList<>();
        final int listCount = numberLists(tree);
        for ( int i = 0; i <= listCount; i++ ) {
            firstOfList.add(0);
        }

        // Each object with each one of its lists, by object
        final ArrayList<Integer> foundLists = new ArrayList<>();
        final ArrayList<Integer> foundObjects = new ArrayList<>();
        final ArrayList<Integer> pendingNodes = new ArrayList<>();
        final BinarySpacePartitionElement root = tree.getRoot();
        for ( int i = 0; i < objectCount; i++ ) {
            final AxisAlignedBoundingBox box = boxOf(boxes, i);
            if ( isEmpty(box) ) {
                continue;
            }
            if ( root.isNode() ) {
                pendingNodes.add(root.getIndex());
            } else {
                foundLists.add(0);
                foundObjects.add(i);
            }
            while ( !pendingNodes.isEmpty() ) {
                final int index = pendingNodes.remove(pendingNodes.size() - 1);
                final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(index);
                final int sides = tree.getSidesOfBox(node, box);
                for ( int side = 0; side < 2; side++ ) {
                    if ( (sides & (side == 0 ? BinarySpacePartitionTree.FRONT : BinarySpacePartitionTree.BACK)) == 0 ) {
                        continue;
                    }
                    if ( getList(index, side) == NO_LIST ) {
                        pendingNodes.add(tree.getChild(node, side).getIndex());
                    } else {
                        foundLists.add(getList(index, side));
                        foundObjects.add(i);
                    }
                }
            }
        }

        // And now by list, in the same order
        for ( int i = 0; i < foundLists.size(); i++ ) {
            final int end = foundLists.get(i) + 1;
            firstOfList.set(end, firstOfList.get(end) + 1);
            objects.add(0);
        }
        final ArrayList<Integer> next = new ArrayList<>(listCount);
        for ( int i = 0; i < listCount; i++ ) {
            firstOfList.set(i + 1, firstOfList.get(i + 1) + firstOfList.get(i));
            next.add(firstOfList.get(i));
        }
        for ( int i = 0; i < foundLists.size(); i++ ) {
            final int list = foundLists.get(i);
            objects.set(next.get(list), foundObjects.get(i));
            next.set(list, next.get(list) + 1);
        }
    }

    /**
    The box of an object, with a margin for the rounding of its distance to a plane
    */
    private static AxisAlignedBoundingBox boxOf(ArrayList<Double> boxes, int object)
    {
        final double ROUNDING = 1e-14;
        double largest = 0;
        for ( int k = 0; k < 6; k++ ) {
            largest = Math.max(largest, Math.abs(boxes.get(6*object + k)));
        }
        final double margin = ROUNDING*largest;
        final Vector3Dd margins = new Vector3Dd(margin, margin, margin);
        return new AxisAlignedBoundingBox(
            new Vector3Dd(boxes.get(6*object), boxes.get(6*object + 1), boxes.get(6*object + 2)).subtract(margins),
            new Vector3Dd(boxes.get(6*object + 3), boxes.get(6*object + 4), boxes.get(6*object + 5)).add(margins));
    }

    private static boolean isEmpty(AxisAlignedBoundingBox box)
    {
        return box.extent(0) < 0 || box.extent(1) < 0 || box.extent(2) < 0;
    }

    /**
    @return how many lists there are
    */
    private int numberLists(BinarySpacePartitionTree tree)
    {
        int count = tree.getLeafCount();
        for ( int i = 0; i < tree.getNodeCount(); i++ ) {
            final BinarySpacePartitionElement node = BinarySpacePartitionElement.ofNode(i);
            for ( int side = 0; side < 2; side++ ) {
                final BinarySpacePartitionElement child = tree.getChild(node, side);
                final boolean isRepeated = side == 1 && child.equals(tree.getChild(node, 0));
                if ( child.isNode() ) {
                    listOfSide.add(NO_LIST);
                } else if ( tree.getParent(child).equals(node) && !isRepeated ) {
                    listOfSide.add(child.getIndex());
                } else {
                    listOfSide.add(count++);
                }
            }
        }
        return count;
    }

    public int getObjectCount()
    {
        return objectCount;
    }

    /**
    The list of the leaf at a side of a node: the index of the leaf, or another
    number if the parent of the leaf is another node; `NO_LIST` if it is a node
    @param side 0 for the front of its plane, 1 for its back
    */
    public int getList(int node, int side)
    {
        return listOfSide.get(2*node + side);
    }

    /** How many objects are in a list. The one of a leaf has the index of the leaf */
    public int getCount(int list)
    {
        return firstOfList.get(list + 1) - firstOfList.get(list);
    }

    /** @param position from 0 to `getCount(list) - 1` */
    public int getObject(int list, int position)
    {
        return objects.get(firstOfList.get(list) + position);
    }
}
