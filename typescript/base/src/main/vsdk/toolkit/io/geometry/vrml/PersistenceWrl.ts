import { ArrayList } from "../../../../../java/util/ArrayList.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { ReaderWrl } from "./ReaderWrl.js";
import type { SimpleScene } from "../../../environment/scene/SimpleScene.js";
import { WriterWrl } from "./WriterWrl.js";
import type { WrlDiagnostic } from "./WrlDiagnostic.js";
import type { WrlDocument } from "./WrlDocument.js";
import type { WrlExportConfiguration } from "./WrlExportConfiguration.js";
import type { WrlResourceProvider } from "./WrlResourceProvider.js";
import { WrlSceneExporter } from "./WrlSceneExporter.js";
import { WrlSceneImporter } from "./WrlSceneImporter.js";

/**
Entry point of the VRML 97 package: a `.wrl` file to a `SimpleScene` and
back, through `PersistenceElement`s only. The files and images that a
document names come from a `WrlResourceProvider`. Callers that want the
document itself use `ReaderWrl`, `WriterWrl`, `WrlSceneImporter` and
`WrlSceneExporter`.
*/
export class PersistenceWrl {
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
    /// BORROW: `sourceRef`: data of the caller, valid during the read
    /// BORROW: `providerRef`: provider of the caller, or null; valid during the import
    /// BORROW: `sceneRef`: scene of the caller, which receives the imported elements; valid during the import
    /// BORROW: `diagnosticsRef`: valid during the call
    public static importEnvironment(
        sourceRef: PersistenceElement,
        baseUrl: string,
        providerRef: WrlResourceProvider | null,
        sceneRef: SimpleScene,
        diagnosticsRef: ArrayList<WrlDiagnostic>,
    ): boolean {
        let found: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        /// OWN: released at the end of this function
        let document: WrlDocument | null = ReaderWrl.readDocument(sourceRef, found);
        let readable: boolean = document !== null && !ReaderWrl.hasErrors(found);
        if (readable) {
            WrlSceneImporter.importScene(document!, baseUrl, providerRef, sceneRef, found);
        }
        if (diagnosticsRef !== null) {
            for (let i: number = 0; i < found.size(); i++) {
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
    /// BORROW: `destinationRef`: destination of the caller; valid during the write
    /// BORROW: `diagnosticsRef`: list of the caller, where the problems are added; may be null
    public static exportEnvironment(
        destinationRef: PersistenceElement,
        scene: SimpleScene,
        configuration: WrlExportConfiguration,
        diagnosticsRef: ArrayList<WrlDiagnostic>,
    ): boolean {
        /// OWN: released at the end of this function
        let document: WrlDocument | null = WrlSceneExporter.exportScene(scene, configuration, diagnosticsRef);
        let written: boolean = WriterWrl.writeDocument(document!, destinationRef, configuration.getSignificantDigits());
        return written;
    }
}
