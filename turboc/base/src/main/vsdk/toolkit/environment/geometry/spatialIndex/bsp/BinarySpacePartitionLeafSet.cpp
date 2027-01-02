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
    Objects<int>::checkIndex(leaf, leafCount);
    words.get(leaf >> 5) |= 1UL << (leaf & 31);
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
    for ( long i = 0; i < words.size(); i++ ) {
        words.set(i, words.get(i) & other.words.get(i));
    }
}

BOOLEAN
BinarySpacePartitionLeafSet::containsAll(const BinarySpacePartitionLeafSet &other) const
{
    checkLeafCount(other);
    for ( long i = 0; i < words.size(); i++ ) {
        if ( (other.words.get(i) & ~words.get(i)) != 0 ) {
            return FALSE;
        }
    }
    return TRUE;
}

void
BinarySpacePartitionLeafSet::checkLeafCount(const BinarySpacePartitionLeafSet &other) const
{
    if ( other.leafCount != leafCount ) {
        throw IllegalArgumentException("The sets are of trees with another number of leaves");
    }
}
