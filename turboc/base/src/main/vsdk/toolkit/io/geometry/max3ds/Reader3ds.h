//= References:                                                             =
//= [FERC1996] Fercoq, Robin. "3D Studio SimpleMaterial Library File Format", =
//=     internet document posted at alt.3d and alt.3d-studio                =
//=     (usenet lists), revision 0.1, may 1996                              =
//= [PITT1994] Pitts, Jim. "3D Studio File Format", internet document       =
//=     posted at alt.3d and alt.3d-studio (usenet lists), december 1994    =
//= [VANV1997] van Velsen, Martin. Fercoq, Robin. Szilvasy, Albert.         =
//=     "3D Studio File Format (rewritten)", internet document posted at    =
//=     alt.3d and alt.3d-studio (usenet lists), revision 0.93, january     =
//=     1997.                                                               =

#ifndef __READER_3DS__
#define __READER_3DS__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/max3ds/_Reader3dsMaterialLibrary.h"

class Image;
class PersistenceElement;
class SimpleScene;
class _Reader3dsChunk;

/**
Reader of the files of the ancient 3D Studio for DOS (.3ds), the binary
format that 3D Studio MAX still imports and exports, as described in
[PITT1994], [FERC1996] and [VANV1997].

The file is a tree of chunks (`_Reader3dsChunk`). The reader walks the
branches that hold geometry: main, mesh, materials, object blocks and their
triangle meshes. Each triangle mesh becomes a body with its own materials,
named after its object; other chunks (lights, cameras, keyframes, editor
settings) are skipped.

The file is read from a `PersistenceElement`, so the same code reads a local
file, a memory buffer or any other source of bytes. Each chunk is labeled
`chunk`, with its `header`, and the content of the chunks the reader
interprets is labeled with its role: `scene`, `editor`, `material` (with
`name`, `ambient`, `diffuse`, `specular`, `shininess`, `transparency`,
`textureMap` and their `color`, `percentage` and `filename`), `object`
(with its `name`, which becomes the name of the bodies of the object),
`triangleMesh`, `vertices` / `vertex`, `texCoords` / `texCoord`, `faces` /
`face` and `materialMapping`. Elements that report labels, such as
`MonitoredPersistenceElement`, show that tree (the labels and their types
are the ones of Java, see doc/persistenceEventFormat.md); the chunks the
reader skips are reported as skipped ranges.

C++ port of Java's `vsdk.toolkit.io.geometry.Reader3ds`. C++ port notes:
- It does not follow Java's model of exceptions, as `PersistenceElement`
  does not (Turbo C++ has no exceptions): a read that fails answers FALSE, and `getReadStatus` and
  `getReadProblem` tell why (Java throws an `IOException`). For data that
  are not a 3DS file, or a material mapping of a triangle the mesh does not
  have, the status is `PERSISTENCE_OK` and the problem is Java's message.
  The bodies read before the failure stay in the scene, as in Java.
- The scene owns the bodies, and the images of the texture maps
  (`SimpleScene::addImage`); each mesh owns its materials.
- The function that gives the images is an object, as C++98 has no lambdas
  (`_Reader3dsFolderImages` for the images of a folder).
*/
class Reader3ds {
public:
    Reader3ds();

    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start, with the texture images of a folder.
    @param sourceRef the 3DS data; the caller closes it
    @param pathname folder of the texture images
    @param sourcename name of the data, for error messages
    @return FALSE when the data are not a 3DS file, a mesh is not
    consistent or the data cannot be read
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read; never deleted here.
    /// BORROW: `inoutSimpleSceneRef`: scene of the caller, which receives the imported elements;
    /// valid during the import.
    BOOLEAN importEnvironment(PersistenceElement *sourceRef, const String &pathname,
                              const String &sourcename, SimpleScene *inoutSimpleSceneRef);

    /**
    Adds to the scene a body for each triangle mesh of the 3DS data, read
    from their start: from the current position of an element that cannot
    seek, which then must be at the start.
    @param sourceRef the 3DS data; the caller closes it
    @param sourceName name of the data, for error messages
    @param texturesRef gives a new image of a texture map from the name of its
    file, or NULL (not owned); with no function (NULL), the meshes have no
    textures
    @return FALSE as `importEnvironment`
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read; never deleted here.
    /// BORROW: `texturesRef`: kept in attribute `textureImagesRef` (see its owner); never deleted
    /// here.
    /// BORROW: `inoutSimpleSceneRef`: scene of the caller, which receives the imported elements;
    /// valid during the import.
    BOOLEAN read(PersistenceElement *sourceRef, const String &sourceName,
                 Function<const String &, Image *> *texturesRef, SimpleScene *inoutSimpleSceneRef);

    /**
    @return the `PersistenceStatus` of the failure of the last read, or
    `PERSISTENCE_OK`
    */
    int getReadStatus() const;

    /// @return why the last read failed (Java's `IOException`), or an empty text
    const String &getReadProblem() const;

private:
    int readStatus;
    String readProblem;

    /// BORROW: `materialsRef`, `sceneRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static int readMain(const _Reader3dsChunk &main,
                        _Reader3dsMaterialLibrary *materialsRef,
                        SimpleScene *sceneRef, String *outProblemRef);
    /// BORROW: `materialsRef`, `sceneRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static int readMesh(const _Reader3dsChunk &mesh,
                        _Reader3dsMaterialLibrary *materialsRef,
                        SimpleScene *sceneRef, String *outProblemRef);
    /// BORROW: `materialsRef`, `sceneRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static int readObjectBlock(const _Reader3dsChunk &objectBlock,
                               _Reader3dsMaterialLibrary *materialsRef,
                               SimpleScene *sceneRef, String *outProblemRef);
    void fail(int status, const String &problem);
};

#endif
