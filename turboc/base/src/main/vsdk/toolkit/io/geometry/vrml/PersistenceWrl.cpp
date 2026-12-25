#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"

BOOLEAN
PersistenceWrl::importEnvironment(
    PersistenceElement *sourceRef,
    const String &baseUrl,
    WrlResourceProvider *providerRef,
    SimpleScene *sceneRef,
    ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    ArrayList<WrlDiagnostic> found;
    /// OWN: deleted in this function.
    WrlDocument *document = ReaderWrl::readDocument(sourceRef, &found);
    BOOLEAN readable = document != NULL && !ReaderWrl::hasErrors(found);
    if ( readable ) {
        WrlSceneImporter::importScene(*document, baseUrl, providerRef, sceneRef, &found);
    }
    delete document;
    if ( diagnosticsRef != NULL ) {
        for ( long i = 0; i < found.size(); i++ ) {
            diagnosticsRef->add(found.get(i));
        }
    }
    return readable;
}

BOOLEAN
PersistenceWrl::exportEnvironment(
    PersistenceElement *destinationRef,
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    /// OWN: deleted in this function.
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnosticsRef);
    BOOLEAN written = WriterWrl::writeDocument(*document, destinationRef, configuration.getSignificantDigits());
    delete document;
    return written;
}
