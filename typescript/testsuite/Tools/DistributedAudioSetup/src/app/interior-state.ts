import { Injectable, signal } from "@angular/core";
import { InteriorEditor } from "../interiors/InteriorEditor";

/** The editor of the building, for the parts of the page that show it */
@Injectable({ providedIn: "root" })
export class InteriorState {
    readonly editor = new InteriorEditor();
    /** Changes when the editor does, because it has no signals */
    readonly revision = signal(0);

    constructor() {
        this.editor.addListener(() => this.revision.update((revision) => revision + 1));
    }
}
