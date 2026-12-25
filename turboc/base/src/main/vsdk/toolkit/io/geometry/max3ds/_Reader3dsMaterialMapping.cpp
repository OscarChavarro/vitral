#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

/// BORROW: string constant; never deleted.
static const char *MAPPING_TYPE = "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

_Reader3dsMaterialMapping::_Reader3dsMaterialMapping(): materialName(), triangles()
{
}

int
_Reader3dsMaterialMapping::read(const _Reader3dsChunk &chunk, _Reader3dsMaterialMapping *outMappingRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement *dataRef = chunk.getData();
    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel *labelRef;
    long count = 0;
    long triangle;
    long i;
    int result;

    labelRef = dataRef->startLabel(MAPPING_TYPE, "materialMapping");
    result = dataRef->readAsciiString(&outMappingRef->materialName);
    if ( result == PERSISTENCE_OK ) {
        result = dataRef->readUInt16LE(&count);
    }
    outMappingRef->triangles.clear();
    if ( result == PERSISTENCE_OK ) {
        outMappingRef->triangles.ensureCapacity(count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        triangle = 0;
        result = dataRef->readUInt16LE(&triangle);
        if ( result == PERSISTENCE_OK ) {
            outMappingRef->triangles.add(triangle);
        }
    }
    dataRef->endLabel(labelRef);
    return result;
}
