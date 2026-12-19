import {
    DmxGusPatchMapPersistence,
    GeneralMidi,
    GuiViewerController,
    type GuiViewerListener,
    GusPatchElementPath,
    GusPatchPersistence,
    InstrumentViewController,
    type SampledInstrument,
    SampledInstrumentMap,
    SampledInstrumentPart,
    SampledInstrumentView,
    SampledInstrumentViewPainter,
} from "@vitral/base";
import { WaveTableLiveEngine } from "../../../media/music/WaveTableLiveEngine.js";
import { WaveTableMidiOutput } from "../../../media/music/WaveTableMidiOutput.js";
import { HtmlInstrumentView } from "../../music/HtmlInstrumentView.js";
import type { AssetViewer, AssetViewerContext, AssetViewerModule } from "../AssetViewer.js";
import { GUS_PATCH_ASSET_VIEWER_DESCRIPTOR } from "./GusPatchAssetViewerDescriptor.js";

/**
Shows a patch of the Gravis UltraSound (`SampledInstrumentView`, of `@vitral/base`, in the 2D canvas of
`HtmlInstrumentView`): its recorded sounds, with their waves, their loops, their envelopes and their parameters, and a
piano that plays them with FluidSynth (`WaveTableLiveEngine`), under the wave of what is heard.

The list has all the instruments of the folder of the patch, as the file `ultramid.ini` of the driver of the card gives
them to the programs and the percussion of General MIDI. The other patches are companions, which are asked for when the
user chooses them; without that file, or when it does not name the patch, the patch is the program 0. When the user goes
to an instrument of another file, the host is asked to go to that file (`AssetViewerContext.movePrimary`).

The elements of `GusPatchElementPath` that the host selects are selected here, and what the user picks is asked to the
host, while the instrument shown is the one of the primary file.
*/
export class GusPatchAssetViewer extends GuiViewerController implements AssetViewer {
    /** The file that gives the patches to the programs, beside them */
    public static readonly MAP_FILE = "ultramid.ini";
    /** The milliseconds that an instrument is shown before the host goes to its file, so that it skips the passing ones */
    private static readonly MOVE_DELAY = 150;

    private host: HTMLElement | null = null;
    private context: AssetViewerContext | null = null;
    private view: SampledInstrumentView | null = null;
    private htmlView: HtmlInstrumentView | null = null;
    private engine: WaveTableLiveEngine | null = null;
    private listener: GuiViewerListener | null = null;
    private file = "";
    private path: string | null = null;
    private readonly asked = new Set<string>();
    private moveTimer: ReturnType<typeof setTimeout> | undefined;
    private moveFile = "";

    public attach(host: HTMLElement): Promise<void> {
        this.host = host;
        return Promise.resolve();
    }

    public async load(context: AssetViewerContext): Promise<void> {
        this.close();
        const { primary, primaryName } = context;
        const file = primaryName.replace(/\.[^.]*$/, "");
        primary.seek(0);
        const instrument = GusPatchPersistence.importPatch(primary, primary.length());
        const map = await GusPatchAssetViewer.mapOf(file, context);
        context.signal.throwIfAborted();
        this.context = context;
        this.open(map, file, instrument, primaryName);
    }

    private static async mapOf(file: string, context: AssetViewerContext): Promise<SampledInstrumentMap> {
        const input = await context.companions.open("patchMap", [GusPatchAssetViewer.MAP_FILE]);
        if (input !== null) {
            const map = DmxGusPatchMapPersistence.importPatchMap(
                input,
                input.length(),
                DmxGusPatchMapPersistence.UNLIMITED_MEMORY,
            );
            const files = map.getFiles();
            for (let i = 0; i < files.size(); i++) {
                if (files.get(i).toLowerCase() === file.toLowerCase()) {
                    return map;
                }
            }
        }
        const alone = new SampledInstrumentMap();
        alone.setProgramFile(0, file);
        return alone;
    }

    private open(map: SampledInstrumentMap, file: string, instrument: SampledInstrument, title: string): void {
        if (this.host === null) {
            return;
        }
        const view = new SampledInstrumentView(map, GusPatchPersistence.EXTENSION, title);
        const index = view.findInstrument(file);
        // The map may have the name in other letters
        this.file = view.getFile(index);
        this.moveFile = this.file;
        const engine = WaveTableMidiOutput.isAvailable()
            ? new WaveTableLiveEngine((error) => this.report(error, "FluidSynth could not be opened"))
            : null;
        this.view = view;
        this.engine = engine;
        this.add(this.file, instrument);
        view.select(index, GusPatchElementPath.partOf(this.path ?? ""));
        const controller = new InstrumentViewController(view, engine);
        const htmlView = new HtmlInstrumentView(
            this.host,
            controller,
            (list, measurer) => {
                // What the pointer and the keyboard chose may need another file
                this.askForTheMissingFiles();
                this.followTheInstrument();
                SampledInstrumentViewPainter.paint(list, view, measurer);
            },
            "Patches of the Gravis UltraSound",
        );
        this.htmlView = htmlView;
        controller.setListener({
            instrumentPartPicked: (picked, element) => {
                if (view.getFile(picked) === this.file) {
                    this.request(GusPatchElementPath.pathOf(SampledInstrumentPart.ofNumber(element)));
                }
            },
        });
        htmlView.getCanvas().addEventListener("keydown", (event) => {
            if (event.key === "Escape" && this.listener !== null) {
                event.preventDefault();
                this.listener.unselectAllElementsRequested();
            }
        });
        htmlView.draw();
    }

    private request(path: string): void {
        if (this.path !== path) {
            this.listener?.selectElementRequested(path, "SampledInstrument");
        }
    }

    private add(file: string, instrument: SampledInstrument): void {
        const { view } = this;
        if (view === null) {
            return;
        }
        view.addInstrument(file, instrument);
        const map = view.getBank().getMap();
        const programs = Array.from({ length: GeneralMidi.PROGRAMS }, (_, i) => i);
        const keys = Array.from({ length: GeneralMidi.KEYS }, (_, i) => i);
        this.engine?.addInstrument(
            instrument,
            programs.filter((program) => map.getProgramFile(program) === file),
            keys.filter((key) => map.getPercussionFile(key) === file),
        );
    }

    private askForTheMissingFiles(): void {
        const files = this.view!.getMissingFiles();
        for (let i = 0; i < files.size(); i++) {
            const file = files.get(i);
            if (!this.asked.has(file)) {
                this.asked.add(file);
                void this.openCompanion(file);
            }
        }
    }

    private followTheInstrument(): void {
        const view = this.view!;
        const shown = view.getFile(view.getInstrumentIndex());
        const file = view.getInstrument() === null ? this.file : shown;
        if (file === this.moveFile) {
            return;
        }
        clearTimeout(this.moveTimer);
        this.moveFile = file;
        if (file !== this.file) {
            this.moveTimer = setTimeout(() => this.moveTo(file), GusPatchAssetViewer.MOVE_DELAY);
        }
    }

    private moveTo(file: string): void {
        if (this.context?.movePrimary?.(file + GusPatchPersistence.EXTENSION) === true) {
            this.file = file;
            this.path = null;
        }
    }

    private async openCompanion(file: string): Promise<void> {
        const { context, view } = this;
        if (context === null || view === null) {
            return;
        }
        try {
            const input = await context.companions.open("patch", [file + GusPatchPersistence.EXTENSION]);
            if (this.view !== view) {
                return;
            }
            if (input === null) {
                view.refuseFile(file);
            } else {
                this.add(file, GusPatchPersistence.importPatch(input, input.length()));
            }
        } catch {
            view.refuseFile(file);
        }
        if (this.view === view) {
            this.htmlView?.draw();
        }
    }

    private report(error: unknown, message: string): void {
        this.context?.reportStatus(error instanceof Error && error.message !== "" ? error.message : message);
    }

    public override selectElement(elementName: string, _type: string): void {
        this.path = elementName;
        if (this.view === null) {
            return;
        }
        // Another instrument may share the file of the patch, and it stays then
        const shown = this.view.getFile(this.view.getInstrumentIndex()) === this.file;
        this.view.select(
            shown ? this.view.getInstrumentIndex() : this.view.findInstrument(this.file),
            GusPatchElementPath.partOf(elementName),
        );
        this.htmlView?.draw();
    }

    public override unselectAllElements(): void {
        this.path = null;
        if (this.view !== null) {
            this.view.select(this.view.getInstrumentIndex(), SampledInstrumentPart.ofInstrument());
            this.htmlView?.draw();
        }
    }

    public override setGuiViewerListener(listener: GuiViewerListener | null): void {
        this.listener = listener;
    }

    private close(): void {
        clearTimeout(this.moveTimer);
        this.htmlView?.dispose();
        this.htmlView = null;
        this.view = null;
        this.engine = null;
        this.context = null;
        this.asked.clear();
    }

    public dispose(): void {
        this.close();
        this.host = null;
        this.listener = null;
    }
}

export const GUS_PATCH_ASSET_VIEWER_MODULE: AssetViewerModule = {
    descriptor: GUS_PATCH_ASSET_VIEWER_DESCRIPTOR,
    create: () => new GusPatchAssetViewer(),
};
