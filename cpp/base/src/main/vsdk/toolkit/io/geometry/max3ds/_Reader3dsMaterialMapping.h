#ifndef ___READER_3DS_MAT_MAPPING__
#define ___READER_3DS_MAT_MAPPING__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class _Reader3dsChunk;

/**
The triangles of a 3DS mesh that use a material, as a
`_Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE` chunk lists them.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMaterialMapping`.
*/
class _Reader3dsMaterialMapping {
private:
    java::String materialName;
    java::ArrayList<int> triangles;

public:

    _Reader3dsMaterialMapping();

    /// Reads the mapping of the chunk; answers a `PersistenceStatus`
    /// BORROW: `outMappingRef`: valid during the call; never deleted here.
    static int read(const _Reader3dsChunk& chunk,
                    _Reader3dsMaterialMapping* outMappingRef);

    const java::String &getMaterialName() const { return materialName; }
    const java::ArrayList<int> &getTriangles() const { return triangles; }
};

#endif
