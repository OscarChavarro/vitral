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
    static void importEnvironment(const File& sceneFile, SimpleScene* scene);
    /**
    Adds the contents of a scene file to `scene`, by its extension: obj,
    ply, 3ds, and VRML 97 (`.wrl`, and `.wrl.gz` or `.wrz` compressed with
    gzip, read when VITRAL is built with zlib; a `.wrl` compressed with gzip
    is read too).
    @param messages when not null, receives the warnings of the reading,
    one per text (VRML: each with its line); when null, they go to the log
    @param problem where Java and the C++ port throw (the file can not be
    read or has an error; for VRML, the scene is then left as it was): when
    not null, receives why, and is left empty when the file is read; when
    null, it goes to the log
    */
    static void importEnvironment(const File& sceneFile, SimpleScene* scene,
                                  ArrayList<String>* messages, String* problem);
    static void exportEnvironmentObj(OutputStream& outputStream, SimpleScene* scene);
    static void exportEnvironmentGts(OutputStream& outputStream, SimpleScene* scene);
    static void exportEnvironmentVtk(OutputStream& outputStream, SimpleScene* scene);
    /// The scene as VRML 97, with the default `WrlExportConfiguration`; losses go to the log
    static void exportEnvironmentWrl(OutputStream& outputStream, SimpleScene* scene);
};

#endif
