#include "java/lang/IllegalArgumentException.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/acoustics/AcousticSpace.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionReachability.h"

int
AcousticSpace::findCell(const Vector3Dd &point) const
{
    const BinarySpacePartitionTree &tree = subdivision->getTree();
    const AxisAlignedBoundingBox &domain = tree.getBounds(tree.getRoot());
    const Vector3Dd fromLowest = point.subtract(domain.getMin());
    const Vector3Dd toHighest = domain.getMax().subtract(point);
    // Written so that a coordinate that is not a number is out
    if ( !(fromLowest.x() >= 0 && fromLowest.y() >= 0 && fromLowest.z() >= 0 &&
        toHighest.x() >= 0 && toHighest.y() >= 0 && toHighest.z() >= 0) ) {
        throw java::IllegalArgumentException(java::String::format(
            "The point (%g, %g, %g) is out of the domain", point.x(), point.y(), point.z()));
    }
    return tree.findLeaf(point);
}

java::ArrayList<int>
AcousticSpace::listAirWays() const
{
    java::ArrayList<int> ways;
    for ( int i = 0; i < links.getLinkCount(); i++ ) {
        const BinarySpacePartitionLink &link = links.getLink(i);
        if ( link.isOpen() && getKind(link.getLeaf(0)) == AcousticCellKind::AIR &&
            getKind(link.getLeaf(1)) == AcousticCellKind::AIR ) {
            ways.add(i);
        }
    }
    return ways;
}

BinarySpacePartitionLeafMatrix
AcousticSpace::findDirectReach() const
{
    return BinarySpacePartitionReachability::findReachable(
        subdivision->getTree(), links, listAirWays(), subdivision->getTolerance());
}
