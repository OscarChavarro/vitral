#ifndef ___READER_3DS_MAT_MAPPING__
#define ___READER_3DS_MAT_MAPPING__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class _Reader3dsChunk;

/**
The triangles of a 3DS mesh that use a material, as a
`_Reader3dsChunk::ID_MATERIAL_MAPPING_TABLE` chunk lists them.

C++ port of Java's `vsdk.toolkit.io.geometry._Reader3dsMaterialMapping`.
C++ port notes: the triangles are `long`s, as Turbo C++ has a 16-bit `int`.
*/
class _Reader3dsMaterialMapping {
private:
    String materialName;
    ArrayList<long> triangles;

public:
    _Reader3dsMaterialMapping();

    /// Reads the mapping of the chunk; answers a `PersistenceStatus`
    /// BORROW: `outMappingRef`: valid during the call; never deleted here.
    static int read(const _Reader3dsChunk &chunk, _Reader3dsMaterialMapping *outMappingRef);

    const String &getMaterialName() const { return materialName; }
    const ArrayList<long> &getTriangles() const { return triangles; }
};

#endif
