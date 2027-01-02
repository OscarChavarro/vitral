//= References:                                                             =
//= [TELL1991] Teller, S.; Sequin, C. "Visibility Preprocessing For       =
//=          Interactive Walkthroughs", SIGGRAPH 1991.                    =

package vsdk.toolkit.environment.geometry.spatialIndex.bsp;

import java.util.ArrayList;

import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

/**
Which leaves of a `BinarySpacePartitionTree` can be joined by a straight line
that only crosses some of its links: the ones that the program gives, as the
open ones. It is the cell to cell visibility of [TELL1991].

From each link, the search goes on through the links after it. Each one is cut by
the planes that separate the two before it from each other: what is out of them is not in any
line through both. When nothing of it is left, no line goes that way.

The result is conservative: a false is a proof that there is no line wider than the
tolerance, and a true only says that it was not discarded. It is symmetric, and
each leaf reaches itself.
Stateless.
*/
public final class BinarySpacePartitionReachability {
    private BinarySpacePartitionReachability()
    {
    }

    /**
    @param ways the indices of the links that can be crossed
    @param tolerance of the cells, as in `BinarySpacePartitionCell`
    */
    public static BinarySpacePartitionLeafMatrix findReachable(BinarySpacePartitionTree tree,
        BinarySpacePartitionLinks links, ArrayList<Integer> ways, double tolerance)
    {
        final int leafCount = tree.getLeafCount();
        final ArrayList<_BinarySpacePartitionPortal> portals = listPortals(tree, links, ways);
        final ArrayList<ArrayList<Integer>> exits = listExits(portals, leafCount);
        final ArrayList<BinarySpacePartitionLeafSet> candidates = new ArrayList<>();
        for ( int i = 0; i < portals.size(); i++ ) {
            candidates.add(flood(portals, exits, i, tolerance));
        }
        final ArrayList<BinarySpacePartitionLeafSet> rows = new ArrayList<>();
        for ( int i = 0; i < leafCount; i++ ) {
            rows.add(new BinarySpacePartitionLeafSet(leafCount));
            rows.get(i).add(i);
        }
        final ArrayList<Integer> order = sortByCount(candidates);
        for ( int k = 0; k < order.size(); k++ ) {
            final int i = order.get(k);
            final _BinarySpacePartitionPortalWalk walk = new _BinarySpacePartitionPortalWalk(portals, exits,
                candidates, tolerance, leafCount);
            walk.start(i);
            rows.get(portals.get(i).fromLeaf()).addAll(walk.getReached());
            // What was discarded from this portal is also discarded for the ones before it
            candidates.set(i, walk.getReached());
        }
        final BinarySpacePartitionLeafMatrix matrix = new BinarySpacePartitionLeafMatrix(leafCount);
        for ( int i = 0; i < leafCount; i++ ) {
            for ( int j = 0; j < leafCount; j++ ) {
                // A line has two directions: one that discards it is enough
                if ( rows.get(i).contains(j) && rows.get(j).contains(i) ) {
                    matrix.add(i, j);
                }
            }
        }
        return matrix;
    }

    private static ArrayList<_BinarySpacePartitionPortal> listPortals(BinarySpacePartitionTree tree,
        BinarySpacePartitionLinks links, ArrayList<Integer> ways)
    {
        final ArrayList<_BinarySpacePartitionPortal> portals = new ArrayList<>();
        for ( int i = 0; i < ways.size(); i++ ) {
            final BinarySpacePartitionLink link = links.getLink(ways.get(i));
            final InfinitePlane plane = tree.getPlaneOf(BinarySpacePartitionElement.ofNode(link.getNodeIndex()));
            final double length = plane.getCoefficients().length();
            final Vector3Dd normal = plane.getCoefficients().multiply(1/length);
            final double distance = -plane.getConstantCoefficient()/length;
            portals.add(new _BinarySpacePartitionPortal(link.getCorners(), normal.multiply(-1), -distance,
                link.getLeaf(0), link.getLeaf(1)));
            portals.add(new _BinarySpacePartitionPortal(link.getCorners(), normal, distance,
                link.getLeaf(1), link.getLeaf(0)));
        }
        return portals;
    }

    /** The indices of the sets, from the one with the fewest leaves: a counting sort */
    private static ArrayList<Integer> sortByCount(ArrayList<BinarySpacePartitionLeafSet> sets)
    {
        final ArrayList<ArrayList<Integer>> byCount = new ArrayList<>();
        for ( int i = 0; i < sets.size(); i++ ) {
            final int count = sets.get(i).getCount();
            while ( byCount.size() <= count ) {
                byCount.add(new ArrayList<>());
            }
            byCount.get(count).add(i);
        }
        final ArrayList<Integer> order = new ArrayList<>();
        for ( int i = 0; i < byCount.size(); i++ ) {
            for ( int j = 0; j < byCount.get(i).size(); j++ ) {
                order.add(byCount.get(i).get(j));
            }
        }
        return order;
    }

    /** For each leaf, the portals that go out of it */
    private static ArrayList<ArrayList<Integer>> listExits(ArrayList<_BinarySpacePartitionPortal> portals,
        int leafCount)
    {
        final ArrayList<ArrayList<Integer>> exits = new ArrayList<>();
        for ( int i = 0; i < leafCount; i++ ) {
            exits.add(new ArrayList<>());
        }
        for ( int i = 0; i < portals.size(); i++ ) {
            exits.get(portals.get(i).fromLeaf()).add(i);
        }
        return exits;
    }

    /** The leaves that are after a portal, through others that look to the same side */
    private static BinarySpacePartitionLeafSet flood(ArrayList<_BinarySpacePartitionPortal> portals,
        ArrayList<ArrayList<Integer>> exits, int start, double tolerance)
    {
        final _BinarySpacePartitionPortal first = portals.get(start);
        final BinarySpacePartitionLeafSet found = new BinarySpacePartitionLeafSet(exits.size());
        final ArrayList<Integer> pending = new ArrayList<>();
        found.add(first.toLeaf());
        pending.add(first.toLeaf());
        for ( int i = 0; i < pending.size(); i++ ) {
            final ArrayList<Integer> leafExits = exits.get(pending.get(i));
            for ( int j = 0; j < leafExits.size(); j++ ) {
                final _BinarySpacePartitionPortal next = portals.get(leafExits.get(j));
                if ( !found.contains(next.toLeaf()) && first.hasAfter(next.corners(), tolerance) &&
                    next.hasBefore(first.corners(), tolerance) ) {
                    found.add(next.toLeaf());
                    pending.add(next.toLeaf());
                }
            }
        }
        return found;
    }
}
