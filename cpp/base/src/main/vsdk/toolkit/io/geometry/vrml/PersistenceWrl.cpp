#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/io/geometry/vrml/PersistenceWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/ReaderWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WriterWrl.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneExporter.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlSceneImporter.h"

bool
PersistenceWrl::importEnvironment(
    PersistenceElement *sourceRef,
    const java::String &baseUrl,
    WrlResourceProvider *providerRef,
    SimpleScene *sceneRef,
    java::ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    java::ArrayList<WrlDiagnostic> found;
    /// OWN: deleted in this function.
    WrlDocument *document = ReaderWrl::readDocument(sourceRef, &found);
    bool readable = document != nullptr && !ReaderWrl::hasErrors(found);
    if ( readable ) {
        WrlSceneImporter::importScene(*document, baseUrl, providerRef, sceneRef, &found);
    }
    delete document;
    if ( diagnosticsRef != nullptr ) {
        for ( long i = 0; i < found.size(); i++ ) {
            diagnosticsRef->add(found.get(i));
        }
    }
    return readable;
}

bool
PersistenceWrl::exportEnvironment(
    PersistenceElement *destinationRef,
    const SimpleScene &scene,
    const WrlExportConfiguration &configuration,
    java::ArrayList<WrlDiagnostic> *diagnosticsRef)
{
    /// OWN: deleted in this function.
    WrlDocument *document = WrlSceneExporter::exportScene(scene, configuration, diagnosticsRef);
    bool written = WriterWrl::writeDocument(*document, destinationRef, configuration.getSignificantDigits());
    delete document;
    return written;
}
