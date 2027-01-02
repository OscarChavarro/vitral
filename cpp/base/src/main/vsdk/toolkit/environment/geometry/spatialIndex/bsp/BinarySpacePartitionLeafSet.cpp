#include "java/lang/IllegalArgumentException.h"
#include "java/util/Objects.h"
#include "vsdk/toolkit/environment/geometry/spatialIndex/bsp/BinarySpacePartitionLeafSet.h"

BinarySpacePartitionLeafSet::BinarySpacePartitionLeafSet(int leafCount): leafCount(leafCount), words((leafCount + 31) >> 5)
{
    for ( int i = 0; i < (leafCount + 31) >> 5; i++ ) {
        words.add(0);
    }
}

int
BinarySpacePartitionLeafSet::getCount() const
{
    int count = 0;
    for ( int i = 0; i < leafCount; i++ ) {
        count += contains(i) ? 1 : 0;
    }
    return count;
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
    checkLeafCount(other);
    for ( long i = 0; i < words.size(); i++ ) {
        words.get(i) |= other.words.get(i);
    }
}

void
BinarySpacePartitionLeafSet::retainAll(const BinarySpacePartitionLeafSet &other)
{
    checkLeafCount(other);
    for ( int i = 0; i < words.size(); i++ ) {
        words.set(i, words.get(i) & other.words.get(i));
    }
}

bool
BinarySpacePartitionLeafSet::containsAll(const BinarySpacePartitionLeafSet &other) const
{
    checkLeafCount(other);
    for ( int i = 0; i < words.size(); i++ ) {
        if ( (other.words.get(i) & ~words.get(i)) != 0 ) {
            return false;
        }
    }
    return true;
}

void
BinarySpacePartitionLeafSet::checkLeafCount(const BinarySpacePartitionLeafSet &other) const
{
    if ( other.leafCount != leafCount ) {
        throw java::IllegalArgumentException("The sets are of trees with another number of leaves");
    }
}
