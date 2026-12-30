import { Injectable, signal } from "@angular/core";
import type { RoomTool } from "../room/RoomView";
import type { WorldName } from "../room/WebGLRoomRenderer";
import type { SoundEntry } from "../sounds/SoundEntry";

/** A sound to be shown in the player: each request is a new object, also for the same sound */
export interface SoundRequest {
    readonly sound: SoundEntry;
    /** The name of the loudspeaker or the source that has it, or null when it was chosen in the folders */
    readonly deviceName: string | null;
}

/** What the parts of the page share */
@Injectable({ providedIn: "root" })
export class SetupState {
    /** The sound of the player, or null while none was chosen */
    readonly soundRequest = signal<SoundRequest | null>(null);
    /** The world that is shown */
    readonly world = signal<WorldName>("real");
    /** What a click in the room does */
    readonly tool = signal<RoomTool>("select");
    /** What the user can do now */
    readonly hint = signal("");

    /** Shows a world; its tools are not the ones of the other */
    showWorld(world: WorldName): void {
        if (world !== this.world()) {
            this.tool.set("select");
            this.world.set(world);
        }
    }
}
