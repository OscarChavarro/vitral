#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

/// BORROW: string constant; never deleted.
static const char* const MAPPING_TYPE =
    "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

_Reader3dsMaterialMapping::_Reader3dsMaterialMapping() :
    materialName(), triangles()
{
}

int _Reader3dsMaterialMapping::read(const _Reader3dsChunk& chunk,
                                    _Reader3dsMaterialMapping* outMappingRef)
{
    /// BORROW: result of `_Reader3dsChunk::getData`; valid in this function; never deleted here.
    PersistenceElement* dataRef = chunk.getData();
    int count = 0;

    /// BORROW: label of the persistence element; valid until `endLabel`, which releases it.
    PersistenceLabel* labelRef = dataRef->startLabel(MAPPING_TYPE,
        "materialMapping");
    int status = dataRef->readAsciiString(&outMappingRef->materialName);
    if ( status == PERSISTENCE_OK ) {
        status = dataRef->readUInt16LE(&count);
    }
    outMappingRef->triangles.clear();
    if ( status == PERSISTENCE_OK ) {
        outMappingRef->triangles.ensureCapacity(count);
    }
    for ( int i = 0; i < count && status == PERSISTENCE_OK; i++ ) {
        int triangle = 0;
        status = dataRef->readUInt16LE(&triangle);
        if ( status == PERSISTENCE_OK ) {
            outMappingRef->triangles.add(triangle);
        }
    }
    dataRef->endLabel(labelRef);
    return status;
}
