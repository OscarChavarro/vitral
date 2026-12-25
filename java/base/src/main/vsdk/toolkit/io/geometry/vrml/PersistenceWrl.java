package vsdk.toolkit.io.geometry.vrml;

import java.util.ArrayList;
import vsdk.toolkit.environment.scene.SimpleScene;
import vsdk.toolkit.io.PersistenceElement;

/**
Entry point of the VRML 97 package: a `.wrl` file to a `SimpleScene` and
back, through `PersistenceElement`s only. The files and images that a
document names come from a `WrlResourceProvider`. Callers that want the
document itself use `ReaderWrl`, `WriterWrl`, `WrlSceneImporter` and
`WrlSceneExporter`.
*/
public class PersistenceWrl {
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
    /// BORROW: `sourceRef`: data of the caller, valid during the read.
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import.
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during
    /// the import.
    /// BORROW: `diagnosticsRef`: valid during the call.
    public static boolean importEnvironment(PersistenceElement sourceRef, String baseUrl, WrlResourceProvider providerRef, SimpleScene sceneRef, ArrayList<WrlDiagnostic> diagnosticsRef)
    {
        ArrayList<WrlDiagnostic> found = new ArrayList<WrlDiagnostic>();
        /// OWN: used only in this method; released at its end.
        WrlDocument document = ReaderWrl.readDocument(sourceRef, found);
        boolean readable = document != null && !ReaderWrl.hasErrors(found);
        if ( readable ) {
            WrlSceneImporter.importScene(document, baseUrl, providerRef, sceneRef, found);
        }
        if ( diagnosticsRef != null ) {
            for ( int i = 0; i < found.size(); i++ ) {
                diagnosticsRef.add(found.get(i));
            }
        }
        return readable;
    }

    /**
    Writes the scene as a VRML 97 document (`WrlSceneExporter`, then
    `WriterWrl` with the significant digits of the configuration).
    @param diagnosticsRef where the losses of the export are added; may be
    nullptr
    @return false when the destination can not be written
    */
    /// BORROW: `destinationRef`: destination of the caller; valid during the write.
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null.
    public static boolean exportEnvironment(PersistenceElement destinationRef, SimpleScene scene, WrlExportConfiguration configuration, ArrayList<WrlDiagnostic> diagnosticsRef)
    {
        /// OWN: used only in this method; released at its end.
        WrlDocument document = WrlSceneExporter.exportScene(scene, configuration, diagnosticsRef);
        boolean written = WriterWrl.writeDocument(document, destinationRef, configuration.getSignificantDigits());
        return written;
    }
}
