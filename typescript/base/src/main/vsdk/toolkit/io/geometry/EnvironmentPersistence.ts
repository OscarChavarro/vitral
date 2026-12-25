import type { OutputStream } from "../../../../java/io/OutputStream.js";
import type { SimpleScene } from "../../environment/scene/SimpleScene.js";
import { FilePersistenceElement } from "../FilePersistenceElement.js";
import { WriterGts } from "./gts/WriterGts.js";
import { WriterObj } from "./obj/WriterObj.js";
import { WriterVtk } from "./vtk/WriterVtk.js";
import { ArrayList } from "../../../../java/util/ArrayList.js";
import { Logger } from "../../common/logging/Logger.js";
import { PersistenceWrl } from "./vrml/PersistenceWrl.js";
import type { WrlDiagnostic } from "./vrml/WrlDiagnostic.js";
import { WrlExportConfiguration } from "./vrml/WrlExportConfiguration.js";

/**
The stream half of `vsdk.toolkit.io.geometry.EnvironmentPersistence`: the
writers of a scene, which work over an `OutputStream` on every platform.

Java's `importEnvironment(File, SimpleScene)` names a file of the file system,
so its counterpart lives with each platform: `WebEnvironmentPersistence` of
`@vitral/webgl` imports a resource named by a URL (or given as bytes).
*/
export class EnvironmentPersistence extends FilePersistenceElement {
    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironmentObj(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        WriterObj.exportEnvironment(inOutputStream, inSceneRef);
    }

    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironmentGts(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        WriterGts.exportEnvironment(inOutputStream, inSceneRef);
    }

    /**
    The scene as VRML 97, with the default `WrlExportConfiguration`; losses
    go to the log
    */
    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironmentWrl(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        const destination = new FilePersistenceElement(inOutputStream);
        const diagnostics = new ArrayList<WrlDiagnostic>();
        PersistenceWrl.exportEnvironment(destination, inSceneRef, new WrlExportConfiguration(), diagnostics);
        destination.flush();
        for (let i = 0; i < diagnostics.size(); i++) {
            Logger.reportMessage(
                "EnvironmentPersistence",
                Logger.WARNING,
                "exportEnvironmentWrl",
                diagnostics.get(i).toString(),
            );
        }
    }

    /// BORROW: `inSceneRef`: valid during the call
    public static exportEnvironmentVtk(inOutputStream: OutputStream, inSceneRef: SimpleScene): void {
        WriterVtk.exportEnvironment(inOutputStream, inSceneRef);
    }
}
