#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/PersistenceLabel.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsChunk.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialMapping.h"

static const char *MAPPING_TYPE = "vsdk.toolkit.io.geometry._Reader3dsMaterialMapping";

_Reader3dsMaterialMapping::_Reader3dsMaterialMapping(): materialName(), triangles()
{
}

int
_Reader3dsMaterialMapping::read(const _Reader3dsChunk &chunk, _Reader3dsMaterialMapping *outMapping)
{
    PersistenceElement *data = chunk.getData();
    PersistenceLabel *label;
    long count = 0;
    long triangle;
    long i;
    int result;

    label = data->startLabel(MAPPING_TYPE, "materialMapping");
    result = data->readAsciiString(&outMapping->materialName);
    if ( result == PERSISTENCE_OK ) {
        result = data->readUInt16LE(&count);
    }
    outMapping->triangles.clear();
    if ( result == PERSISTENCE_OK ) {
        outMapping->triangles.ensureCapacity(count);
    }
    for ( i = 0; i < count && result == PERSISTENCE_OK; i++ ) {
        triangle = 0;
        result = data->readUInt16LE(&triangle);
        if ( result == PERSISTENCE_OK ) {
            outMapping->triangles.add(triangle);
        }
    }
    data->endLabel(label);
    return result;
}
