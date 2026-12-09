#include <ctype.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/io/geometry/EnvironmentPersistence.h"
#include "java/io/ByteArrayOutputStream.h"
#include "vsdk/toolkit/io/GzipPersistenceElement.h"
#include "vsdk/toolkit/io/geometry/max3ds/Reader3ds.h"
#include "vsdk/toolkit/io/geometry/obj/ReaderObj.h"
#include "vsdk/toolkit/io/geometry/ply/ReaderPly.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlFileResourceProvider.h"
#include "vsdk/toolkit/io/geometry/gts/WriterGts.h"
#include "vsdk/toolkit/io/geometry/obj/WriterObj.h"
#include "vsdk/toolkit/io/geometry/vtk/WriterVtk.h"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"

/**
Gives a problem (where Java and the C++ port throw) to `problem`, or to the
log when there is no place for it.
*/
static void
reportProblem(String* problem, const String& text)
{
    if ( problem != NULL ) {
        *problem = text;
        return;
    }
    Logger::reportMessage("EnvironmentPersistence", Logger::ERROR, "importEnvironment", text);
}

// Reads a 3DS file with the texture images of its folder. Where Java throws
// (the file cannot be read or is not a 3DS file) it reports the problem of
// `Reader3ds`.
static void
import3ds(const File& sceneFile, SimpleScene* scene, String* problem)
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
        reportProblem(problem, String("3DS file \"") + path + "\" cannot be read");
        return;
    }
    read = reader.importEnvironment(source, folder, sceneFile.getName(), scene);
    source->close();
    delete source;
    if ( !read ) {
        reportProblem(problem, reader.getReadProblem());
    }
}

/**
Sends a warning to `messages`, or to the log when there is no list.
*/
static void
reportWarning(ArrayList<String>* messages, const String& text)
{
    if ( messages != NULL ) {
        messages->add(text);
        return;
    }
    Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "importEnvironment", text);
}

/**
@param inflated where the bytes of a gzip-compressed file go: it must live
as long as the element
@param problem receives why the file can not be read (where Java and the
C++ port throw an IOException)
@return the element of a VRML file to read: the file, or the bytes it
inflates to when it is gzip-compressed, to be deleted by the caller; NULL,
with the problem, when it cannot be read, or is compressed and cannot be
inflated
*/
static PersistenceElement*
openWrl(const String& path, ByteArrayOutputStream& inflated, String* problem)
{
    FilePersistenceElement* file =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == NULL ) {
        *problem = String("VRML file \"") + path + "\" cannot be read";
        return NULL;
    }
    if ( !GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return file;
    }
    if ( !GzipPersistenceElement::isAvailable() ) {
        file->close();
        delete file;
        *problem = String("VRML file \"") + path +
            "\" is compressed with gzip, and this build of VITRAL has no zlib";
        return NULL;
    }
    // Inflated whole before reading, so a corrupt stream is found before
    // anything is added to the scene
    GzipPersistenceElement* gzip = GzipPersistenceElement::of(file);
    int value = 0;
    while ( gzip->readUInt8(&value) == PERSISTENCE_OK ) {
        inflated.write(value);
    }
    String gzipProblem = gzip->getProblem();
    gzip->close();
    delete gzip;
    if ( !gzipProblem.isEmpty() ) {
        *problem = path + ": " + gzipProblem;
        return NULL;
    }
    return FilePersistenceElement::ofBytes(inflated.toByteArray(), inflated.size());
}

/**
Reads a VRML 97 file (plain or gzip-compressed), with the files and images
it names from the local file system. Where Java and the C++ port throw (it
cannot be read or has an error) it gives the problem, with the first error
and its line; nothing is added to the scene then.
*/
static void
importWrl(const File& sceneFile, SimpleScene* scene,
          ArrayList<String>* messages, String* problem)
{
    String path = sceneFile.getAbsolutePath();
    ByteArrayOutputStream inflated;
    String openProblem;
    PersistenceElement* source = openWrl(path, inflated, &openProblem);
    if ( source == NULL ) {
        reportProblem(problem, openProblem);
        return;
    }
    WrlFileResourceProvider provider;
    ArrayList<WrlDiagnostic> diagnostics;
    BOOLEAN read = PersistenceWrl::importEnvironment(source, path, &provider, scene, &diagnostics);
    source->close();
    delete source;
    long i;
    for ( i = 0; i < diagnostics.size(); i++ ) {
        const WrlDiagnostic& diagnostic = diagnostics.get(i);
        if ( !read && diagnostic.isError() ) {
            reportProblem(problem, sceneFile.getName() + ": " + diagnostic.toString());
            return;
        }
    }
    for ( i = 0; i < diagnostics.size(); i++ ) {
        reportWarning(messages, sceneFile.getName() + ": " + diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::importEnvironment(const File& sceneFile, SimpleScene* scene)
{
    importEnvironment(sceneFile, scene, NULL, NULL);
}

void
EnvironmentPersistence::importEnvironment(const File& sceneFile, SimpleScene* scene,
                                          ArrayList<String>* messages, String* problem)
{
    if ( problem != NULL ) {
        *problem = String();
    }
    char* extC = extractExtensionFromFile(sceneFile);
    String ext;
    if ( extC != 0 ) ext = String(extC);
    if ( extC != 0 ) free(extC);
    ext = ext.toLowerCase();

    if (ext.equals("obj")) {
        ReaderObj::importEnvironment(sceneFile, scene, problem);
        return;
    }
    if (ext.equals("ply")) {
        ReaderPly::importEnvironment(sceneFile, scene);
        return;
    }
    if (ext.equals("3ds")) {
        import3ds(sceneFile, scene, problem);
        return;
    }
    if ( ext.equals("wrl") || ext.equals("wrz") ||
         (ext.equals("gz") && sceneFile.getName().toLowerCase().endsWith(".wrl.gz")) ) {
        importWrl(sceneFile, scene, messages, problem);
        return;
    }

    reportWarning(messages, sceneFile.getName() + ": unsupported scene extension in C++ port");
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
EnvironmentPersistence::exportEnvironmentWrl(OutputStream& outputStream, SimpleScene* scene)
{
    FilePersistenceElement destination(&outputStream);
    ArrayList<WrlDiagnostic> diagnostics;
    PersistenceWrl::exportEnvironment(&destination, *scene, WrlExportConfiguration(), &diagnostics);
    long i;
    for ( i = 0; i < diagnostics.size(); i++ ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "exportEnvironmentWrl",
                              diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::exportEnvironmentVtk(OutputStream& outputStream, SimpleScene* scene)
{
    WriterVtk::exportEnvironment(outputStream, scene);
}
