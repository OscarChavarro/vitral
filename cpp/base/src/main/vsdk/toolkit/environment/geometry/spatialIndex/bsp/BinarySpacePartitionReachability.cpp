#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionReachability.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionPortalWalk.h"

BinarySpacePartitionLeafMatrix
BinarySpacePartitionReachability::findReachable(const BinarySpacePartitionTree &tree,
    const BinarySpacePartitionLinks &links, const java::ArrayList<int> &ways, double tolerance)
{
    const int leafCount = tree.getLeafCount();
    const java::ArrayList<_BinarySpacePartitionPortal> portals = listPortals(tree, links, ways);
    const java::ArrayList<java::ArrayList<int>> exits = listExits(portals, leafCount);
    java::ArrayList<BinarySpacePartitionLeafSet> candidates;
    for ( int i = 0; i < portals.size(); i++ ) {
        candidates.add(flood(portals, exits, i, tolerance));
    }
    java::ArrayList<BinarySpacePartitionLeafSet> rows;
    for ( int i = 0; i < leafCount; i++ ) {
        rows.add(BinarySpacePartitionLeafSet(leafCount));
        rows.get(i).add(i);
    }
    const java::ArrayList<int> order = sortByCount(candidates);
    for ( int k = 0; k < order.size(); k++ ) {
        const int i = order.get(k);
        _BinarySpacePartitionPortalWalk walk(portals, exits, candidates, tolerance, leafCount);
        walk.start(i);
        rows.get(portals.get(i).getFromLeaf()).addAll(walk.getReached());
        // What was discarded from this portal is also discarded for the ones before it
        candidates.set(i, walk.getReached());
    }
    BinarySpacePartitionLeafMatrix matrix(leafCount);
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

java::ArrayList<_BinarySpacePartitionPortal>
BinarySpacePartitionReachability::listPortals(const BinarySpacePartitionTree &tree,
    const BinarySpacePartitionLinks &links, const java::ArrayList<int> &ways)
{
    java::ArrayList<_BinarySpacePartitionPortal> portals;
    for ( int i = 0; i < ways.size(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(ways.get(i));
        const InfinitePlane &plane = tree.getPlaneOf(BinarySpacePartitionElement::ofNode(link.getNodeIndex()));
        const double length = plane.getCoefficients().length();
        const Vector3Dd normal = plane.getCoefficients().multiply(1/length);
        const double distance = -plane.getConstantCoefficient()/length;
        portals.add(_BinarySpacePartitionPortal(link.getCorners(), normal.multiply(-1), -distance,
            link.getLeaf(0), link.getLeaf(1)));
        portals.add(_BinarySpacePartitionPortal(link.getCorners(), normal, distance,
            link.getLeaf(1), link.getLeaf(0)));
    }
    return portals;
}

/** The indices of the sets, from the one with the fewest leaves: a counting sort */
java::ArrayList<int>
BinarySpacePartitionReachability::sortByCount(const java::ArrayList<BinarySpacePartitionLeafSet> &sets)
{
    java::ArrayList<java::ArrayList<int>> byCount;
    for ( int i = 0; i < sets.size(); i++ ) {
        const int count = sets.get(i).getCount();
        while ( byCount.size() <= count ) {
            byCount.add(java::ArrayList<int>());
        }
        byCount.get(count).add(i);
    }
    java::ArrayList<int> order;
    for ( int i = 0; i < byCount.size(); i++ ) {
        for ( int j = 0; j < byCount.get(i).size(); j++ ) {
            order.add(byCount.get(i).get(j));
        }
    }
    return order;
}

/** For each leaf, the portals that go out of it */
java::ArrayList<java::ArrayList<int>>
BinarySpacePartitionReachability::listExits(const java::ArrayList<_BinarySpacePartitionPortal> &portals,
    int leafCount)
{
    java::ArrayList<java::ArrayList<int>> exits;
    for ( int i = 0; i < leafCount; i++ ) {
        exits.add(java::ArrayList<int>());
    }
    for ( int i = 0; i < portals.size(); i++ ) {
        exits.get(portals.get(i).getFromLeaf()).add(i);
    }
    return exits;
}

/** The leaves that are after a portal, through others that look to the same side */
BinarySpacePartitionLeafSet
BinarySpacePartitionReachability::flood(const java::ArrayList<_BinarySpacePartitionPortal> &portals,
    const java::ArrayList<java::ArrayList<int>> &exits, int start, double tolerance)
{
    const _BinarySpacePartitionPortal &first = portals.get(start);
    BinarySpacePartitionLeafSet found((int)exits.size());
    java::ArrayList<int> pending;
    found.add(first.getToLeaf());
    pending.add(first.getToLeaf());
    for ( int i = 0; i < pending.size(); i++ ) {
        const java::ArrayList<int> &leafExits = exits.get(pending.get(i));
        for ( int j = 0; j < leafExits.size(); j++ ) {
            const _BinarySpacePartitionPortal &next = portals.get(leafExits.get(j));
            if ( !found.contains(next.getToLeaf()) && first.hasAfter(next.getCorners(), tolerance) &&
                next.hasBefore(first.getCorners(), tolerance) ) {
                found.add(next.getToLeaf());
                pending.add(next.getToLeaf());
            }
        }
    }
    return found;
}
