#ifndef __MD2_PERSISTENCE__
#define __MD2_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class Image;
class Md2Mesh;
class PersistenceElement;
class RGBImageUncompressed;

/**
Reader of the animated models of Quake II (.md2).

The file starts with a header of 17 little endian 32-bit integers: the
identifier "IDP2", the version 8, the size of the skin, the counts of its
parts and their offsets. At those offsets are the names of the skins (64
bytes each), the texture coordinates (16-bit pixel positions), the triangles
(three vertex indices and three texture coordinate indices, 16 bits each),
the frames of the animation and the OpenGL commands, which draw the model
with triangle strips and fans. A frame has a scale and a translation, a name
of 16 bytes, and for each vertex its three coordinates and the index of its
normal in `QuantizedVertexNormals`, one byte each.

The model is read from a `PersistenceElement`, so the same code reads a
local file, a memory buffer or any other source of bytes. The reader labels
each part of the file (`header`, `texCoords`, `triangles`, `frames`,
`glCommands`...) and each element of those parts, for elements that report
them, such as `MonitoredPersistenceElement` (the labels and their types are
the ones of Java, see doc/persistenceEventFormat.md).

C++ port of Java's `vsdk.toolkit.io.geometry.Md2Persistence`. C++ port
notes: Turbo C++ has no exceptions, so a read that fails answers FALSE, as
for data that are not an MD2 file, and `getStatus` tells which case it was
(`PERSISTENCE_OK` for data that are not an MD2 file, the
`PersistenceStatus` of the failure otherwise), with the message of Java's
`IOException` in `getProblem`. `Md2Mesh` owns its skins: the image `read`
loads from a texture file is deleted by the mesh.
*/
class Md2Persistence {
private:
    int status;
    String problem;

    /// BORROW: `dataRef`, `meshRef`, `outIsMd2Ref`: valid during the call; never deleted here.
    static int readHeader(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outIsMd2Ref);
    /// BORROW: `dataRef`, `meshRef`, `outIsMd2Ref`: valid during the call; never deleted here.
    static int readHeaderFields(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outIsMd2Ref);
    /// BORROW: `dataRef`, `labelRef`, `outNameRef`: valid during the call; never deleted here.
    static int readName(PersistenceElement *dataRef, int size, const char *labelRef, String *outNameRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readSkinNames(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readTexCoords(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readTexCoord(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readTriangles(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readTriangle(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `indicesRef`, `labelRef`: valid during the call; never deleted here.
    static int readIndices(PersistenceElement *dataRef, ArrayList<int> *indicesRef, const char *labelRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readFrames(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `vectorRef`, `labelRef`: valid during the call; never deleted here.
    static int readVector(PersistenceElement *dataRef, float vectorRef[3], const char *labelRef);
    /// BORROW: `dataRef`, `meshRef`, `scaleRef`, `translateRef`: valid during the call; never
    /// deleted here.
    static int readFrame(PersistenceElement *dataRef, Md2Mesh *meshRef, float scaleRef[3], float translateRef[3]);
    /// BORROW: `dataRef`, `meshRef`, `scaleRef`, `translateRef`, `verticesRef`, `normalIndicesRef`:
    /// valid during the call; never deleted here.
    static int readVertices(PersistenceElement *dataRef, Md2Mesh *meshRef, const float scaleRef[3],
                            const float translateRef[3], ArrayList<float> *verticesRef,
                            ArrayList<short> *normalIndicesRef);
    /// BORROW: `dataRef`, `meshRef`: valid during the call; never deleted here.
    static int readGlCommands(PersistenceElement *dataRef, Md2Mesh *meshRef);
    /// BORROW: `dataRef`, `meshRef`, `outMoreRef`: valid during the call; never deleted here.
    static int readGlCommand(PersistenceElement *dataRef, Md2Mesh *meshRef, BOOLEAN *outMoreRef);
    /// BORROW: `imageFilenameRef`: valid during the call; never deleted here.
    /// OWN (return): new image, or null for an empty name; the caller deletes it.
    static RGBImageUncompressed *loadImagefile(const char *imageFilenameRef);
    void fail(int failure, const String &message);

public:
    Md2Persistence();

    /**
    Reads the model of the file into the mesh, with the image of the texture
    file as its only skin (owned by the caller).
    @param inTextureRef the image file of the skin; with no name (NULL or
    empty), the skin is NULL, and an image that cannot be read becomes a
    test pattern
    @return FALSE when the file is not an MD2 file of version 8 (`getStatus`
    gives `PERSISTENCE_OK`), cannot be read or ends before its data
    */
    /// BORROW: `inFileNameRef`, `inTextureRef`, `outMd2MeshRef`: valid during the call; never
    /// deleted here.
    BOOLEAN read(const char *inFileNameRef, const char *inTextureRef, Md2Mesh *outMd2MeshRef);

    /**
    Reads the model of the source, from its start, into the mesh.
    @param skin the only skin of the mesh, or NULL (not owned by the mesh)
    @return FALSE when the data are not an MD2 file of version 8
    (`getStatus` gives `PERSISTENCE_OK`) or end before the model
    (`PERSISTENCE_END_OF_STREAM`)
    */
    /// BORROW: `sourceRef`, `outMd2MeshRef`: valid during the call; never deleted here.
    /// OWN: `skin`: kept as first skin of the mesh, which deletes it, only when the result is true;
    /// else the caller deletes it.
    BOOLEAN read(PersistenceElement *sourceRef, Image *skin, Md2Mesh *outMd2MeshRef);

    /**
    Reads the model as `read(const char *, const char *, Md2Mesh *)` does,
    and corrects the gamma of its skin.
    */
    /// BORROW: `inFileNameRef`, `inTextureRef`, `outMd2MeshRef`: valid during the call; never
    /// deleted here.
    BOOLEAN read(const char *inFileNameRef, const char *inTextureRef, Md2Mesh *outMd2MeshRef,
                 double gammaCorrection);

    /**
    @return the `PersistenceStatus` of the last read: `PERSISTENCE_OK` when it
    read the model or found data that are not an MD2 file
    */
    int getStatus() const;

    /** @return why the last read failed (Java's `IOException`), or an empty text */
    const String &getProblem() const;
};

#endif
