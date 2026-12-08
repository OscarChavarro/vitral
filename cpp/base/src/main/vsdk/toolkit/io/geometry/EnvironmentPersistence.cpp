#include <cctype>
#include <cstdlib>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "java/io/IOException.h"
#include "vsdk/toolkit/io/geometry/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/WrlFileResourceProvider.h"
#include "vsdk/toolkit/io/geometry/WriterGts.h"
#include "vsdk/toolkit/io/geometry/WriterObj.h"
#include "vsdk/toolkit/io/geometry/WriterVtk.h"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"

/**
Reads a 3DS file with the texture images of its folder.
@throws java::IOException when it cannot be read or is not a 3DS file, with
the problem of `Reader3ds`
*/
static void import3ds(const java::File& sceneFile, SimpleScene* scene)
{
    java::String path = sceneFile.getAbsolutePath();
    int slash = path.lastIndexOf('/');
    java::String folder = slash < 0 ? java::String(".") : path.substring(0, slash);
    FilePersistenceElement* source =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        throw java::IOException(java::String("3DS file \"") + path + "\" cannot be read");
    }
    Reader3ds reader;
    bool read = reader.importEnvironment(source, folder, sceneFile.getName(), scene);
    source->close();
    delete source;
    if ( !read ) {
        throw java::IOException(reader.getReadProblem());
    }
}

/**
Reads a VRML 97 file, with the files and images it names from the local
file system. Warnings and losses go to the log.
@throws java::IOException when it cannot be read or has an error, with the
first error and its line
*/
static void importWrl(const java::File& sceneFile, SimpleScene* scene)
{
    java::String path = sceneFile.getAbsolutePath();
    FilePersistenceElement* source =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == nullptr ) {
        throw java::IOException(java::String("VRML file \"") + path + "\" cannot be read");
    }
    WrlFileResourceProvider provider;
    java::ArrayList<WrlDiagnostic> diagnostics;
    bool read = PersistenceWrl::importEnvironment(source, path, &provider, scene, &diagnostics);
    source->close();
    delete source;
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        const WrlDiagnostic& diagnostic = diagnostics.get(i);
        if ( !read && diagnostic.isError() ) {
            throw java::IOException(path + ": " + diagnostic.toString());
        }
        Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "importEnvironment",
                              path + ": " + diagnostic.toString());
    }
}

void
EnvironmentPersistence::importEnvironment(const java::File& sceneFile, SimpleScene* scene)
{
    char* extC = extractExtensionFromFile(sceneFile);
    java::String ext = (extC != 0) ? java::String(extC) : java::String();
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
    if (ext.equals("wrl")) {
        importWrl(sceneFile, scene);
        return;
    }

    Logger::reportMessage("EnvironmentPersistence", 1,
                          "importEnvironment",
                          "Unsupported scene extension in C++ port");
}

void
EnvironmentPersistence::exportEnvironmentObj(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterObj::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentGts(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterGts::exportEnvironment(outputStream, scene);
}

void
EnvironmentPersistence::exportEnvironmentWrl(java::OutputStream& outputStream, SimpleScene* scene)
{
    FilePersistenceElement destination(&outputStream);
    java::ArrayList<WrlDiagnostic> diagnostics;
    PersistenceWrl::exportEnvironment(&destination, *scene, WrlExportConfiguration(), &diagnostics);
    for ( long i = 0; i < diagnostics.size(); i++ ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "exportEnvironmentWrl",
                              diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::exportEnvironmentVtk(java::OutputStream& outputStream, SimpleScene* scene)
{
    WriterVtk::exportEnvironment(outputStream, scene);
}
