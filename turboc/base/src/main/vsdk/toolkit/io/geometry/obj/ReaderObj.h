#ifndef __READER_OBJ__
#define __READER_OBJ__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/io/File.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
class SimpleScene;

// Reader of Alias/Wavefront OBJ files: positions (`v`), normals (`vn`),
// texture coordinates (`vt`) and polygons (`f`), cut in fans of triangles,
// of objects (`o` or `g`), with the materials of their libraries (`mtllib`
// and `usemtl`) and their textures (`usemap`).
//
// The scene gets one body with a group of a triangle mesh for each object
// with triangles. The libraries and the textures are files beside the OBJ
// file. Positions, normals and texture coordinates are shared by all the
// objects, and a face corner gives their indexes as `v`, `v/vt`, `v/vt/vn`
// or `v//vn`. Other lines are not used.
class ReaderObj : public FilePersistenceElement {
  public:
    // Adds to the scene a body with the meshes of the file. Where Java
    // throws (the file cannot be read, or a line has fewer numbers than its
    // keyword needs or a malformed number) it adds nothing, and gives the
    // problem when it is asked for, or reports it through the Logger.
    /// BORROW: `sceneRef`, `problemRef`: valid during the call; never deleted here.
    static void importEnvironment(const File& sceneFile, SimpleScene* sceneRef,
                                  String* problemRef = 0);
};

#endif
