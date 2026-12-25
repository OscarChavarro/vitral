#include <climits>

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"

const char* const _Reader3dsChunk::TYPE =
    "vsdk.toolkit.io.geometry._Reader3dsChunk";

_Reader3dsChunk::_Reader3dsChunk() : dataRef(nullptr), id(0), end(0)
{
}

int _Reader3dsChunk::read(PersistenceElement* dataRef, long limit,
                          _Reader3dsChunk* outChunkRef)
{
    long start = 0;
    int chunkId = 0;
    unsigned int length = 0;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(TYPE, "header");
    int status = dataRef->position(&start);
    if ( status == PERSISTENCE_OK ) {
        status = dataRef->readUInt16LE(&chunkId);
    }
    if ( status == PERSISTENCE_OK ) {
        status = dataRef->readUInt32LE(&length);
    }
    dataRef->endLabel(labelRef);
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    long chunkEnd = (unsigned long)length >= (unsigned long)(limit - start) ?
        limit : start + (long)length;
    if ( chunkEnd < start + HEADER_SIZE ) {
        chunkEnd = start + HEADER_SIZE;
    }
    outChunkRef->dataRef = dataRef;
    outChunkRef->id = chunkId;
    outChunkRef->end = chunkEnd;
    return PERSISTENCE_OK;
}

int _Reader3dsChunk::readMain(PersistenceElement* dataRef,
                              _Reader3dsChunk* outChunkRef)
{
    long length = -1;
    long here = 0;

    if ( dataRef->length(&length) != PERSISTENCE_OK ) {
        length = -1;
    }
    int status = dataRef->position(&here);
    if ( status == PERSISTENCE_OK && here != 0 ) {
        status = dataRef->seek(0);
    }
    if ( status != PERSISTENCE_OK ) {
        return status;
    }
    return read(dataRef, length < 0 ? LONG_MAX : length, outChunkRef);
}

int _Reader3dsChunk::hasSubChunk(bool* outHasSubChunkRef) const
{
    long here = 0;
    int status = dataRef->position(&here);
    *outHasSubChunkRef = status == PERSISTENCE_OK && here + HEADER_SIZE <= end;
    return status;
}

int _Reader3dsChunk::nextSubChunk(_Reader3dsChunk* outChunkRef) const
{
    return read(dataRef, end, outChunkRef);
}

int _Reader3dsChunk::remaining(long* outRemainingRef) const
{
    long here = 0;
    int status = dataRef->position(&here);
    *outRemainingRef = end - here;
    return status;
}

int _Reader3dsChunk::skipRest() const
{
    long rest = 0;
    int status = remaining(&rest);
    if ( status == PERSISTENCE_OK && rest > 0 ) {
        status = dataRef->skip(rest);
    }
    return status;
}
