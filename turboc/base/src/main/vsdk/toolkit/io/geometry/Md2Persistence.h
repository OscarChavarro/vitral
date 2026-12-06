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
normal in `Md2Mesh::anorms`, one byte each.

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
`IOException` in `getProblem`. The skins of the mesh are not owned by it:
the image `read` loads from a texture file is owned by the caller
(`mesh.skins.get(0)`).
*/
class Md2Persistence {
private:
    int status;
    String problem;

    static int readHeader(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outIsMd2);
    static int readHeaderFields(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outIsMd2);
    static int readName(PersistenceElement *data, int size, const char *label, String *outName);
    static int readSkinNames(PersistenceElement *data, Md2Mesh *mesh);
    static int readTexCoords(PersistenceElement *data, Md2Mesh *mesh);
    static int readTexCoord(PersistenceElement *data, Md2Mesh *mesh);
    static int readTriangles(PersistenceElement *data, Md2Mesh *mesh);
    static int readTriangle(PersistenceElement *data, Md2Mesh *mesh);
    static int readIndices(PersistenceElement *data, ArrayList<int> *indices, const char *label);
    static int readFrames(PersistenceElement *data, Md2Mesh *mesh);
    static int readVector(PersistenceElement *data, float vector[3], const char *label);
    static int readFrame(PersistenceElement *data, Md2Mesh *mesh, float scale[3], float translate[3]);
    static int readVertices(PersistenceElement *data, Md2Mesh *mesh, const float scale[3],
                            const float translate[3], ArrayList<float> *vertices,
                            ArrayList<short> *normalIndices);
    static int readGlCommands(PersistenceElement *data, Md2Mesh *mesh);
    static int readGlCommand(PersistenceElement *data, Md2Mesh *mesh, BOOLEAN *outMore);
    static RGBImageUncompressed *loadImagefile(const char *imageFilename);
    void fail(int failure, const String &message);

public:
    Md2Persistence();

    /**
    Reads the model of the file into the mesh, with the image of the texture
    file as its only skin (owned by the caller).
    @param inTexture the image file of the skin; with no name (NULL or
    empty), the skin is NULL, and an image that cannot be read becomes a
    test pattern
    @return FALSE when the file is not an MD2 file of version 8 (`getStatus`
    gives `PERSISTENCE_OK`), cannot be read or ends before its data
    */
    BOOLEAN read(const char *inFileName, const char *inTexture, Md2Mesh *outMd2Mesh);

    /**
    Reads the model of the source, from its start, into the mesh.
    @param skin the only skin of the mesh, or NULL (not owned by the mesh)
    @return FALSE when the data are not an MD2 file of version 8
    (`getStatus` gives `PERSISTENCE_OK`) or end before the model
    (`PERSISTENCE_END_OF_STREAM`)
    */
    BOOLEAN read(PersistenceElement *source, Image *skin, Md2Mesh *outMd2Mesh);

    /**
    Reads the model as `read(const char *, const char *, Md2Mesh *)` does,
    and corrects the gamma of its skin.
    */
    BOOLEAN read(const char *inFileName, const char *inTexture, Md2Mesh *outMd2Mesh,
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
