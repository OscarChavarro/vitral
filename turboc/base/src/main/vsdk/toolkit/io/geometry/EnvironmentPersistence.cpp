#include <ctype.h>
#include <stdlib.h>

#include "java/lang/String.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "vsdk/toolkit/io/geometry/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/WriterGts.h"
#include "vsdk/toolkit/io/geometry/WriterObj.h"
#include "vsdk/toolkit/io/geometry/WriterVtk.h"

// Reads a 3DS file with the texture images of its folder. Where Java throws
// (the file cannot be read or is not a 3DS file) it reports the problem of
// `Reader3ds` through the Logger.
static void
import3ds(const File& sceneFile, SimpleScene* scene)
{
    String path = sceneFile.getAbsolutePath();
    String folder(".");
    FilePersistenceElement* source;
    Reader3ds reader;
    BOOLEAN read;
    int slash = path.lastIndexOf('/');

    if ( slash >= 0 ) {
        folder = path.substring(0, slash);
    }
    source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == NULL ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::ERROR, "importEnvironment",
                              String("3DS file \"") + path + "\" cannot be read");
        return;
    }
    read = reader.importEnvironment(source, folder, sceneFile.getName(), scene);
    source->close();
    delete source;
    if ( !read ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::ERROR, "importEnvironment",
                              reader.getReadProblem());
    }
}

void
EnvironmentPersistence::importEnvironment(const File& sceneFile, SimpleScene* scene)
{
    char* extC = extractExtensionFromFile(sceneFile);
    String ext;
    if ( extC != 0 ) ext = String(extC);
    if ( extC != 0 ) free(extC);
    ext = ext.toLowerCase();

    if (ext.equals("obj")) {
        ReaderObj::importEnvironment(sceneFile, scene);
        return;
    }
    if (ext.equals("ply")) {
        ReaderPly::importEnvironment(sceneFile, scene);
        return;
    }
    if (ext.equals("3ds")) {
        import3ds(sceneFile, scene);
        return;
    }

    Logger::reportMessage("EnvironmentPersistence", 1,
                          "importEnvironment",
                          "Unsupported scene extension in C++ port");
}

void
EnvironmentPersistence::exportEnvironmentObj(OutputStream& outputStream, SimpleScene* scene)
{
    WriterObj::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentGts(OutputStream& outputStream, SimpleScene* scene)
{
    WriterGts::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentVtk(OutputStream& outputStream, SimpleScene* scene)
{
    WriterVtk::exportEnvironment(outputStream, scene);
}
