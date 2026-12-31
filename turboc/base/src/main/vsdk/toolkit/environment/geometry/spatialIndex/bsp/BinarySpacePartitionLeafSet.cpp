#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/IllegalArgumentException.h"
#include "java/util/Objects.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"

BinarySpacePartitionLeafSet::BinarySpacePartitionLeafSet(int leafCount): leafCount(leafCount), words(((long)leafCount + 31) >> 5)
{
    const long wordCount = ((long)leafCount + 31) >> 5;
    for ( long i = 0; i < wordCount; i++ ) {
        words.add(0UL);
    }
}

void
BinarySpacePartitionLeafSet::add(int leaf)
{
    Objects<int>::checkIndex(leaf, leafCount);
    words.get(leaf >> 5) |= 1UL << (leaf & 31);
}

void
BinarySpacePartitionLeafSet::addAll(const BinarySpacePartitionLeafSet &other)
{
    if ( other.leafCount != leafCount ) {
        throw IllegalArgumentException("The sets are of trees with another number of leaves");
    }
    for ( long i = 0; i < words.size(); i++ ) {
        words.get(i) |= other.words.get(i);
    }
}
