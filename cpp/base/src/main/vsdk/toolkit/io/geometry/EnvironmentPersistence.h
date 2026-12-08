#ifndef __ENVIRONMENT_PERSISTENCE__
#define __ENVIRONMENT_PERSISTENCE__

#include "java/io/File.h"
#include "java/io/OutputStream.h"
#include "vsdk/toolkit/io/FilePersistenceElement.h"
class SimpleScene;

class EnvironmentPersistence : public FilePersistenceElement {
public:
    static void importEnvironment(const java::File& sceneFile, SimpleScene* scene);
    static void exportEnvironmentObj(java::OutputStream& outputStream, SimpleScene* scene);
    static void exportEnvironmentGts(java::OutputStream& outputStream, SimpleScene* scene);
    static void exportEnvironmentVtk(java::OutputStream& outputStream, SimpleScene* scene);
    /// The scene as VRML 97, with the default `WrlExportConfiguration`; losses go to the log
    static void exportEnvironmentWrl(java::OutputStream& outputStream, SimpleScene* scene);
};

#endif
