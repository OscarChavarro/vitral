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
    Reads a VRML 97 document and adds its scene to `scene`
    (`WrlSceneImporter`). A document with an error adds nothing.
    @param baseUrl the URL of the document, for the URLs it names
    @param provider gives the files and images the document names; may be
    nullptr: then they are reported and left out
    @param diagnostics where problems and losses are added, with their
    lines; may be nullptr
    @return false when the document has an error and the scene was left as
    it was
    */
    public static importEnvironment(
        source: PersistenceElement,
        baseUrl: string,
        provider: WrlResourceProvider | null,
        scene: SimpleScene,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): boolean {
        let found: ArrayList<WrlDiagnostic> = new ArrayList<WrlDiagnostic>();
        let document: WrlDocument | null = ReaderWrl.readDocument(source, found);
        let readable: boolean = document !== null && !ReaderWrl.hasErrors(found);
        if (readable) {
            WrlSceneImporter.importScene(document!, baseUrl, provider, scene, found);
        }
        if (diagnostics !== null) {
            for (let i: number = 0; i < found.size(); i++) {
                diagnostics.add(found.get(i));
            }
        }
        return readable;
    }

    /**
    Writes the scene as a VRML 97 document (`WrlSceneExporter`, then
    `WriterWrl` with the significant digits of the configuration).
    @param diagnostics where the losses of the export are added; may be
    nullptr
    @return false when the destination can not be written
    */
    public static exportEnvironment(
        destination: PersistenceElement,
        scene: SimpleScene,
        configuration: WrlExportConfiguration,
        diagnostics: ArrayList<WrlDiagnostic>,
    ): boolean {
        let document: WrlDocument | null = WrlSceneExporter.exportScene(scene, configuration, diagnostics);
        let written: boolean = WriterWrl.writeDocument(document!, destination, configuration.getSignificantDigits());
        return written;
    }
}
