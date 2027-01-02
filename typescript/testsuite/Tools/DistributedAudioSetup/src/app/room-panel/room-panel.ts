import {
    Component,
    DestroyRef,
    ElementRef,
    afterNextRender,
    computed,
    effect,
    inject,
    signal,
    untracked,
    viewChild,
} from "@angular/core";
import type { Device } from "../../room/Device";
import { DeviceModels } from "../../room/DeviceModels";
import type { MicrophoneSet } from "../../room/MicrophoneSet";
import type { CellView } from "../../interiors/CellView";
import type { InteriorDevices } from "../../interiors/InteriorDevices";
import type { PlacedKind } from "../../room/RoomEdits";
import { RoomView, type RoomTool } from "../../room/RoomView";
import type { WorldName } from "../../room/WebGLRoomRenderer";
import { SoundDrag } from "../../sounds/SoundDrag";
import { SoundLoader } from "../../sounds/SoundLoader";
import { SoundPath } from "../../sounds/SoundPath";
import { CellTree } from "../cell-tree/cell-tree";
import { EnvironmentPicker } from "../environment-picker/environment-picker";
import { InteriorState } from "../interior-state";
import { MicrophoneSets } from "../microphone-sets/microphone-sets";
import { SetupState, type SoundRequest } from "../setup-state";

/** How each thing that can be put is called in a sentence */
const PLACED_NAMES: Readonly<Record<PlacedKind, string>> = {
    loudspeaker: "loudspeaker",
    microphone: "microphone",
    virtualSource: "source of sound",
    virtualMicrophone: "microphone",
    head: "head",
};

/** The two worlds, each one in a tab, where the sound chosen in the page is played and dropped onto the devices */
@Component({
    selector: "app-room-panel",
    imports: [CellTree, EnvironmentPicker, MicrophoneSets],
    templateUrl: "./room-panel.html",
    styleUrl: "./room-panel.sass",
})
export class RoomPanel {
    protected readonly state = inject(SetupState);
    private readonly interior = inject(InteriorState);
    private readonly canvas = viewChild.required<ElementRef<HTMLCanvasElement>>("canvas");
    private readonly models = new DeviceModels();
    private readonly view = new RoomView(
        this.models,
        {
            roomChanged: () => this.interior.editor.deviceSelected(),
            deviceChosen: (device) => this.showSoundOf(device),
            reportError: (message) => this.error.set(message),
        },
        this.interior.editor,
    );
    private loading = new AbortController();
    /** The path of the sound that the player has */
    private shownPath: string | null = null;

    protected readonly tabs: readonly { readonly world: WorldName; readonly title: string }[] = [
        { world: "real", title: "Real world" },
        { world: "virtual", title: "Virtual world" },
    ];
    /** Changes when the worlds do, because they are not signals */
    protected readonly revision = this.interior.revision;
    /** The devices of the virtual world are edited only with the tools of sound */
    protected readonly isSoundMode = computed(
        () => this.interior.revision() >= 0 && this.interior.editor.getMode() === "mode-sound",
    );
    protected readonly status = signal<string | null>(null);
    protected readonly error = signal<string | null>(null);

    constructor() {
        const stopModels = this.models.load(
            () => this.view.modelsChanged(),
            (message) => this.error.set(message),
        );
        const { editor } = this.interior;
        editor.setHost({
            chooseSoundTool: (tool) => this.state.tool.set(tool as RoomTool),
            removeSelectedDevice: () => this.view.removeSelected(),
            download: (address, fileName) => {
                const link = document.createElement("a");
                link.href = address;
                link.download = fileName;
                link.click();
            },
        });
        editor.addListener(() => {
            this.view.draw();
            this.updateHint();
        });
        editor.session.connect();
        inject(DestroyRef).onDestroy(() => {
            editor.session.close();
            stopModels();
            this.loading.abort();
            this.view.dispose();
            this.state.hint.set("");
        });
        afterNextRender(() => {
            this.view
                .attach(this.canvas().nativeElement)
                .catch((error: unknown) => this.error.set(RoomPanel.messageOf(error)));
        });
        effect(() => {
            const request = this.state.soundRequest();
            if (request !== null) {
                void this.showSound(request);
            }
        });
        effect(() => {
            const world = this.state.world();
            untracked(() => this.view.showWorld(world));
        });
        effect(() => {
            const tool = this.state.tool();
            untracked(() => {
                this.view.setTool(tool);
                this.interior.editor.soundToolChanged(tool);
                this.updateHint();
            });
        });
    }

    /** The browser allows the drop only while the pointer is over a device that takes sounds */
    protected onDragOver(event: DragEvent): void {
        if (SoundDrag.hasSound(event.dataTransfer) && this.view.setDropTargetAt(event) !== null) {
            event.preventDefault();
            event.dataTransfer!.dropEffect = "copy";
        }
    }

    protected onDragLeave(): void {
        this.view.setDropTargetAt(null);
    }

    protected onDrop(event: DragEvent): void {
        const device = SoundDrag.hasSound(event.dataTransfer) ? this.view.setDropTargetAt(event) : null;
        this.view.setDropTargetAt(null);
        if (device !== null) {
            event.preventDefault();
            const sound = SoundDrag.read(event.dataTransfer!);
            this.view.setSoundOf(device, sound);
            // The other modes of the virtual world have their own selection
            if (this.state.world() === "real" || this.isSoundMode()) {
                this.view.select(device);
            }
            this.state.soundRequest.set({ sound, deviceName: device.getName() });
        }
    }

    /** The head of who walks in the virtual world, or null */
    protected readonly listener = computed<MicrophoneSet | null>(() => {
        this.revision();
        return this.interior.editor.getListener();
    });

    protected getDevices(): InteriorDevices | null {
        return this.interior.editor.getDevices();
    }

    /** The cells of the space, while they are shown, or null */
    protected readonly cells = computed<CellView | null>(() =>
        this.revision() >= 0 ? this.interior.editor.getCells() : null,
    );

    protected select(target: Device | MicrophoneSet): void {
        this.view.select(target);
    }

    /** The arrows go from a tab to the other */
    protected onTabKeydown(event: KeyboardEvent): void {
        if (event.key === "ArrowLeft" || event.key === "ArrowRight") {
            const world = this.state.world() === "real" ? "virtual" : "real";
            this.state.showWorld(world);
            document.getElementById("tab-" + world)?.focus();
            event.preventDefault();
        }
    }

    private showSoundOf(device: Device | null): void {
        const sound = device?.getSound() ?? null;
        if (device !== null && sound !== null) {
            this.state.soundRequest.set({ sound, deviceName: device.getName() });
        }
    }

    private async showSound(request: SoundRequest): Promise<void> {
        const { sound, deviceName } = request;
        const title = deviceName === null ? sound.name : deviceName + ": " + sound.name;
        this.loading.abort();
        this.error.set(null);
        this.status.set(null);
        if (sound.path === this.shownPath) {
            this.view.setSoundTitle(title);
            return;
        }
        const loading = new AbortController();
        this.loading = loading;
        this.shownPath = null;
        this.view.showSound(null, "");
        if (sound.isLost === true) {
            this.error.set(`${title} is not played: ${SoundPath.textOf(sound.path)} is not in the folder of sounds.`);
            return;
        }
        this.status.set("Loading " + sound.name + "…");
        try {
            const samples = await SoundLoader.load(sound, loading.signal);
            this.view.showSound(samples, title);
            this.shownPath = sound.path;
        } catch (error) {
            if (!loading.signal.aborted) {
                this.error.set(sound.name + " is not shown. " + RoomPanel.messageOf(error));
            }
        } finally {
            if (!loading.signal.aborted) {
                this.status.set(null);
            }
        }
    }

    private updateHint(): void {
        this.state.hint.set(this.hintOf(this.state.tool(), this.state.world() === "real"));
    }

    private hintOf(tool: RoomTool, isReal: boolean): string {
        const room = this.view.getRoom();
        const name = room.getSelected()?.getName() ?? null;
        if (tool !== "select" && tool !== "translate" && tool !== "rotate") {
            return `Click on the floor to put a ${PLACED_NAMES[tool]}.${isReal ? "" : " Q and E turn it."} Escape ends.`;
        }
        if (room.getDevices().length === 0) {
            return isReal
                ? "The copy of your room is empty: put your loudspeakers and your microphones."
                : "The virtual world is empty: put sources, microphones or heads.";
        }
        if (tool === "select") {
            return name === null
                ? `Click on something, or drag a sound onto a ${isReal ? "loudspeaker" : "source"}.`
                : name + " is selected." + (isReal ? "" : " Q and E turn it.") + " Delete removes it.";
        }
        const action = tool === "translate" ? "move" : "rotate";
        return name === null
            ? `Click on something to ${action} it.`
            : `Drag the axes to ${action} ${name}, or type its numbers and press Enter.`;
    }

    private static messageOf(error: unknown): string {
        return error instanceof Error ? error.message : String(error);
    }
}
