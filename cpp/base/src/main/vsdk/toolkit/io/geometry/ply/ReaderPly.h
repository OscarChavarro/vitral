#ifndef __READER_PLY__
#define __READER_PLY__

#include "java/io/File.h"
#include "java/io/InputStream.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPlyResult.h"

class ReaderPly : public FilePersistenceElement {
  public:
    /// OWN (return): new object; the caller deletes it.
    static ReaderPlyResult* importGeometry(const java::File& sceneFile);
    /// OWN (return): new object; the caller deletes it.
    static ReaderPlyResult* importGeometry(java::InputStream& inputStream);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void importEnvironment(const java::File& sceneFile, SimpleScene* sceneRef);
};

#endif
