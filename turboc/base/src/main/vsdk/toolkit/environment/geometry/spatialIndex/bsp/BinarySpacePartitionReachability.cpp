#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionReachability.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/_BinarySpacePartitionPortalWalk.h"

BinarySpacePartitionLeafMatrix
BinarySpacePartitionReachability::findReachable(const BinarySpacePartitionTree &tree,
    const BinarySpacePartitionLinks &links, const ArrayList<int> &ways, double tolerance)
{
    const int leafCount = tree.getLeafCount();
    const ArrayList<_BinarySpacePartitionPortal> portals = listPortals(tree, links, ways);
    const ArrayList<ArrayList<int> > exits = listExits(portals, leafCount);
    ArrayList<BinarySpacePartitionLeafSet> candidates;
    int i;
    for ( i = 0; i < portals.size(); i++ ) {
        candidates.add(flood(portals, exits, i, tolerance));
    }
    ArrayList<BinarySpacePartitionLeafSet> rows;
    for ( i = 0; i < leafCount; i++ ) {
        rows.add(BinarySpacePartitionLeafSet(leafCount));
        rows.get(i).add(i);
    }
    const ArrayList<int> order = sortByCount(candidates);
    for ( int k = 0; k < order.size(); k++ ) {
        const int i = order.get(k);
        _BinarySpacePartitionPortalWalk walk(portals, exits, candidates, tolerance, leafCount);
        walk.start(i);
        rows.get(portals.get(i).getFromLeaf()).addAll(walk.getReached());
        // What was discarded from this portal is also discarded for the ones before it
        candidates.set(i, walk.getReached());
    }
    BinarySpacePartitionLeafMatrix matrix(leafCount);
    for ( i = 0; i < leafCount; i++ ) {
        for ( int j = 0; j < leafCount; j++ ) {
            // A line has two directions: one that discards it is enough
            if ( rows.get(i).contains(j) && rows.get(j).contains(i) ) {
                matrix.add(i, j);
            }
        }
    }
    return matrix;
}

ArrayList<_BinarySpacePartitionPortal>
BinarySpacePartitionReachability::listPortals(const BinarySpacePartitionTree &tree,
    const BinarySpacePartitionLinks &links, const ArrayList<int> &ways)
{
    ArrayList<_BinarySpacePartitionPortal> portals;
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
ArrayList<int>
BinarySpacePartitionReachability::sortByCount(const ArrayList<BinarySpacePartitionLeafSet> &sets)
{
    ArrayList<ArrayList<int> > byCount;
    int i;
    for ( i = 0; i < sets.size(); i++ ) {
        const int count = sets.get(i).getCount();
        while ( byCount.size() <= count ) {
            byCount.add(ArrayList<int>());
        }
        byCount.get(count).add(i);
    }
    ArrayList<int> order;
    for ( i = 0; i < byCount.size(); i++ ) {
        for ( int j = 0; j < byCount.get(i).size(); j++ ) {
            order.add(byCount.get(i).get(j));
        }
    }
    return order;
}

/** For each leaf, the portals that go out of it */
ArrayList<ArrayList<int> >
BinarySpacePartitionReachability::listExits(const ArrayList<_BinarySpacePartitionPortal> &portals,
    int leafCount)
{
    ArrayList<ArrayList<int> > exits;
    int i;
    for ( i = 0; i < leafCount; i++ ) {
        exits.add(ArrayList<int>());
    }
    for ( i = 0; i < portals.size(); i++ ) {
        exits.get(portals.get(i).getFromLeaf()).add(i);
    }
    return exits;
}

/** The leaves that are after a portal, through others that look to the same side */
BinarySpacePartitionLeafSet
BinarySpacePartitionReachability::flood(const ArrayList<_BinarySpacePartitionPortal> &portals,
    const ArrayList<ArrayList<int> > &exits, int start, double tolerance)
{
    const _BinarySpacePartitionPortal &first = portals.get(start);
    BinarySpacePartitionLeafSet found((int)exits.size());
    ArrayList<int> pending;
    found.add(first.getToLeaf());
    pending.add(first.getToLeaf());
    for ( int i = 0; i < pending.size(); i++ ) {
        const ArrayList<int> &leafExits = exits.get(pending.get(i));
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
