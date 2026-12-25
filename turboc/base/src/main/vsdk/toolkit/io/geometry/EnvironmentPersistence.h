#ifndef __ENVIRONMENT_PERSISTENCE__
#define __ENVIRONMENT_PERSISTENCE__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

#include "java/io/File.h"
#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
class SimpleScene;

class EnvironmentPersistence : public FilePersistenceElement {
public:
    /// As the overload with messages, with the warnings and the problem sent to the log
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    static void importEnvironment(const File& sceneFile, SimpleScene* sceneRef);
    /**
    Adds the contents of a scene file to `sceneRef`, by its extension: obj,
    ply, 3ds, and VRML 97 (`.wrl`, and `.wrl.gz` or `.wrz` compressed with
    gzip, read when VITRAL is built with zlib; a `.wrl` compressed with gzip
    is read too).
    @param messagesRef when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @param problemRef where Java and the C++ port throw (the file can not be
    read or has an error; for VRML, the scene is then left as it was): when
    not null, receives why, and is left empty when the file is read; when
    null, it goes to the log
    */
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `messagesRef`, `problemRef`: valid during the call; never deleted here.
    static void importEnvironment(const File& sceneFile, SimpleScene* sceneRef,
                                  ArrayList<String>* messagesRef, String* problemRef);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void exportEnvironmentObj(OutputStream& outputStream, SimpleScene* sceneRef);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void exportEnvironmentGts(OutputStream& outputStream, SimpleScene* sceneRef);
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void exportEnvironmentVtk(OutputStream& outputStream, SimpleScene* sceneRef);
    /// The scene as VRML 97, with the default `WrlExportConfiguration`; losses go to the log
    /// BORROW: `sceneRef`: valid during the call; never deleted here.
    static void exportEnvironmentWrl(OutputStream& outputStream, SimpleScene* sceneRef);
};

#endif
