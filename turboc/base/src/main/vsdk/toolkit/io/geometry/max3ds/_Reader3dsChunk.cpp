#include <limits.h>

#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"

const long _Reader3dsChunk::ID_MAIN = 0x4D4DL;
const long _Reader3dsChunk::ID_MESH = 0x3D3DL;
const long _Reader3dsChunk::ID_OBJECT_BLOCK = 0x4000L;
const long _Reader3dsChunk::ID_TRIANGLE_MESH = 0x4100L;
const long _Reader3dsChunk::ID_VERTEX_LIST = 0x4110L;
const long _Reader3dsChunk::ID_TRIANGLE_LIST = 0x4120L;
const long _Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE = 0x4130L;
const long _Reader3dsChunk::ID_MAP_LIST = 0x4140L;
const long _Reader3dsChunk::ID_MATERIAL = 0xAFFFL;
const long _Reader3dsChunk::ID_MATERIAL_NAME = 0xA000L;
const long _Reader3dsChunk::ID_MATERIAL_AMBIENT = 0xA010L;
const long _Reader3dsChunk::ID_MATERIAL_DIFFUSE = 0xA020L;
const long _Reader3dsChunk::ID_MATERIAL_SPECULAR = 0xA030L;
const long _Reader3dsChunk::ID_MATERIAL_SHININESS = 0xA040L;
const long _Reader3dsChunk::ID_MATERIAL_TRANSPARENCY = 0xA050L;
const long _Reader3dsChunk::ID_MATERIAL_TWO_SIDED = 0xA081L;
const long _Reader3dsChunk::ID_MATERIAL_TEXTURE1 = 0xA200L;
const long _Reader3dsChunk::ID_MATERIAL_BUMP_MAP = 0xA230L;
const long _Reader3dsChunk::ID_MATERIAL_TEXTURE2 = 0xA33AL;
const long _Reader3dsChunk::ID_MATERIAL_MAP_FILENAME = 0xA300L;
const long _Reader3dsChunk::ID_COLOR_FLOAT = 0x0010L;
const long _Reader3dsChunk::ID_COLOR_BYTES = 0x0011L;
const long _Reader3dsChunk::ID_PERCENTAGE = 0x0030L;

const char *const _Reader3dsChunk::TYPE = "vsdk.toolkit.io.geometry._Reader3dsChunk";

_Reader3dsChunk::_Reader3dsChunk(): dataRef(NULL), id(0), end(0)
{
}

int
_Reader3dsChunk::read(PersistenceElement *dataRef, long limit, _Reader3dsChunk *outChunkRef)
{
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    long start = 0;
    long chunkId = 0;
    unsigned long length = 0;
    long chunkEnd;
    int result;

    labelRef = dataRef->startLabel(TYPE, "header");
    result = dataRef->position(&start);
    if ( result == PERSISTENCE_OK ) {
        result = dataRef->readUInt16LE(&chunkId);
    }
    if ( result == PERSISTENCE_OK ) {
        result = dataRef->readUInt32LE(&length);
    }
    dataRef->endLabel(labelRef);
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    if ( length >= (unsigned long)(limit - start) ) {
        chunkEnd = limit;
    }
    else {
        chunkEnd = start + (long)length;
    }
    if ( chunkEnd < start + HEADER_SIZE ) {
        chunkEnd = start + HEADER_SIZE;
    }
    outChunkRef->dataRef = dataRef;
    outChunkRef->id = chunkId;
    outChunkRef->end = chunkEnd;
    return PERSISTENCE_OK;
}

int
_Reader3dsChunk::readMain(PersistenceElement *dataRef, _Reader3dsChunk *outChunkRef)
{
    long length = -1;
    long here = 0;
    int result;

    if ( dataRef->length(&length) != PERSISTENCE_OK ) {
        length = -1;
    }
    result = dataRef->position(&here);
    if ( result == PERSISTENCE_OK && here != 0 ) {
        result = dataRef->seek(0);
    }
    if ( result != PERSISTENCE_OK ) {
        return result;
    }
    return read(dataRef, length < 0 ? LONG_MAX : length, outChunkRef);
}

int
_Reader3dsChunk::hasSubChunk(BOOLEAN *outHasSubChunkRef) const
{
    long here = 0;
    int result = dataRef->position(&here);

    *outHasSubChunkRef = (result == PERSISTENCE_OK && here + HEADER_SIZE <= end) ? TRUE : FALSE;
    return result;
}

int
_Reader3dsChunk::nextSubChunk(_Reader3dsChunk *outChunkRef) const
{
    return read(dataRef, end, outChunkRef);
}

int
_Reader3dsChunk::remaining(long *outRemainingRef) const
{
    long here = 0;
    int result = dataRef->position(&here);

    *outRemainingRef = end - here;
    return result;
}

int
_Reader3dsChunk::skipRest() const
{
    long rest = 0;
    int result = remaining(&rest);

    if ( result == PERSISTENCE_OK && rest > 0 ) {
        result = dataRef->skip(rest);
    }
    return result;
}
