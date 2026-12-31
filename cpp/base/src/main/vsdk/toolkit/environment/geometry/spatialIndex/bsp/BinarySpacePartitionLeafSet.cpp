#include "java/lang/IllegalArgumentException.h"
#include "java/util/Objects.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"

BinarySpacePartitionLeafSet::BinarySpacePartitionLeafSet(int leafCount): leafCount(leafCount), words((leafCount + 31) >> 5)
{
    for ( int i = 0; i < (leafCount + 31) >> 5; i++ ) {
        words.add(0);
    }
}

void
BinarySpacePartitionLeafSet::add(int leaf)
{
    java::Objects::checkIndex(leaf, leafCount);
    words.get(leaf >> 5) |= (int)(1u << (leaf & 31));
}

void
BinarySpacePartitionLeafSet::addAll(const BinarySpacePartitionLeafSet &other)
{
    if ( other.leafCount != leafCount ) {
        throw java::IllegalArgumentException("The sets are of trees with another number of leaves");
    }
    for ( long i = 0; i < words.size(); i++ ) {
        words.get(i) |= other.words.get(i);
    }
}
