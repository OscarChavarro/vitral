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
Gives a problem (where Java and the C++ port throw) to `problemRef`, or to the
log when there is no place for it.
*/
/// BORROW: `problemRef`: valid during the call; never deleted here.
static void
reportProblem(String* problemRef, const String& text)
{
    if ( problemRef != NULL ) {
        *problemRef = text;
        return;
    }
    Logger::reportMessage("EnvironmentPersistence", Logger::ERROR, "importEnvironment", text);
}

// Reads a 3DS file with the texture images of its folder. Where Java throws
// (the file cannot be read or is not a 3DS file) it reports the problem of
// `Reader3ds`.
/// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during the
/// import.
/// BORROW: `problemRef`: valid during the call; never deleted here.
static void
import3ds(const File& sceneFile, SimpleScene* sceneRef, String* problemRef)
{
    String path = sceneFile.getAbsolutePath();
    String folder(".");
    /// OWN: deleted in this function, handed to `dataRef`.
    FilePersistenceElement* source;
    Reader3ds reader;
    BOOLEAN read;
    int slash = path.lastIndexOf('/');

    if ( slash >= 0 ) {
        folder = path.substring(0, slash);
    }
    source = FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( source == NULL ) {
        reportProblem(problemRef, String("3DS file \"") + path + "\" cannot be read");
        return;
    }
    read = reader.importEnvironment(source, folder, sceneFile.getName(), sceneRef);
    source->close();
    delete source;
    if ( !read ) {
        reportProblem(problemRef, reader.getReadProblem());
    }
}

/**
Sends a warning to `messagesRef`, or to the log when there is no list.
*/
/// BORROW: `messagesRef`: valid during the call; never deleted here.
static void
reportWarning(ArrayList<String>* messagesRef, const String& text)
{
    if ( messagesRef != NULL ) {
        messagesRef->add(text);
        return;
    }
    Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "importEnvironment", text);
}

/**
@param inflated where the bytes of a gzip-compressed file go: it must live
as long as the element
@param problemRef receives why the file can not be read (where Java and the
C++ port throw an IOException)
@return the element of a VRML file to read: the file, or the bytes it
inflates to when it is gzip-compressed, to be deleted by the caller; NULL,
with the problem, when it cannot be read, or is compressed and cannot be
inflated
*/
/// BORROW: `problemRef`: valid during the call; never deleted here.
/// OWN (return): new element; the caller deletes it.
static PersistenceElement*
openWrl(const String& path, ByteArrayOutputStream& inflated, String* problemRef)
{
    /// OWN: deleted in this function, handed to `compressed`, returned to the caller.
    FilePersistenceElement* file =
        FilePersistenceElement::open(path.c_str(), FilePersistenceElement::OPEN_READ);
    if ( file == NULL ) {
        *problemRef = String("VRML file \"") + path + "\" cannot be read";
        return NULL;
    }
    if ( !GzipPersistenceElement::startsWithGzipMagic(file) ) {
        return file;
    }
    if ( !GzipPersistenceElement::isAvailable() ) {
        file->close();
        delete file;
        *problemRef = String("VRML file \"") + path +
            "\" is compressed with gzip, and this build of VITRAL has no zlib";
        return NULL;
    }
    // Inflated whole before reading, so a corrupt stream is found before
    // anything is added to the scene
    /// OWN: deleted in this function.
    GzipPersistenceElement* gzip = GzipPersistenceElement::of(file);
    int value = 0;
    while ( gzip->readUInt8(&value) == PERSISTENCE_OK ) {
        inflated.write(value);
    }
    String gzipProblem = gzip->getProblem();
    gzip->close();
    delete gzip;
    if ( !gzipProblem.isEmpty() ) {
        *problemRef = path + ": " + gzipProblem;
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
/// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during the
/// import.
/// BORROW: `messagesRef`, `problemRef`: valid during the call; never deleted here.
static void
importWrl(const File& sceneFile, SimpleScene* sceneRef,
          ArrayList<String>* messagesRef, String* problemRef)
{
    String path = sceneFile.getAbsolutePath();
    ByteArrayOutputStream inflated;
    String openProblem;
    /// OWN: deleted in this function after the import.
    PersistenceElement* source = openWrl(path, inflated, &openProblem);
    if ( source == NULL ) {
        reportProblem(problemRef, openProblem);
        return;
    }
    WrlFileResourceProvider provider;
    ArrayList<WrlDiagnostic> diagnostics;
    BOOLEAN read = PersistenceWrl::importEnvironment(source, path, &provider, sceneRef, &diagnostics);
    source->close();
    delete source;
    long i;
    for ( i = 0; i < diagnostics.size(); i++ ) {
        const WrlDiagnostic& diagnostic = diagnostics.get(i);
        if ( !read && diagnostic.isError() ) {
            reportProblem(problemRef, sceneFile.getName() + ": " + diagnostic.toString());
            return;
        }
    }
    for ( i = 0; i < diagnostics.size(); i++ ) {
        reportWarning(messagesRef, sceneFile.getName() + ": " + diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::importEnvironment(const File& sceneFile, SimpleScene* sceneRef)
{
    importEnvironment(sceneFile, sceneRef, NULL, NULL);
}

void
EnvironmentPersistence::importEnvironment(const File& sceneFile, SimpleScene* sceneRef,
                                          ArrayList<String>* messagesRef, String* problemRef)
{
    if ( problemRef != NULL ) {
        *problemRef = String();
    }
    /// OWN: deleted in this function.
    char* extC = extractExtensionFromFile(sceneFile);
    String ext;
    if ( extC != 0 ) ext = String(extC);
    if ( extC != 0 ) free(extC);
    ext = ext.toLowerCase();

    if (ext.equals("obj")) {
        ReaderObj::importEnvironment(sceneFile, sceneRef, problemRef);
        return;
    }
    if (ext.equals("ply")) {
        ReaderPly::importEnvironment(sceneFile, sceneRef);
        return;
    }
    if (ext.equals("3ds")) {
        import3ds(sceneFile, sceneRef, problemRef);
        return;
    }
    if ( ext.equals("wrl") || ext.equals("wrz") ||
         (ext.equals("gz") && sceneFile.getName().toLowerCase().endsWith(".wrl.gz")) ) {
        importWrl(sceneFile, sceneRef, messagesRef, problemRef);
        return;
    }

    reportWarning(messagesRef, sceneFile.getName() + ": unsupported scene extension in C++ port");
}

void
EnvironmentPersistence::exportEnvironmentObj(OutputStream& outputStream, SimpleScene* sceneRef)
{
    WriterObj::exportEnvironment(outputStream, sceneRef);
}

void
EnvironmentPersistence::exportEnvironmentGts(OutputStream& outputStream, SimpleScene* sceneRef)
{
    WriterGts::exportEnvironment(outputStream, sceneRef);
}

void
EnvironmentPersistence::exportEnvironmentWrl(OutputStream& outputStream, SimpleScene* sceneRef)
{
    FilePersistenceElement destination(&outputStream);
    ArrayList<WrlDiagnostic> diagnostics;
    PersistenceWrl::exportEnvironment(&destination, *sceneRef, WrlExportConfiguration(), &diagnostics);
    long i;
    for ( i = 0; i < diagnostics.size(); i++ ) {
        Logger::reportMessage("EnvironmentPersistence", Logger::WARNING, "exportEnvironmentWrl",
                              diagnostics.get(i).toString());
    }
}

void
EnvironmentPersistence::exportEnvironmentVtk(OutputStream& outputStream, SimpleScene* sceneRef)
{
    WriterVtk::exportEnvironment(outputStream, sceneRef);
}
