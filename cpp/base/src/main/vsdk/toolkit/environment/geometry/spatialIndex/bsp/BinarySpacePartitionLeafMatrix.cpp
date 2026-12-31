#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafMatrix.h"

BinarySpacePartitionLeafMatrix::BinarySpacePartitionLeafMatrix(int leafCount): rows(leafCount)
{
    for ( int i = 0; i < leafCount; i++ ) {
        rows.add(BinarySpacePartitionLeafSet(leafCount));
    }
}
