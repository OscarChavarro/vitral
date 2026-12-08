#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"

BOOLEAN
PersistenceWrl::importEnvironment(
    PersistenceElement *source,
    const String &baseUrl,
    WrlResourceProvider *provider,
    SimpleScene *scene,
    ArrayList<WrlDiagnostic> *diagnostics)
{
    ArrayList<WrlDiagnostic> found;
    WrlDocument *document = ReaderWrl::readDocument(source, &found);
    BOOLEAN readable = document != NULL && !ReaderWrl::hasErrors(found);
    if ( readable ) {
        WrlSceneImporter::importScene(*document, baseUrl, provider, scene, &found);
    }
    delete document;
    if ( diagnostics != NULL ) {
        for ( long i = 0; i < found.size(); i++ ) {
            diagnostics->add(found.get(i));
        }
    }
    return readable;
}

BOOLEAN
PersistenceWrl::exportEnvironment(
    PersistenceElement *destination,
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    ArrayList<WrlDiagnostic> *diagnostics)
{
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnostics);
    BOOLEAN written = WriterWrl::writeDocument(*document, destination, configuration.getSignificantDigits());
    delete document;
    return written;
}
