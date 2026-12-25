#include <new>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/render/globalIllumination/galerkin/hierarchicalModel/GalerkinElementTable.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/common/concurrent/ReentrantLockGuard.h"

GalerkinElementTable::GalerkinElementTable(int inCoefficientsPerElement, ArrayAllocator *inAllocatorRef):
    coefficientsPerElement(inCoefficientsPerElement),
    allocatorRef(inAllocatorRef),
    chunks(new Chunk *[MAXIMUM_CHUNKS]()),
    rowCount(0),
    numberOfLiveElements(0),
    lock()
{
}

GalerkinElementTable::~GalerkinElementTable() {
    for ( int i = 0; i < MAXIMUM_CHUNKS && chunks[i] != nullptr; i++ ) {
        delete[] chunks[i]->handleCells;
        delete chunks[i];
    }
    delete[] chunks;
}

/**
Allocates the column of count colors and builds the ColorRgb objects over its
doubles
*/
ColorRgb *
GalerkinElementTable::allocateColors(java::ArrayList<double> &column, long int count) {
    allocatorRef->allocateFloat64(column, count * 3);
    /// BORROW: result of `ArrayListStorage::data`; valid in this function; never deleted here.
    double *cellsRef = ArrayListStorage::data(column);
    for ( long int i = 0; i < count; i++ ) {
        new (cellsRef + 3 * i) ColorRgb();
    }
    return reinterpret_cast<ColorRgb *>(cellsRef);
}

GalerkinElementTable::Chunk *
GalerkinElementTable::newChunk() {
    /// OWN: returned to the caller.
    Chunk *result = new Chunk();
    const long int coefficientCells = static_cast<long int>(CHUNK_SIZE) * coefficientsPerElement;
    result->radianceCellsRef = allocateColors(result->radiance, coefficientCells);
    result->receivedRadianceCellsRef = allocateColors(result->receivedRadiance, coefficientCells);
    result->unShotRadianceCellsRef = nullptr;
    result->selfEmittedRadianceCellsRef = allocateColors(result->selfEmittedRadiance, CHUNK_SIZE);
    result->diffuseReflectanceCellsRef = allocateColors(result->diffuseReflectance, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->area, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->minimumArea, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->blockerSize, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->potential, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->receivedPotential, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->unShotPotential, CHUNK_SIZE);
    allocatorRef->allocateFloat64(result->directPotential, CHUNK_SIZE);
    allocatorRef->allocateUint8(result->flags, CHUNK_SIZE);
    allocatorRef->allocateUint8(result->basisSize, CHUNK_SIZE);
    allocatorRef->allocateUint8(result->basisUsed, CHUNK_SIZE);
    allocatorRef->allocateUint8(result->childNumber, CHUNK_SIZE);
    allocatorRef->allocateUint8(result->hasUnShotRadiance, CHUNK_SIZE);
    allocatorRef->allocateInt32(result->numberOfPatches, CHUNK_SIZE);
    allocatorRef->allocateInt32(result->parent, CHUNK_SIZE);
    allocatorRef->allocateInt32(result->firstRegularChild, CHUNK_SIZE);
    result->areaCellsRef = ArrayListStorage::data(result->area);
    result->minimumAreaCellsRef = ArrayListStorage::data(result->minimumArea);
    result->blockerSizeCellsRef = ArrayListStorage::data(result->blockerSize);
    result->potentialCellsRef = ArrayListStorage::data(result->potential);
    result->receivedPotentialCellsRef = ArrayListStorage::data(result->receivedPotential);
    result->unShotPotentialCellsRef = ArrayListStorage::data(result->unShotPotential);
    result->directPotentialCellsRef = ArrayListStorage::data(result->directPotential);
    result->flagsCellsRef = ArrayListStorage::data(result->flags);
    result->basisSizeCellsRef = ArrayListStorage::data(result->basisSize);
    result->basisUsedCellsRef = ArrayListStorage::data(result->basisUsed);
    result->childNumberCellsRef = ArrayListStorage::data(result->childNumber);
    result->hasUnShotRadianceCellsRef = ArrayListStorage::data(result->hasUnShotRadiance);
    result->numberOfPatchesCellsRef = ArrayListStorage::data(result->numberOfPatches);
    result->parentCellsRef = ArrayListStorage::data(result->parent);
    result->firstRegularChildCellsRef = ArrayListStorage::data(result->firstRegularChild);
    result->handleCells = new GalerkinElement *[CHUNK_SIZE]();
    return result;
}

int
GalerkinElementTable::reserve(int count) {
    ReentrantLockGuard guard(lock);
    const int first = rowCount;
    for ( int i = 0; i < count; i++ ) {
        const int number = rowCount;
        const int chunkIndex = number >> CHUNK_BITS;
        if ( chunkIndex >= MAXIMUM_CHUNKS ) {
            Logger::reportMessage("GalerkinElementTable", Logger::FATAL_ERROR, "reserve", "Too many Galerkin elements");
        }
        if ( chunks[chunkIndex] == nullptr ) {
            chunks[chunkIndex] = newChunk();
        }
        rowCount++;
        clearRow(number);
    }
    return first;
}

void
GalerkinElementTable::attach(int number, GalerkinElement *elementRef) {
    ReentrantLockGuard guard(lock);
    chunk(number)->handleCells[number & CHUNK_MASK] = elementRef;
    numberOfLiveElements++;
}

void
GalerkinElementTable::release(int number) {
    ReentrantLockGuard guard(lock);
    if ( number >= 0 && number < rowCount && chunk(number)->handleCells[number & CHUNK_MASK] != nullptr ) {
        chunk(number)->handleCells[number & CHUNK_MASK] = nullptr;
        numberOfLiveElements--;
    }
}

void
GalerkinElementTable::setHasUnShotRadiance(int number, bool value) {
    /// BORROW: result of `GalerkinElementTable::chunk`; valid in this function; never deleted here.
    Chunk *rowChunkRef = chunk(number);
    const int index = number & CHUNK_MASK;
    if ( !value ) {
        rowChunkRef->hasUnShotRadianceCellsRef[index] = 0;
        return;
    }
    {
        ReentrantLockGuard guard(lock);
        if ( rowChunkRef->unShotRadianceCellsRef == nullptr ) {
            rowChunkRef->unShotRadianceCellsRef = allocateColors(
                rowChunkRef->unShotRadiance, static_cast<long int>(CHUNK_SIZE) * coefficientsPerElement);
        }
    }
    if ( rowChunkRef->hasUnShotRadianceCellsRef[index] == 0 ) {
        /// BORROW: `unShotRadianceCellsRef`; valid in this function; never deleted here.
        ColorRgb *coefficientsRef = rowChunkRef->unShotRadianceCellsRef + static_cast<long int>(index) * coefficientsPerElement;
        for ( int i = 0; i < coefficientsPerElement; i++ ) {
            coefficientsRef[i] = ColorRgb();
        }
        rowChunkRef->hasUnShotRadianceCellsRef[index] = 1;
    }
}

void
GalerkinElementTable::clearRow(int number) {
    /// BORROW: result of `GalerkinElementTable::chunk`; valid in this function; never deleted here.
    Chunk *rowChunkRef = chunk(number);
    const int index = number & CHUNK_MASK;
    /// BORROW: result of `GalerkinElementTable::getRadiance`; valid in this function; never deleted
    /// here.
    ColorRgb *radianceRef = getRadiance(number);
    /// BORROW: result of `GalerkinElementTable::getReceivedRadiance`; valid in this function; never
    /// deleted here.
    ColorRgb *receivedRadianceRef = getReceivedRadiance(number);
    for ( int i = 0; i < coefficientsPerElement; i++ ) {
        radianceRef[i] = ColorRgb();
        receivedRadianceRef[i] = ColorRgb();
    }
    rowChunkRef->selfEmittedRadianceCellsRef[index] = ColorRgb();
    rowChunkRef->diffuseReflectanceCellsRef[index] = ColorRgb();
    rowChunkRef->areaCellsRef[index] = 0.0;
    rowChunkRef->minimumAreaCellsRef[index] = 0.0;
    rowChunkRef->blockerSizeCellsRef[index] = 0.0;
    rowChunkRef->potentialCellsRef[index] = 0.0;
    rowChunkRef->receivedPotentialCellsRef[index] = 0.0;
    rowChunkRef->unShotPotentialCellsRef[index] = 0.0;
    rowChunkRef->directPotentialCellsRef[index] = 0.0;
    rowChunkRef->flagsCellsRef[index] = 0;
    rowChunkRef->basisSizeCellsRef[index] = 0;
    rowChunkRef->basisUsedCellsRef[index] = 0;
    rowChunkRef->childNumberCellsRef[index] = 0;
    rowChunkRef->hasUnShotRadianceCellsRef[index] = 0;
    rowChunkRef->numberOfPatchesCellsRef[index] = 0;
    rowChunkRef->parentCellsRef[index] = -1;
    rowChunkRef->firstRegularChildCellsRef[index] = -1;
    rowChunkRef->handleCells[index] = nullptr;
}
