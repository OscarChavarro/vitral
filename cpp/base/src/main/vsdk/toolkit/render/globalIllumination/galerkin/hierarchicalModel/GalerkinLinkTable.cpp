#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/Interaction.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinLinkTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinLinkTable::GalerkinLinkTable(
    int inCoefficientsPerLink,
    const GalerkinElementTable *inElementsRef,
    ArrayAllocator *inAllocatorRef):
    coefficientsPerLink(inCoefficientsPerLink),
    elementsRef(inElementsRef),
    allocatorRef(inAllocatorRef),
    chunks(new Chunk *[MAXIMUM_CHUNKS]()),
    isolationBefore(),
    rowCount(0),
    freeRows(),
    lock(),
    isolationAfter()
{
}

GalerkinLinkTable::~GalerkinLinkTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != nullptr; i++ ) {
        delete[] chunks[i]->links;
        delete chunks[i];
    }
    delete[] chunks;
}

int
GalerkinLinkTable::getFirstMissingChunk() const {
    int chunkIndex = (rowCount + CHUNK_SIZE - 1) >> CHUNK_BITS;
    while ( chunkIndex < MAXIMUM_CHUNKS && chunks[chunkIndex] != nullptr ) {
        chunkIndex++;
    }
    return chunkIndex;
}

int
GalerkinLinkTable::getChunksFor(const long int count) const {
    const long int lastRow = rowCount + java::Math::max(count - freeRows.size(), 0L);
    return static_cast<int>(java::Math::min((lastRow + CHUNK_SIZE - 1) >> CHUNK_BITS, static_cast<long int>(MAXIMUM_CHUNKS)));
}

void
GalerkinLinkTable::createChunk(const int chunkIndex) {
    /// OWN: new chunk; ownership passes to `chunks`; deleted in the destructor of the
    /// table.
    Chunk *newChunk = new Chunk();
    allocatorRef->allocateInt32(newChunk->receiver, CHUNK_SIZE);
    allocatorRef->allocateInt32(newChunk->source, CHUNK_SIZE);
    allocatorRef->allocateFloat64(newChunk->coefficients, static_cast<long int>(CHUNK_SIZE) * coefficientsPerLink);
    allocatorRef->allocateFloat64(newChunk->deltaK, CHUNK_SIZE);
    allocatorRef->allocateUint8(newChunk->visibility, CHUNK_SIZE);
    allocatorRef->allocateUint8(newChunk->receiverBasisSize, CHUNK_SIZE);
    allocatorRef->allocateUint8(newChunk->sourceBasisSize, CHUNK_SIZE);
    allocatorRef->allocateUint8(newChunk->receiverCubatureSize, CHUNK_SIZE);
    newChunk->receiverCellsRef = ArrayListStorage::data(newChunk->receiver);
    newChunk->sourceCellsRef = ArrayListStorage::data(newChunk->source);
    newChunk->coefficientCellsRef = ArrayListStorage::data(newChunk->coefficients);
    newChunk->deltaKCellsRef = ArrayListStorage::data(newChunk->deltaK);
    newChunk->visibilityCellsRef = ArrayListStorage::data(newChunk->visibility);
    newChunk->receiverBasisSizeCellsRef = ArrayListStorage::data(newChunk->receiverBasisSize);
    newChunk->sourceBasisSizeCellsRef = ArrayListStorage::data(newChunk->sourceBasisSize);
    newChunk->receiverCubatureSizeCellsRef = ArrayListStorage::data(newChunk->receiverCubatureSize);
    newChunk->links = new Interaction[CHUNK_SIZE];
    const int firstRow = chunkIndex << CHUNK_BITS;
    for ( int i = 0; i < CHUNK_SIZE; i++ ) {
        newChunk->links[i].attach(this, firstRow + i);
    }
    chunks[chunkIndex] = newChunk;
}

/**
@return a row that was free, or a new one; the caller holds the lock
*/
int
GalerkinLinkTable::takeRow() {
    int row;
    if ( !freeRows.isEmpty() ) {
        row = freeRows.get(freeRows.size() - 1);
        freeRows.remove(freeRows.size() - 1);
    } else {
        row = rowCount;
        const int chunkIndex = row >> CHUNK_BITS;
        if ( chunkIndex >= MAXIMUM_CHUNKS ) {
            Logger::reportMessage("GalerkinLinkTable", Logger::FATAL_ERROR, "allocate", "Too many Galerkin links");
        }
        if ( chunks[chunkIndex] == nullptr ) {
            createChunk(chunkIndex);
        }
        rowCount++;
    }
    return row;
}

Interaction *
GalerkinLinkTable::allocate() {
    int row;
    {
        ReentrantLockGuard guard(lock);
        row = takeRow();
    }
    clearRow(row);
    return getLink(row);
}

void
GalerkinLinkTable::allocate(const int count, java::ArrayList<Interaction *> *linksRef) {
    const long int first = linksRef->size();
    {
        ReentrantLockGuard guard(lock);
        for ( int i = 0; i < count; i++ ) {
            linksRef->add(getLink(takeRow()));
        }
    }
    for ( long int i = first; i < linksRef->size(); i++ ) {
        clearRow(linksRef->get(i)->getRow());
    }
}

void
GalerkinLinkTable::release(const java::ArrayList<Interaction *> &links) {
    ReentrantLockGuard guard(lock);
    for ( long int i = 0; i < links.size(); i++ ) {
        freeRows.add(links.get(i)->getRow());
    }
}

void
GalerkinLinkTable::release(Interaction *linkRef) {
    ReentrantLockGuard guard(lock);
    freeRows.add(linkRef->getRow());
}

Interaction *
GalerkinLinkTable::getLink(int row) const {
    return &chunk(row)->links[row & CHUNK_MASK];
}

void
GalerkinLinkTable::clearRow(int row) {
    /// BORROW: result of `GalerkinLinkTable::chunk`; valid in this function; never deleted here.
    Chunk *rowChunkRef = chunk(row);
    const int index = row & CHUNK_MASK;
    rowChunkRef->receiverCellsRef[index] = -1;
    rowChunkRef->sourceCellsRef[index] = -1;
    /// BORROW: result of `GalerkinLinkTable::getCoefficients`; valid in this function; never
    /// deleted here.
    double *coefficientsRef = getCoefficients(row);
    for ( int i = 0; i < coefficientsPerLink; i++ ) {
        coefficientsRef[i] = 0.0;
    }
    rowChunkRef->deltaKCellsRef[index] = 0.0;
    rowChunkRef->visibilityCellsRef[index] = 0;
    rowChunkRef->receiverBasisSizeCellsRef[index] = 0;
    rowChunkRef->sourceBasisSizeCellsRef[index] = 0;
    rowChunkRef->receiverCubatureSizeCellsRef[index] = 0;
}
