#ifndef __READER_PLY__
#define __READER_PLY__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPlyResult.h"

// Reader of PLY polygon files (the Stanford triangle format), in ASCII or in
// binary of either byte order.
//
// The vertices give a point cloud, and the faces, cut in fans of triangles, a
// triangle mesh. Only the `x`, `y` and `z` properties of the vertices and the
// `vertex_indices` (or `vertex_index`) list of the faces are used; other
// properties and elements are skipped. The model is turned as `ReaderObj`
// turns its models: the y axis of the file becomes the z axis.
class ReaderPly : public FilePersistenceElement {
  public:
    // NULL, with the problem when it is given, where Java throws: the stream
    // is not PLY, its format or a type is not supported, its header is
    // malformed, a value is not a number, or it ends before its data.
    /// BORROW: `problemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static ReaderPlyResult* importGeometry(const File& sceneFile, String* problemRef = 0);
    /// BORROW: `problemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static ReaderPlyResult* importGeometry(InputStream& inputStream, String* problemRef = 0);
    // Reports the problem of a file that cannot be read, and a file without
    // triangles, through the Logger.
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void importEnvironment(const File& sceneFile, SimpleScene* sceneRef);
};

#endif
