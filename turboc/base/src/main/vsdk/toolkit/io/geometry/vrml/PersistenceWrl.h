#ifndef __PERSISTENCE_WRL__
#define __PERSISTENCE_WRL__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/io/PersistenceElement.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlDiagnostic.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlExportConfiguration.h"
#include "vsdk/toolkit/io/geometry/vrml/WrlResourceProvider.h"

/**
Entry point of the VRML 97 package: a `.wrl` file to a `SimpleScene` and
back, through `PersistenceElement`s only. The files and images that a
document names come from a `WrlResourceProvider`. Callers that want the
document itself use `ReaderWrl`, `WriterWrl`, `WrlSceneImporter` and
`WrlSceneExporter`.
*/
class PersistenceWrl {
  public:
  private:
    PersistenceWrl();
  public:

    /**
    Reads a VRML 97 document and adds its scene to `sceneRef`
    (`WrlSceneImporter`). A document with an error adds nothing.
    @param baseUrl the URL of the document, for the URLs it names
    @param providerRef gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnosticsRef where problems and losses are added, with their
    lines; may be nullptr
    @return false when the document has an error and the scene was left as
    it was
    */
    /// BORROW: `sourceRef`: data of the caller, valid during the read; never deleted here.
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import; never
    /// deleted here.
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `diagnosticsRef`: valid during the call; never deleted here.
    static BOOLEAN importEnvironment(
        PersistenceElement *sourceRef,
        const String &baseUrl,
        WrlResourceProvider *providerRef,
        SimpleScene *sceneRef,
        ArrayList<WrlDiagnostic> *diagnosticsRef);

    /**
    Writes the scene as a VRML 97 document (`WrlSceneExporter`, then
    `WriterWrl` with the significant digits of the configuration).
    @param diagnosticsRef where the losses of the export are added; may be
    nullptr
    @return false when the destination can not be written
    */
    /// BORROW: `destinationRef`: destination of the caller; valid during the write; never deleted
    /// here.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null;
    /// never deleted here.
    static BOOLEAN exportEnvironment(
        PersistenceElement *destinationRef,
        const SimpleScene &scene,
        const WrlExportConfiguration &configuration,
        ArrayList<WrlDiagnostic> *diagnosticsRef);
};

#endif
