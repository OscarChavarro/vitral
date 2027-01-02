#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionSubdivision.h"

BinarySpacePartitionCell
BinarySpacePartitionSubdivision::makeCell(int leaf) const
{
    return BinarySpacePartitionCell::ofElement(*tree, BinarySpacePartitionElement::ofLeaf(leaf), tolerance);
}

int
BinarySpacePartitionSubdivision::getDepth() const
{
    int deepest = 0;
    for ( int i = 0; i < tree->getLeafCount(); i++ ) {
        int depth = 0;
        BinarySpacePartitionElement node = tree->getParent(BinarySpacePartitionElement::ofLeaf(i));
        while ( !node.isNone() ) {
            depth++;
            node = tree->getParent(node);
        }
        deepest = Math::max(deepest, depth);
    }
    return deepest;
}
