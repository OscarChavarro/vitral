import {
    ArrayList,
    type ColorRgb,
    type DoomColorMap,
    DmxGusPatchMapPersistence,
    DmxInstrumentBankPersistence,
    DoomColorMapPersistence,
    type DoomColorMaps,
    type DoomDemo,
    DoomDemoPersistence,
    DoomMapSong,
    DoomPalettePersistence,
    DoomPlayerMotion,
    type DoomSoundLump,
    DoomSoundLumpPersistence,
    DoomTextScreenPersistence,
    type DoomTextureComposition,
    DoomTextureCompositionPersistence,
    type DoomTextureLump,
    DoomTextureLumpPersistence,
    DoomViewerElementPath,
    type DoomViewerInstrumentSelection,
    type DoomViewerTextureSelection,
    type DoomViewerMusicSelection,
    FilePersistenceElement,
    type FmInstrumentBank,
    FmInstrumentPart,
    FmInstrumentView,
    FmInstrumentViewPainter,
    GuiViewerController,
    type GuiViewerListener,
    InstrumentViewController,
    KeyEvent,
    type LabelImageProvider,
    MediaPlayerBar,
    MediaPlayerBarController,
    MidiAccompaniment,
    type MidiOutput,
    MidiPianoRollTracks,
    MidiPlayer,
    MidiTempoMap,
    MusPersistence,
    type MusScore,
    PcmSoundPlayer,
    type PersistenceElement,
    PianoRoll,
    PianoRollController,
    type RGBColorPalette,
    type VgaFont,
    VgaFontPersistence,
    VgaTextScreenDump,
    WadArchivePersistence,
    type WadDirectory,
} from "@vitral/base";
import { WebGLDoomColorMapRenderer } from "../../../render/webgl/WebGLDoomColorMapRenderer.js";
import { WebGLDoomTextureCompositionRenderer } from "../../../render/webgl/WebGLDoomTextureCompositionRenderer.js";
import { WebGLDoomTextureLumpRenderer } from "../../../render/webgl/WebGLDoomTextureLumpRenderer.js";
import { WebGLMediaPlayerBarRenderer } from "../../../render/webgl/WebGLMediaPlayerBarRenderer.js";
import { FmMidiOutput } from "../../../media/music/FmMidiOutput.js";
import { MidiWorkletContext } from "../../../media/music/MidiWorkletContext.js";
import { OplMidiOutput } from "../../../media/music/OplMidiOutput.js";
import { WaveTableMidiOutput } from "../../../media/music/WaveTableMidiOutput.js";
import { WaveTablePatches } from "../../../media/music/WaveTablePatches.js";
import { WebMidiOutputs } from "../../../media/music/WebMidiOutputs.js";
import { WebAudioPcmSoundOutput } from "../../../media/sound/WebAudioPcmSoundOutput.js";
import { WebGLRGBColorPaletteRenderer } from "../../../render/webgl/WebGLRGBColorPaletteRenderer.js";
import { WebGLVgaTextScreenDumpRenderer } from "../../../render/webgl/WebGLVgaTextScreenDumpRenderer.js";
import { HtmlInstrumentView } from "../../music/HtmlInstrumentView.js";
import { HtmlPianoRollView } from "../../music/pianoroll/HtmlPianoRollView.js";
import { WebSystem } from "../../WebSystem.js";
import type { AssetViewer, AssetViewerContext, AssetViewerModule, CompanionResolver } from "../AssetViewer.js";
import { WebGLContextRecovery } from "../common/WebGLContextRecovery.js";
import { DOOM_ASSET_VIEWER_DESCRIPTOR } from "./DoomAssetViewerDescriptor.js";
import { DoomMapViewer } from "./DoomMapViewer.js";

/** The palette drawn over the map, with its name and its selected color. */
interface DoomViewerPaletteHud {
    readonly palette: RGBColorPalette;
    readonly name: string;
    readonly color: number;
}

/** The light map drawn over the map, with the palette A it is applied to. */
interface DoomViewerColorMapHud {
    readonly original: RGBColorPalette;
    readonly map: DoomColorMap;
}

/** The palette A of the light maps: a palette of a lump of palettes. */
interface DoomViewerColorMapPalette {
    readonly lump: string;
    readonly palette: number;
}

/** The cell of the REJECT matrix of a map that the host chose: a pair of sectors. */
interface DoomViewerSectorReachPair {
    readonly lump: string;
    readonly from: number;
    readonly to: number;
}

/** The music shown as a piano roll over the viewer of the maps. */
interface DoomViewerMusic {
    readonly path: string;
    readonly score: MusScore;
    /** Where the page plays it, null without instruments in the WAD */
    readonly synthesizers: readonly MidiOutput[];
    readonly controller: PianoRollController;
    readonly view: HtmlPianoRollView;
}

/** The instruments of the FM synthesis, shown over the viewer of the maps. */
interface DoomViewerInstruments {
    readonly lump: string;
    readonly controller: InstrumentViewController;
    readonly view: HtmlInstrumentView;
    readonly shown: FmInstrumentView;
    /** The paths asked to the host whose selection did not come yet, from the oldest one */
    asked: string[];
}

/** The song of the map of a demo, which is heard while the demo plays. */
interface DoomViewerDemoMusic {
    readonly demo: string;
    /** Null without the song or without something to play it */
    readonly accompaniment: MidiAccompaniment | null;
}

/** The last selection the host sent. */
interface DoomViewerRequest {
    readonly elementName: string;
    readonly type: string;
}

/**
The viewer of the WAD files of the Doom engine: the maps of the file, one at
a time, with their textures, flats and sky, drawn by `DoomMapViewer` (the
viewer of `DoomExample`), which this class hosts as the example's window
does: it gives it a WebGL2 `<canvas>` that it creates inside the host
element, its key and mouse events and its frames, while the camera walks.

It starts with the free camera over the whole first map. Selecting a map
(its lump, such as `wad.contents.Levels.E1M3`, or any element inside it) shows that
map (`DoomMapViewer.showMapNamed`), unless a demo plays. The keys are those
of `DoomMapViewer`: Tab goes to the eyes of the player and back, Page Down
and Page Up change the map, the function keys change the configuration of
the renderer, Home starts again (the escape key is below). The name of the
map, its place among the maps and its triangles, and the tic of the demo
that plays, are written over the top left corner.

Selecting a palette of PLAYPAL, or one of its colors, draws the palette over
the map with `WebGLRGBColorPaletteRenderer`, pointing to the selected color
(the paths are those of `DoomViewerElementPath`). Selecting COLORMAP, or one
of its light maps, draws the map with `WebGLDoomColorMapRenderer`: a palette
A and the palette B that the map gives it. A is the palette of
`setColorMapPalette`, the first one of PLAYPAL until the host chooses
another. Selecting ENDOOM (a lump of type `DoomTextScreen`) draws its
screen of text as the VGA shows it, with `WebGLVgaTextScreenDumpRenderer`:
the image of its `VgaTextScreenDump` with the 8 x 16 font of the IBM VGA
(`etc/fonts/ibmVga8x16.f16`, fetched from `VGA_FONT_URL` the first time),
scaled by the largest whole factor that fits in the view and with the
nearest pixel. Selecting a texture, a flat of `FlatTextures`, a patch of
the walls of `WallTextures`, a sprite of `Sprites`, a picture of the HUD
or the GUI of the game, of `HUD` or `GUI`, or a character of the font of the
messages, of `FONT` (its lump or anything inside it), draws it over
whatever the view shows, with `WebGLDoomTextureLumpRenderer` in the colors of
the first palette of PLAYPAL: at its own size in the upper right corner,
under its name, its kind and its size in pixels and in bytes, when it takes
part in an animation of the engine its animation under it, playing at 35 tics
per second with its frames (`DoomTextureLumpPersistence`; for a sprite, the
frames of its sprite seen from its angle, placed by their origin), and the
same picture enlarged by the largest whole factor that fits in the rest of the
view, at the left. Selecting one of the wall textures that TEXTURE1 and
TEXTURE2 define, in `Patches` (`texture[k]` or anything inside it, its
`offset[k]`, or the lump for its first one), draws it the same way with
`WebGLDoomTextureCompositionRenderer`: the texture with each of its patches
inside a frame of its color, and the patches taken apart beside it or under
it, with their names, their indexes in PNAMES and their origins; a `patch[p]`
of it has white and wider frames. Selecting the things of a map (its array `things`, of type
`DoomMapThing[]`) shows all of them in its scene, and selecting one of them
(`thing[k]` or one of its fields) shows only that one
(`DoomMapViewer.selectThings`): blocks of the shape and the color of their
category, standing on the floor and facing their angle, in both modes of the
camera. Selecting the vertices of a map (its array `vertices`, of type
`Vector2Di[]`) or one of them (`vertex[k]` or one of its fields) shows only
the vertices of the map, as red points, from above with an orthogonal camera,
with a white box from the lowest to the highest 3D vertex of each selected one
and its index (`DoomMapViewer.selectVertices`); Tab goes to the eyes of the
player, where they are seen in 3D, and back. A click near a vertex in the view
from above asks the host to select it (`selectElementRequested`), and near a
vertex that only the 3D model has writes a note beside it. Selecting the lines
of a map (its array `lineDefs`, of type `DoomLine[]`) or one of them
(`lineDef[k]` or one of its fields) does the same with its lines, in yellow over
the white edges of the 3D model (`DoomMapViewer.selectLines`), and a click near
a line asks the host to select it. Selecting the sides of the lines (the array
`sideDefs`, of type `DoomLineSide[]`) or one of them (`sideDef[k]` or one of its
fields) shows them as oriented edges, each one with a mark into its sector, and
one of them among the edges of its sector (`DoomMapViewer.selectLineSides`), with
its wall seen from the front, with its textures, in the upper right corner; a
click asks the host for the side of the line where the pointer is. Selecting the
sectors of a map (its array `sectors`, of type `DoomSector[]`) shows the map as
the wires of its 3D model from above, and one of them (`sector[k]` or one of its
fields) with its floor, its ceiling and the walls that face it, with their
textures, among those wires (`DoomMapViewer.selectSectors`); a click asks the
host for the sector of the surface under the pointer, in the plan view and at
the eyes of the player. Selecting one node of the BSP of a map (`node[k]` of its
array `nodes`, of type `DoomBspNode[]`, or one of its fields) draws it over the
wires of the map from above (`DoomMapViewer.selectNodes`): the yellow frames of
the boxes of its children, its partition line clipped to the box of the
vertices of the map, and the arrow of its direction from the square of its
origin; selecting the whole array frames the map and draws the root of the
tree the same way. Selecting one leaf of the BSP, a sub sector (`subSector[k]`
of its array `subSectors`, of type `DoomBspLeaf[]`, or one of its fields), draws
it with its surfaces among the wires of the map from above
(`DoomMapViewer.selectLeaves`): its walls in yellow, its openings, which the
partition lines of the nodes above it make, in dashed cyan, and its table in
the upper left corner; selecting the whole array draws every leaf over the
whole map. A click asks the host for the leaf of the surface under the pointer,
in the plan view and at the eyes of the player. Selecting one line segment of
the BSP, a seg (`seg[k]` of its array `segs`, of type `DoomBspLineSegment[]`,
or one of its fields), draws it inside its leaf, as the leaves are drawn, as an
oriented edge with a mark into the leaf (`DoomMapViewer.selectLineSegments`),
with the wall of the side of its line in the upper right corner and the span
of the line segment framed on it; selecting the whole array draws every line
segment over the whole map. A click asks the host for the line segment of the
side where the pointer is, near a line, in the plan view, and for the one of
the wall under the pointer at the eyes of the player. Selecting the REJECT
matrix of a map (`reject`, of type `DoomSectorReachRejectionTable`) shows the
cell of `setSectorReachPair`, a pair of sectors, when the host chose one in
that map (`DoomMapViewer.selectSectorReach`): both sectors with their surfaces
among the wires of the map from above, the sight line between their centers in
yellow with their numbers, and in the upper left corner the two sectors and
what the bit of the pair says; with no cell chosen it shows the wires of the
whole map. Selecting the BLOCKMAP of a map (`blockMap`, of type
`DoomLineBlockGrid`, its `header`, `offsets` or `lists`) shows its grid over
the wires of the map from above, with the lines of every list; an `offset[k]`
shows the block k, and a `list[j]` (or one of its words) the blocks that
point to it, with the lines of the list (`DoomMapViewer.selectBlockGrid`).
Selecting a demo (a lump of type `DoomDemo`, or its array of
commands) plays it with `DoomMapViewer.playDemo`: the map of the demo, at the
eyes of the player, which walks with the commands of the demo (Tab goes to
the free camera over the map, where the yellow arrow walks with the player
while the camera flies with the keys and the mouse, and back); selecting one
of its commands pauses it after the tic of that command
(`DoomMapViewer.pauseDemoAt`), so that going from command to command moves
the player tic by tic, forward or back; selecting the demo, its commands or
another element of the same lump goes on from there (`resumeDemo`). The song of
the map of the demo (`DoomMapSong`) plays with it and is paused with it
(`MidiAccompaniment`), in the output chosen for the musics. Selecting
a sound of the folder `Sounds` (a lump DS*, digitized, or DP*, of the PC
speaker, or anything inside it) shows at the bottom of the view the bar of a
media player made in 3D (`MediaPlayerBar`, drawn with
`WebGLMediaPlayerBarRenderer`) over the scene, without a background: a button
that plays and becomes the one that pauses while the sound plays, a timeline
with a knob and a stop button, blocks seen from their front a little from
above and found under the pointer with the ray of the pointer, with the name,
the format and the time of the sound at their right; dragging the knob moves
the position, and the pointer out of the blocks goes to the scene. The
bar, its gestures and its player are of `@vitral/base`
(`MediaPlayerBarController`), and the sound plays in the page with the Web
Audio API (`WebAudioPcmSoundOutput`). Any other selection removes them, stops
the demo and the sound. Selecting a music of the folder `MIDI` (a lump D_*, or
anything inside it) does not use the view of the maps, which waits under it: it
shows the music as the roll of a pianola (`PianoRoll`, of `@vitral/base`, in the
2D canvas of `HtmlPianoRollView`), played in the page with the instruments of
the GENMIDI lump (`MidiPlayer` and `FmMidiOutput`, in the thread of the sound), by the
emulated chip of the sound cards with the same instruments (`OplMidiOutput`, in a worker), by
FluidSynth with the patches that DMXGUS names, companions of the WAD (`WaveTableMidiOutput`, in a worker), or
by a synthesizer of the computer, through the Web MIDI API (`WebMidiOutputs`);
selecting one of its events moves the roll to it, and a click on a note asks the
host to select its event. Selecting the instruments of the FM synthesis (the lump
GENMIDI, or anything inside it) covers the view of the maps the same way with the
view of an instrument (`FmInstrumentView`, of `@vitral/base`, in the 2D canvas of
`HtmlInstrumentView`): the diagram of its operators, and a piano that plays it
under the wave of what is heard (`MidiLiveEngine`, in the thread of the sound);
selecting an instrument, a voice or one of its fields shows it, and a click on one
of them asks the host to select it.

The escape key in the viewer asks the host to select nothing, through the
`GuiViewerListener` of `setGuiViewerListener`; without a listener it is left
to the host.

The WAD is read from the primary `PersistenceElement` of the load context,
which the viewer does not close.
*/
export class DoomAssetViewer extends GuiViewerController implements AssetViewer {
    /** The folder of the patches of the Gravis UltraSound, beside the WAD */
    public static readonly SOUND_PATCH_FOLDER = "soundPatches/";
    /** Where the font of the screens of text is fetched from. */
    public static readonly VGA_FONT_URL = "/etc/fonts/ibmVga8x16.f16";
    /** How far the pointer goes between its press and its release in a click, in pixels of the page. */
    private static readonly CLICK_DISTANCE = 4;
    public static readonly PC_SPEAKER_SAMPLE_RATE = 44100;

    private canvas: HTMLCanvasElement | null = null;
    private title: HTMLDivElement | null = null;
    private gl: WebGL2RenderingContext | null = null;
    private viewer: DoomMapViewer | null = null;
    private prepared: Promise<void> | null = null;
    private resizeObserver: ResizeObserver | null = null;
    private readonly cleanups: (() => void)[] = [];
    private animationFrame: number | null = null;
    private rendering = false;
    private repaintRequested = false;
    private disposed = false;
    private reportStatus: (message: string | null) => void = () => {};
    private wad: PersistenceElement | null = null;
    private directory: WadDirectory | null = null;
    private readonly palettes = new Map<string, ArrayList<RGBColorPalette>>();
    private request: DoomViewerRequest | null = null;
    private paletteHud: DoomViewerPaletteHud | null = null;
    private readonly colorMaps = new Map<string, DoomColorMaps>();
    private colorMapPalette: DoomViewerColorMapPalette = { lump: "PLAYPAL", palette: 0 };
    /** The cell of the REJECT matrix chosen by the host, or null */
    private sectorReachPair: DoomViewerSectorReachPair | null = null;
    private colorMapHud: DoomViewerColorMapHud | null = null;
    private readonly textScreens = new Map<string, VgaTextScreenDump>();
    private textScreen: VgaTextScreenDump | null = null;
    private vgaFont: VgaFont | null = null;
    private vgaFontRequest: Promise<void> | null = null;
    private readonly demos = new Map<string, DoomDemo | null>();
    private listener: GuiViewerListener | null = null;
    /** Where the main button was pressed, until the pointer goes away from there. */
    private pressed: { readonly x: number; readonly y: number } | null = null;
    private readonly labelImageProvider: LabelImageProvider = {
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    };
    private readonly paletteRenderer = new WebGLRGBColorPaletteRenderer(this.labelImageProvider);
    private readonly colorMapRenderer = new WebGLDoomColorMapRenderer(this.labelImageProvider);
    private readonly textScreenRenderer = new WebGLVgaTextScreenDumpRenderer();
    private readonly textureLumps = new Map<string, DoomTextureLump | null>();
    private textureLump: DoomTextureLump | null = null;
    /** The step of the animation of the texture drawn last, to draw again when it changes */
    private textureLumpStep = -1;
    private readonly textureLumpRenderer = new WebGLDoomTextureLumpRenderer(this.labelImageProvider);
    /** The wall textures of TEXTURE1 and TEXTURE2 by their lump and index, read once, null for one that fails */
    private readonly textureCompositions = new Map<string, DoomTextureComposition | null>();
    private textureComposition: DoomTextureComposition | null = null;
    private selectedPatch = -1;
    private readonly textureCompositionRenderer = new WebGLDoomTextureCompositionRenderer(this.labelImageProvider);
    /** The sounds of the lumps, read once, null for a lump that DMX does not play */
    private readonly sounds = new Map<string, DoomSoundLump | null>();
    /** The sound of the selection, played with the bar of the player, or null */
    private sound: DoomSoundLump | null = null;
    /** The instruments of GENMIDI, read once, null when the WAD has none; undefined before it is read */
    private instruments: FmInstrumentBank | null | undefined = undefined;
    private music: DoomViewerMusic | null = null;
    private shownInstruments: DoomViewerInstruments | null = null;
    private demoMusic: DoomViewerDemoMusic | null = null;
    private readonly midiOutputs = new WebMidiOutputs();
    /** The patches of DMXGUS, null when the WAD has none; undefined before it is read */
    private patches: WaveTablePatches | null | undefined;
    private companions: CompanionResolver | null = null;
    /** The output and the layout that the user chose for the musics before */
    private musicOutputName = "";
    private musicFalls = false;
    private readonly soundBar = new MediaPlayerBarController(new MediaPlayerBar());
    private readonly soundBarRenderer = new WebGLMediaPlayerBarRenderer(this.labelImageProvider);

    public async attach(host: HTMLElement): Promise<void> {
        const canvas = document.createElement("canvas");
        canvas.tabIndex = 0;
        canvas.setAttribute("aria-label", DOOM_ASSET_VIEWER_DESCRIPTOR.name);
        canvas.style.display = "block";
        canvas.style.width = "100%";
        canvas.style.height = "100%";
        canvas.style.outline = "none";
        canvas.style.touchAction = "none";
        host.appendChild(canvas);
        this.canvas = canvas;

        const title = document.createElement("div");
        title.style.position = "absolute";
        title.style.top = "0";
        title.style.left = "0";
        title.style.padding = "2px 6px";
        title.style.font = "12px monospace";
        title.style.color = "white";
        title.style.background = "rgba(0, 0, 0, 0.6)";
        title.style.pointerEvents = "none";
        title.hidden = true;
        if (getComputedStyle(host).position === "static") {
            host.style.position = "relative";
        }
        host.appendChild(title);
        this.title = title;

        const gl = canvas.getContext("webgl2", { antialias: true, depth: true });
        if (gl === null) {
            throw new Error("The Doom viewer needs WebGL2");
        }
        this.gl = gl;
        this.cleanups.push(
            WebGLContextRecovery.attach(
                canvas,
                () => {
                    this.prepared = null;
                    return this.prepare();
                },
                () => this.draw(),
                (error) => this.reportStatus(DoomAssetViewer.messageOf(error, "WebGL context recovery failed")),
            ),
        );
        this.listen(canvas, "pointerdown", (e) => this.onPointerDown(e as PointerEvent));
        this.listen(canvas, "pointermove", (e) => this.onPointerMove(e as PointerEvent));
        this.listen(canvas, "pointerup", (e) => this.onPointerUp(e as PointerEvent));
        this.listen(canvas, "wheel", (e) => this.onWheel(e as WheelEvent), { passive: false });
        this.listen(canvas, "keydown", (e) => this.onKeyDown(e as KeyboardEvent));
        this.listen(canvas, "keyup", (e) => this.onKeyUp(e as KeyboardEvent));
        const followTheDemo = () => this.followTheDemo();
        document.addEventListener("visibilitychange", followTheDemo);
        this.cleanups.push(() => document.removeEventListener("visibilitychange", followTheDemo));
        MidiWorkletContext.prepare();
        await this.prepare();
        this.resizeObserver = new ResizeObserver(() => this.draw());
        this.resizeObserver.observe(canvas);
    }

    public async load(context: AssetViewerContext): Promise<void> {
        this.reportStatus = (message) => context.reportStatus(message);
        context.reportStatus("Reading " + context.primaryName + " ...");
        await this.prepare();
        if (context.signal.aborted || this.disposed) {
            return;
        }
        const viewer = new DoomMapViewer(context.primaryName, context.primary, "", "F_SKY1", "", false);
        if (context.signal.aborted || this.disposed) {
            viewer.dispose(null);
            return;
        }
        viewer.setMode(DoomMapViewer.FREE_MODE);
        this.viewer?.dispose(this.gl);
        this.viewer = viewer;
        this.wad = context.primary;
        this.directory = null;
        this.palettes.clear();
        this.colorMaps.clear();
        this.textScreens.clear();
        this.textureLumps.clear();
        this.textureCompositions.clear();
        this.demos.clear();
        this.sounds.clear();
        this.showSound(null);
        this.showMusic(null);
        this.showInstruments(null);
        this.silenceTheDemo();
        this.instruments = undefined;
        this.patches = undefined;
        this.companions = context.companions;
        context.reportStatus(null);
        this.applyRequest();
        this.updateTitle();
        this.canvas?.focus({ preventScroll: true });
        this.draw();
    }

    public override selectElement(elementName: string, type: string): void {
        this.request = { elementName, type };
        this.applyRequest();
    }

    public override unselectAllElements(): void {
        this.request = null;
        this.applyRequest();
    }

    public override setGuiViewerListener(listener: GuiViewerListener | null): void {
        this.listener = listener;
    }

    /**
    Chooses the palette A that the light maps are applied to.
    @param lump the name of a lump of palettes, such as `"PLAYPAL"`
    @param palette the index of the palette in the lump
    */
    public setColorMapPalette(lump: string, palette: number): void {
        this.colorMapPalette = { lump, palette };
        this.applyRequest();
    }

    /**
    Chooses the cell of the REJECT matrix of a map that its selection shows: a pair of different sectors.
    @param lump the name of the lump of the map, such as `"E1M1"`
    @param from the sector where the monster is, the row of the cell
    @param to the sector of its target, the column of the cell
    */
    public setSectorReachPair(lump: string, from: number, to: number): void {
        this.sectorReachPair = { lump, from, to };
        this.applyRequest();
    }

    public dispose(): void {
        this.disposed = true;
        if (this.animationFrame !== null) {
            cancelAnimationFrame(this.animationFrame);
            this.animationFrame = null;
        }
        this.resizeObserver?.disconnect();
        this.resizeObserver = null;
        this.cleanups.splice(0).forEach((cleanup) => cleanup());
        this.viewer?.dispose(this.gl);
        this.viewer = null;
        this.wad = null;
        this.companions = null;
        this.directory = null;
        this.palettes.clear();
        this.paletteHud = null;
        this.colorMaps.clear();
        this.colorMapHud = null;
        this.textScreens.clear();
        this.textScreen = null;
        this.textureLumps.clear();
        this.textureCompositions.clear();
        this.textureLump = null;
        this.textureComposition = null;
        this.demos.clear();
        this.showSound(null);
        this.sounds.clear();
        this.showMusic(null);
        this.showInstruments(null);
        this.silenceTheDemo();
        this.listener = null;
        if (this.gl !== null && !this.gl.isContextLost()) {
            this.textScreenRenderer.disposeGlResources(this.gl);
            this.textureLumpRenderer.release(this.gl);
            this.textureCompositionRenderer.release(this.gl);
            this.soundBarRenderer.release(this.gl);
        }
        this.gl = null;
        this.canvas?.remove();
        this.canvas = null;
        this.title?.remove();
        this.title = null;
    }

    private prepare(): Promise<void> {
        const gl = this.gl;
        if (gl === null) {
            return Promise.resolve();
        }
        if (this.prepared === null) {
            this.prepared = Promise.all([
                DoomMapViewer.prepare(gl),
                WebGLRGBColorPaletteRenderer.prepare(gl),
                WebGLDoomColorMapRenderer.prepare(gl),
                WebGLVgaTextScreenDumpRenderer.prepare(gl),
                WebGLDoomTextureLumpRenderer.prepare(gl),
                WebGLDoomTextureCompositionRenderer.prepare(gl),
                WebGLMediaPlayerBarRenderer.prepare(gl),
            ]).then(() => {});
        }
        return this.prepared;
    }

    /** Shows what the last selection names, once the WAD is loaded. */
    private applyRequest(): void {
        if (this.wad === null) {
            return;
        }
        const request = this.request;
        const selection = request === null ? null : DoomViewerElementPath.paletteOf(request.elementName, request.type);
        let hud: DoomViewerPaletteHud | null = null;
        if (selection !== null) {
            try {
                const palettes = this.palettesOf(selection.getLump());
                if (palettes !== null && selection.getPalette() < palettes.size()) {
                    hud = {
                        palette: palettes.get(selection.getPalette()),
                        name: selection.getPaletteName(),
                        color: selection.getColor(),
                    };
                }
            } catch (error) {
                this.reportStatus(DoomAssetViewer.messageOf(error, "The palette could not be read"));
            }
        }
        this.paletteHud = hud;
        this.colorMapHud = request === null ? null : this.colorMapHudOf(request);
        this.textScreen = request === null ? null : this.textScreenOf(request);
        if (this.textScreen !== null) {
            this.loadVgaFont();
        }
        this.textureLump = request === null ? null : this.textureLumpOf(request);
        const wallTexture = request === null ? null : DoomViewerElementPath.textureOf(request.elementName);
        this.textureComposition = wallTexture === null ? null : this.textureCompositionOf(wallTexture);
        this.selectedPatch = wallTexture === null ? -1 : wallTexture.getPatch();
        const soundLump = request === null ? null : DoomViewerElementPath.soundOf(request.elementName);
        this.showSound(soundLump === null ? null : this.soundOf(soundLump));
        this.showMusic(request === null ? null : DoomViewerElementPath.musicOf(request.elementName));
        this.showInstruments(request === null ? null : DoomViewerElementPath.instrumentOf(request.elementName));
        const vertices = request === null ? null : DoomViewerElementPath.vertexOf(request.elementName, request.type);
        if (vertices === null) {
            this.viewer!.unselectAllVertices();
        }
        const lines = request === null ? null : DoomViewerElementPath.lineOf(request.elementName, request.type);
        const lineSides = request === null ? null : DoomViewerElementPath.lineSideOf(request.elementName, request.type);
        // Going from the lines to their sides or back stays in the plan view, with the configuration of the other one
        if (lines === null && lineSides === null) {
            this.viewer!.unselectAllLines();
            this.viewer!.unselectAllLineSides();
        }
        const sectors = request === null ? null : DoomViewerElementPath.sectorOf(request.elementName, request.type);
        if (sectors === null) {
            this.viewer!.unselectAllSectors();
        }
        const nodes = request === null ? null : DoomViewerElementPath.nodeOf(request.elementName, request.type);
        if (nodes === null) {
            this.viewer!.unselectAllNodes();
        }
        const leaves = request === null ? null : DoomViewerElementPath.leafOf(request.elementName, request.type);
        if (leaves === null) {
            this.viewer!.unselectAllLeaves();
        }
        const lineSegments =
            request === null ? null : DoomViewerElementPath.lineSegmentOf(request.elementName, request.type);
        if (lineSegments === null) {
            this.viewer!.unselectAllLineSegments();
        }
        const reach =
            request === null ? null : DoomViewerElementPath.sectorReachRejectionOf(request.elementName, request.type);
        if (reach === null) {
            this.viewer!.unselectAllSectorReach();
        }
        const blockGrid =
            request === null ? null : DoomViewerElementPath.blockGridOf(request.elementName, request.type);
        if (blockGrid === null) {
            this.viewer!.unselectAllBlockGrid();
        }
        this.applyDemo(request);
        if (!this.viewer!.isDemoPlaying()) {
            this.followTheDemo();
        }
        this.applyMap(
            request,
            vertices !== null ||
                lines !== null ||
                lineSides !== null ||
                sectors !== null ||
                nodes !== null ||
                leaves !== null ||
                lineSegments !== null ||
                reach !== null ||
                blockGrid !== null,
        );
        this.applyThings(request);
        if (vertices !== null) {
            this.viewer!.selectVertices(vertices.getLump(), vertices.getVertex());
        }
        if (lines !== null) {
            this.viewer!.selectLines(lines.getLump(), lines.getLine());
        }
        if (lineSides !== null) {
            this.viewer!.selectLineSides(lineSides.getLump(), lineSides.getLineSide());
        }
        if (sectors !== null) {
            this.viewer!.selectSectors(sectors.getLump(), sectors.getSector());
        }
        if (nodes !== null) {
            this.viewer!.selectNodes(nodes.getLump(), nodes.getNode());
        }
        if (leaves !== null) {
            this.viewer!.selectLeaves(leaves.getLump(), leaves.getLeaf());
        }
        if (lineSegments !== null) {
            this.viewer!.selectLineSegments(lineSegments.getLump(), lineSegments.getLineSegment());
        }
        if (reach !== null) {
            const pair = this.sectorReachPair;
            if (pair !== null && pair.lump === reach) {
                this.viewer!.selectSectorReach(reach, pair.from, pair.to);
            } else {
                this.viewer!.selectSectorReach(reach, -1, -1);
            }
        }
        if (blockGrid !== null) {
            this.viewer!.selectBlockGrid(
                blockGrid.getLump(),
                blockGrid.getBlock(),
                blockGrid.getList(),
                blockGrid.getWord(),
            );
        }
        this.updateTitle();
        this.draw();
    }

    /**
    Plays the demo that a selection names (the lump or its commands), going
    on from where it is when it is the demo shown; a command pauses it after
    the tic of the command. Another element of the lump of the demo shown
    goes on with it, and any other selection stops it
    */
    private applyDemo(request: DoomViewerRequest | null): void {
        const viewer = this.viewer!;
        const selection = request === null ? null : DoomViewerElementPath.demoOf(request.elementName, request.type);
        if (selection === null) {
            const lump = request === null ? null : DoomViewerElementPath.lumpOf(request.elementName);
            if (lump !== null && lump === viewer.getDemoName()) {
                viewer.resumeDemo();
            } else {
                viewer.stopDemo();
            }
            return;
        }
        const lump = selection.getLump();
        try {
            const demo = this.demoOf(lump);
            if (demo === null) {
                viewer.stopDemo();
                return;
            }
            const command = selection.getCommand();
            if (command >= 0) {
                viewer.pauseDemoAt(lump, demo, Math.trunc(command / demo.getPlayerCount()) + 1);
            } else if (lump === viewer.getDemoName()) {
                viewer.resumeDemo();
            } else {
                viewer.playDemo(lump, demo, 0);
            }
        } catch (error) {
            viewer.stopDemo();
            this.reportStatus(DoomAssetViewer.messageOf(error, "The demo could not be played"));
        }
    }

    /**
    Shows the map that a selection is inside of (the lump of a map or any
    element of it), unless a demo plays; any other selection keeps the map
    shown
    @param keepsThePlan whether the selection is seen in the plan view
    */
    private applyMap(request: DoomViewerRequest | null, keepsThePlan: boolean): void {
        const viewer = this.viewer!;
        const lump = request === null ? null : DoomViewerElementPath.lumpOf(request.elementName);
        if (lump === null || viewer.getDemoName() !== null) {
            return;
        }
        try {
            viewer.showMapNamed(lump, keepsThePlan);
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The map could not be read"));
        }
    }

    /**
    Shows in the scene the things of a map that a selection names (the array
    of things of the map, or one of them), when it is the map shown; any other
    selection removes them
    */
    private applyThings(request: DoomViewerRequest | null): void {
        const viewer = this.viewer!;
        const selection = request === null ? null : DoomViewerElementPath.thingOf(request.elementName, request.type);
        if (selection === null) {
            viewer.unselectAllThings();
            return;
        }
        viewer.selectThings(selection.getLump(), selection.getThing());
    }

    /** The demo of a lump, read once; null when the WAD has no such lump or it is not a demo of Doom. */
    private demoOf(lumpName: string): DoomDemo | null {
        if (this.demos.has(lumpName)) {
            return this.demos.get(lumpName)!;
        }
        const size = this.seekLump(lumpName);
        const demo = size < 0 ? null : DoomDemoPersistence.importDemo(this.wad!, size);
        this.demos.set(lumpName, demo);
        return demo;
    }

    /** The screen of text that a selection names; null for none. */
    private textScreenOf(request: DoomViewerRequest): VgaTextScreenDump | null {
        const lumpName = DoomViewerElementPath.textScreenOf(request.elementName, request.type);
        if (lumpName === null) {
            return null;
        }
        const cached = this.textScreens.get(lumpName);
        if (cached !== undefined) {
            return cached;
        }
        try {
            const size = this.seekLump(lumpName);
            if (size < 0) {
                return null;
            }
            const screen = DoomTextScreenPersistence.importTextScreen(this.wad!, size);
            const dump = new VgaTextScreenDump(screen.toBytes());
            this.textScreens.set(lumpName, dump);
            return dump;
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The screen of text could not be read"));
            return null;
        }
    }

    /** The texture that a selection names, a flat or a patch of the walls; null for none. */
    private textureLumpOf(request: DoomViewerRequest): DoomTextureLump | null {
        const lumpName = DoomViewerElementPath.textureLumpOf(request.elementName);
        if (lumpName === null || DoomViewerElementPath.textScreenOf(request.elementName, request.type) !== null) {
            return null;
        }
        const cached = this.textureLumps.get(lumpName);
        if (cached !== undefined) {
            return cached;
        }
        let texture: DoomTextureLump | null = null;
        try {
            if (this.directory === null) {
                this.directory = WadArchivePersistence.importDirectory(this.wad!);
            }
            const index = this.directory.findLump(lumpName);
            texture = index < 0 ? null : DoomTextureLumpPersistence.importTextureLump(this.wad!, this.directory, index);
            this.palettesOf("PLAYPAL");
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The texture could not be read"));
        }
        this.textureLumps.set(lumpName, texture);
        return texture;
    }

    /** The sound of a lump, read once; null when DMX does not play it. */
    private soundOf(lumpName: string): DoomSoundLump | null {
        const cached = this.sounds.get(lumpName);
        if (cached !== undefined) {
            return cached;
        }
        let sound: DoomSoundLump | null = null;
        try {
            const size = this.seekLump(lumpName);
            sound = size < 0 ? null : DoomSoundLumpPersistence.importSoundLump(this.wad!, size, lumpName);
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The sound could not be read"));
        }
        this.sounds.set(lumpName, sound);
        return sound;
    }

    /** Shows the bar of the player with a sound, stopped at its start; null hides it and stops the sound before. */
    private showSound(lump: DoomSoundLump | null): void {
        if (lump === this.sound) {
            return;
        }
        this.sound = lump;
        if (lump === null) {
            this.soundBar.showPlayer(null, "");
            return;
        }
        const sound = lump.getSound();
        this.soundBar.showPlayer(new PcmSoundPlayer(sound, new WebAudioPcmSoundOutput(sound)), lump.describe());
    }

    /**
    Shows a music as a piano roll over the view of the maps, or moves the roll to the event selected in the music shown;
    null removes the roll and stops the music
    */
    private showMusic(selection: DoomViewerMusicSelection | null): void {
        if (selection === null || this.music?.path !== selection.getPath()) {
            if (this.music !== null) {
                this.musicOutputName = this.music.controller.getRoll().getOutputName();
                this.musicFalls = this.music.controller.getRoll().isVertical();
                this.music.view.dispose();
            }
            this.music = selection === null ? null : this.openMusic(selection);
        }
        const music = this.music;
        if (music === null || selection === null) {
            return;
        }
        const event = selection.getEvent();
        music.controller.selectEvent(event < 0 ? -1 : music.score.getMidiEventOf(event));
        music.view.draw();
    }

    private openMusic(selection: DoomViewerMusicSelection): DoomViewerMusic | null {
        const lump = selection.getLump();
        try {
            const size = this.seekLump(lump);
            const score = size < 0 ? null : new MusPersistence().importScore(this.wad!, size);
            const host = this.canvas?.parentElement ?? null;
            if (score === null || host === null) {
                return null;
            }
            const sequence = score.getSequence();
            const synthesizers = this.synthesizersOfTheWad();
            const player = synthesizers[0] === undefined ? null : new MidiPlayer(sequence, synthesizers[0]);
            const tracks = MidiPianoRollTracks.tracksOf(sequence);
            const duration = new MidiTempoMap(sequence).getSeconds(sequence.getLastTick());
            const controller = new PianoRollController(
                new PianoRoll(tracks, duration, lump, 360.0 * Math.random()),
                player,
            );
            controller.setListener({
                eventPicked: (midiEvent) => {
                    const event = score.findEventOf(midiEvent);
                    if (event >= 0) {
                        this.requestElement(
                            DoomViewerElementPath.pathOfMusicEvent(selection.getPath(), event),
                            DoomViewerElementPath.MUSIC_EVENT_TYPE,
                        );
                    }
                },
                outputsRequested: () => void this.askForTheMidiOutputs(),
            });
            const view = new HtmlPianoRollView(host, controller);
            controller.getRoll().setVertical(this.musicFalls);
            this.unselectWithTheEscapeKey(view.getCanvas());
            const music = { path: selection.getPath(), score, synthesizers, controller, view };
            this.giveOutputsTo(music);
            this.selectOutputNamed(music, this.musicOutputName);
            if (!this.midiOutputs.isOpen()) {
                void this.midiOutputs.openWhenGranted(this.showMidiOutputs).then(this.showMidiOutputs);
            }
            return music;
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The music could not be read"));
            return null;
        }
    }

    /**
    Shows the instruments of the FM synthesis over the view of the maps, or goes to the one selected, and to its part,
    in the view that is open; null removes it and stops its sound
    */
    private showInstruments(selection: DoomViewerInstrumentSelection | null): void {
        if (selection === null) {
            this.shownInstruments?.view.dispose();
            this.shownInstruments = null;
            return;
        }
        this.shownInstruments ??= this.openInstruments(selection.getLump());
        const instruments = this.shownInstruments;
        if (instruments === null || this.isLateSelection(instruments, this.request?.elementName ?? "")) {
            return;
        }
        if (selection.getInstrument() >= 0) {
            instruments.shown.select(selection.getInstrument(), selection.getPart());
        }
        instruments.view.draw();
    }

    /**
    Whether a selection of the host answers to something that the user picked in the view before the last pick: the view
    is ahead of it, and its own selection comes later
    */
    private isLateSelection(instruments: DoomViewerInstruments, path: string): boolean {
        const answered = instruments.asked.indexOf(path);
        instruments.asked = answered < 0 ? [] : instruments.asked.slice(answered + 1);
        return instruments.asked.length > 0;
    }

    private openInstruments(lump: string): DoomViewerInstruments | null {
        const host = this.canvas?.parentElement ?? null;
        let bank: FmInstrumentBank | null = null;
        try {
            bank = this.instrumentsOfTheWad();
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The instruments could not be read"));
        }
        if (bank === null || host === null) {
            return null;
        }
        const shown = new FmInstrumentView(bank, lump);
        const controller = new InstrumentViewController(shown, new FmMidiOutput(bank).createLiveEngine());
        const view = new HtmlInstrumentView(
            host,
            controller,
            (list, measurer) => FmInstrumentViewPainter.paint(list, shown, measurer),
            "FM instruments of " + lump,
        );
        const instruments: DoomViewerInstruments = { lump, controller, view, shown, asked: [] };
        controller.setListener({
            instrumentPartPicked: (instrument: number, element: number) => {
                const part = FmInstrumentPart.ofNumber(element);
                const path = DoomViewerElementPath.pathOfInstrument(lump, instrument, part);
                if (this.request?.elementName !== path) {
                    instruments.asked.push(path);
                    this.requestElement(path, DoomViewerElementPath.INSTRUMENT_TYPE);
                }
            },
        });
        this.unselectWithTheEscapeKey(view.getCanvas());
        return instruments;
    }

    private unselectWithTheEscapeKey(canvas: HTMLCanvasElement): void {
        canvas.addEventListener("keydown", (event) => {
            if (event.key === "Escape" && this.listener !== null) {
                event.preventDefault();
                this.listener.unselectAllElementsRequested();
            }
        });
    }

    /** The synthesizers of the page and the MIDI outputs connected now */
    private giveOutputsTo(music: DoomViewerMusic): void {
        const outputs = new ArrayList<MidiOutput>();
        if (music.synthesizers.length > 0) {
            music.synthesizers.forEach((output) => outputs.add(output));
            this.midiOutputs.list().forEach((output) => outputs.add(output));
        }
        music.controller.setOutputs(outputs);
        music.controller.setMoreOutputs(!this.midiOutputs.isOpen());
    }

    private selectOutputNamed(music: DoomViewerMusic, name: string): void {
        const index = music.controller.findOutput(name);
        if (index >= 0) {
            music.controller.selectOutput(index);
        }
    }

    private readonly showMidiOutputs = (): void => {
        if (this.music !== null && this.midiOutputs.isOpen()) {
            this.giveOutputsTo(this.music);
            this.music.view.draw();
        }
    };

    /** After the permission of the user, the music goes to the first MIDI output */
    private async askForTheMidiOutputs(): Promise<void> {
        const refusal = await this.midiOutputs.open(this.showMidiOutputs);
        const music = this.music;
        if (music === null) {
            return;
        }
        this.giveOutputsTo(music);
        if (refusal !== null) {
            music.controller.refuseOutputs(refusal);
            // The user may change the permission and ask again
            music.controller.setMoreOutputs(true);
        } else if (music.controller.getOutputCount() > music.synthesizers.length) {
            music.controller.selectOutput(music.synthesizers.length);
        } else {
            music.controller.refuseOutputs("This computer has no MIDI output: connect one or start a synthesizer");
        }
        music.view.draw();
    }

    /**
    The song of the map of a demo goes with the demo: it starts when the demo does, at the second of the demo, is paused
    with it and while the page is hidden, and starts again when it ends before the demo
    */
    private followTheDemo(): void {
        const viewer = this.viewer;
        const demo = viewer === null ? null : viewer.getDemoName();
        if (viewer === null || demo === null || demo !== this.demoMusic?.demo) {
            this.silenceTheDemo();
        }
        if (viewer === null || demo === null) {
            return;
        }
        this.demoMusic ??= { demo, accompaniment: this.openDemoMusic(viewer.getMapName()) };
        if (viewer.isDemoPlaying() && !document.hidden) {
            this.demoMusic.accompaniment?.follow(viewer.getDemoSeconds());
        } else {
            this.demoMusic.accompaniment?.pause();
        }
    }

    private silenceTheDemo(): void {
        this.demoMusic?.accompaniment?.dispose();
        this.demoMusic = null;
    }

    /** The song of a map in the output that the user chose for the musics, or in the first synthesizer of the page */
    private openDemoMusic(mapName: string): MidiAccompaniment | null {
        try {
            const song = DoomMapSong.lumpOf(mapName);
            const size = song === null ? -1 : this.seekLump(song);
            if (size < 0) {
                return null;
            }
            const score = new MusPersistence().importScore(this.wad!, size);
            if (score === null) {
                return null;
            }
            const outputs = [...this.synthesizersOfTheWad(), ...this.midiOutputs.list()];
            const output = outputs.find((candidate) => candidate.getName() === this.musicOutputName) ?? outputs[0];
            return output === undefined ? null : new MidiAccompaniment(new MidiPlayer(score.getSequence(), output));
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The music of the demo could not be read"));
            return null;
        }
    }

    /** The ones made by software that play the instruments of the WAD */
    private synthesizersOfTheWad(): MidiOutput[] {
        const bank = this.instrumentsOfTheWad();
        const outputs: MidiOutput[] = bank === null ? [] : [new FmMidiOutput(bank), new OplMidiOutput(bank)];
        const patches = this.patchesOfTheWad();
        if (patches !== null && WaveTableMidiOutput.isAvailable()) {
            outputs.push(
                new WaveTableMidiOutput(patches, (error) =>
                    this.reportStatus(
                        DoomAssetViewer.messageOf(error, "The sound patches of the music could not be read"),
                    ),
                ),
            );
        }
        return outputs;
    }

    /** The patches that DMXGUS names, which are companions of the WAD; null when it has no such lump */
    private patchesOfTheWad(): WaveTablePatches | null {
        if (this.patches === undefined) {
            const companions = this.companions;
            const size = companions === null ? -1 : this.seekLump("DMXGUS");
            this.patches =
                size < 0
                    ? null
                    : new WaveTablePatches(
                          DmxGusPatchMapPersistence.importPatchMap(
                              this.wad!,
                              size,
                              DmxGusPatchMapPersistence.UNLIMITED_MEMORY,
                          ),
                          (fileName) => companions!.open("soundPatch", [DoomAssetViewer.SOUND_PATCH_FOLDER + fileName]),
                      );
        }
        return this.patches;
    }

    private instrumentsOfTheWad(): FmInstrumentBank | null {
        if (this.instruments === undefined) {
            const size = this.seekLump("GENMIDI");
            this.instruments = size < 0 ? null : DmxInstrumentBankPersistence.importInstrumentBank(this.wad!, size);
        }
        return this.instruments;
    }

    /** The step of the animation of the texture shown at a time, in seconds; -1 without an animated texture */
    private textureLumpStepAt(currentTime: number): number {
        const texture = this.textureLump;
        if (texture === null || !texture.isAnimated()) {
            return -1;
        }
        return texture.getFrameAt(DoomAssetViewer.ticOf(currentTime));
    }

    private static ticOf(currentTime: number): number {
        return Math.floor(currentTime * DoomPlayerMotion.TICS_PER_SECOND);
    }

    /** Fetches the font of the screens of text once, and draws when it arrives. */
    private loadVgaFont(): void {
        if (this.vgaFontRequest !== null) {
            return;
        }
        this.vgaFontRequest = (async () => {
            const response = await fetch(DoomAssetViewer.VGA_FONT_URL);
            if (!response.ok) {
                throw new Error("The VGA font was not found at " + DoomAssetViewer.VGA_FONT_URL);
            }
            const bytes = new Uint8Array(await response.arrayBuffer());
            this.vgaFont = VgaFontPersistence.importFont(FilePersistenceElement.ofBytes(bytes), bytes.length);
            this.draw();
        })().catch((error: unknown) => {
            this.vgaFontRequest = null;
            this.reportStatus(DoomAssetViewer.messageOf(error, "The VGA font could not be read"));
        });
    }

    /** The wall texture that a selection names, with its patches; null when it can not be read. */
    private textureCompositionOf(selection: DoomViewerTextureSelection): DoomTextureComposition | null {
        const key = selection.getLump() + "[" + String(selection.getTexture()) + "]";
        const cached = this.textureCompositions.get(key);
        if (cached !== undefined) {
            return cached;
        }
        let composition: DoomTextureComposition | null = null;
        try {
            if (this.directory === null) {
                this.directory = WadArchivePersistence.importDirectory(this.wad!);
            }
            composition = DoomTextureCompositionPersistence.importComposition(
                this.wad!,
                this.directory,
                selection.getLump(),
                selection.getTexture(),
            );
            this.palettesOf("PLAYPAL");
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The wall texture could not be read"));
        }
        this.textureCompositions.set(key, composition);
        return composition;
    }

    /**
    Moves the WAD to the start of a lump.
    @return the size of the lump, or -1 when the WAD has no such lump
    */
    private seekLump(lumpName: string): number {
        const wad = this.wad!;
        if (this.directory === null) {
            this.directory = WadArchivePersistence.importDirectory(wad);
        }
        const index = this.directory.findLump(lumpName);
        if (index < 0) {
            return -1;
        }
        const lump = this.directory.getLump(index);
        wad.seek(lump.getPosition());
        return lump.getSize();
    }

    /** The light map that a selection names, with its palette A; null for none. */
    private colorMapHudOf(request: DoomViewerRequest): DoomViewerColorMapHud | null {
        const selection = DoomViewerElementPath.colorMapOf(request.elementName, request.type);
        if (selection === null) {
            return null;
        }
        try {
            const maps = this.colorMapsOf(selection.getLump());
            const palettes = this.palettesOf(this.colorMapPalette.lump);
            const palette = this.colorMapPalette.palette;
            if (
                maps === null ||
                palettes === null ||
                selection.getMap() >= maps.getCount() ||
                palette >= palettes.size()
            ) {
                return null;
            }
            return { original: palettes.get(palette), map: maps.getMap(selection.getMap()) };
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The light maps could not be read"));
            return null;
        }
    }

    /** The light maps of a lump, read once; null when the WAD has no such lump. */
    private colorMapsOf(lumpName: string): DoomColorMaps | null {
        const cached = this.colorMaps.get(lumpName);
        if (cached !== undefined) {
            return cached;
        }
        const size = this.seekLump(lumpName);
        if (size < 0) {
            return null;
        }
        const maps = DoomColorMapPersistence.importColorMaps(this.wad!, size);
        this.colorMaps.set(lumpName, maps);
        return maps;
    }

    /** The palettes of a lump, read once; null when the WAD has no such lump. */
    private palettesOf(lumpName: string): ArrayList<RGBColorPalette> | null {
        const cached = this.palettes.get(lumpName);
        if (cached !== undefined) {
            return cached;
        }
        const size = this.seekLump(lumpName);
        if (size < 0) {
            return null;
        }
        const palettes = DoomPalettePersistence.importPalettes(this.wad!, size);
        this.palettes.set(lumpName, palettes);
        return palettes;
    }

    private updateTitle(): void {
        if (this.title === null || this.viewer === null) {
            return;
        }
        this.title.textContent = this.viewer.getTitle().replace(/^DoomExample - /, "");
        this.title.hidden = false;
    }

    private listen(
        target: HTMLElement,
        type: string,
        listener: (event: Event) => void,
        options?: AddEventListenerOptions,
    ): void {
        target.addEventListener(type, listener, options);
        this.cleanups.push(() => target.removeEventListener(type, listener, options));
    }

    private onKeyDown(event: KeyboardEvent): void {
        const keyEvent = WebSystem.toVitralKeyEvent(event);
        if (keyEvent.getKeycode() === KeyEvent.KEY_ESC) {
            if (this.listener !== null) {
                event.preventDefault();
                this.listener.unselectAllElementsRequested();
            }
            return;
        }
        if (this.viewer === null || event.ctrlKey || event.metaKey) {
            return;
        }
        event.preventDefault();
        try {
            this.viewer.keyPressed(keyEvent);
        } catch (error) {
            this.reportStatus(DoomAssetViewer.messageOf(error, "The map could not be read"));
        }
        this.updateTitle();
        this.draw();
    }

    private onKeyUp(event: KeyboardEvent): void {
        if (this.viewer === null) {
            return;
        }
        this.viewer.keyReleased(WebSystem.toVitralKeyEvent(event));
        this.draw();
    }

    private onPointerDown(event: PointerEvent): void {
        const canvas = this.canvas!;
        canvas.focus({ preventScroll: true });
        canvas.setPointerCapture(event.pointerId);
        if (this.soundBar.processMousePressedEvent(WebSystem.toVitralSurfaceMouseEvent(event, canvas))) {
            this.pressed = null;
            this.draw();
            return;
        }
        this.pressed = event.button === 0 ? { x: event.clientX, y: event.clientY } : null;
        this.viewer?.mousePressed(WebSystem.toVitralMouseEvent(event, canvas));
        this.draw();
    }

    private onPointerMove(event: PointerEvent): void {
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, this.canvas!);
        if (
            event.buttons !== 0
                ? this.soundBar.processMouseDraggedEvent(surfaceEvent)
                : this.soundBar.processMouseMovedEvent(surfaceEvent)
        ) {
            this.draw();
            return;
        }
        if (this.viewer === null) {
            return;
        }
        const mouseEvent = WebSystem.toVitralMouseEvent(event, this.canvas!);
        if (event.buttons !== 0) {
            this.forgetThePressAwayFrom(event);
            this.viewer.mouseDragged(mouseEvent);
        } else {
            this.viewer.mouseMoved(mouseEvent);
        }
        this.draw();
    }

    private onPointerUp(event: PointerEvent): void {
        const canvas = this.canvas!;
        if (this.soundBar.processMouseReleasedEvent(WebSystem.toVitralSurfaceMouseEvent(event, canvas))) {
            if (canvas.hasPointerCapture(event.pointerId)) {
                canvas.releasePointerCapture(event.pointerId);
            }
            this.draw();
            return;
        }
        if (this.viewer !== null) {
            const mouseEvent = WebSystem.toVitralMouseEvent(event, canvas);
            this.viewer.mouseReleased(mouseEvent);
            this.viewer.mouseClicked(mouseEvent);
            this.forgetThePressAwayFrom(event);
            if (this.pressed !== null && event.button === 0) {
                this.pickElement(event, canvas);
            }
        }
        this.pressed = null;
        if (canvas.hasPointerCapture(event.pointerId)) {
            canvas.releasePointerCapture(event.pointerId);
        }
        this.draw();
    }

    private forgetThePressAwayFrom(event: PointerEvent): void {
        const pressed = this.pressed;
        if (
            pressed !== null &&
            Math.hypot(event.clientX - pressed.x, event.clientY - pressed.y) > DoomAssetViewer.CLICK_DISTANCE
        ) {
            this.pressed = null;
        }
    }

    /**
    Asks the host to select the vertex, the line, the side of a line or the line segment of the BSP near the pointer, or
    the sector or the leaf of the BSP under it; without a host, selects it.
    */
    private pickElement(event: PointerEvent, canvas: HTMLCanvasElement): void {
        const viewer = this.viewer!;
        const bounds = canvas.getBoundingClientRect();
        const x = ((event.clientX - bounds.left) * canvas.width) / Math.max(1, bounds.width);
        const y = ((event.clientY - bounds.top) * canvas.height) / Math.max(1, bounds.height);
        const vertex = viewer.pickVertexAt(x, y);
        const line = viewer.pickLineAt(x, y);
        const lineSide = viewer.pickLineSideAt(x, y);
        const sector = viewer.pickSectorAt(x, y);
        const leaf = viewer.pickLeafAt(x, y);
        const lineSegment = viewer.pickLineSegmentAt(x, y);
        if (vertex >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfVertex(viewer.getMapName(), vertex),
                DoomViewerElementPath.VERTEX_TYPE,
            );
        } else if (line >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfLine(viewer.getMapName(), line),
                DoomViewerElementPath.LINE_TYPE,
            );
        } else if (lineSide >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfLineSide(viewer.getMapName(), lineSide),
                DoomViewerElementPath.LINE_SIDE_TYPE,
            );
        } else if (sector >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfSector(viewer.getMapName(), sector),
                DoomViewerElementPath.SECTOR_TYPE,
            );
        } else if (leaf >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfLeaf(viewer.getMapName(), leaf),
                DoomViewerElementPath.LEAF_TYPE,
            );
        } else if (lineSegment >= 0) {
            this.requestElement(
                DoomViewerElementPath.pathOfLineSegment(viewer.getMapName(), lineSegment),
                DoomViewerElementPath.LINE_SEGMENT_TYPE,
            );
        }
    }

    private requestElement(path: string, type: string): void {
        if (this.listener === null) {
            this.selectElement(path, type);
        } else {
            this.listener.selectElementRequested(path, type);
        }
    }

    private onWheel(event: WheelEvent): void {
        event.preventDefault();
        this.viewer?.mouseWheelMoved(WebSystem.toVitralWheelEvent(event, this.canvas!));
        this.draw();
    }

    /** Asks for a frame; while the viewer is animated, the frames go on. */
    private draw(): void {
        this.repaintRequested = true;
        if (this.rendering) {
            return;
        }
        void this.renderLoop().catch((error: unknown) =>
            this.reportStatus(DoomAssetViewer.messageOf(error, "The Doom viewer could not draw")),
        );
    }

    private async renderLoop(): Promise<void> {
        this.rendering = true;
        try {
            while (this.repaintRequested) {
                this.repaintRequested = false;
                await this.drawFrame();
            }
        } finally {
            this.rendering = false;
        }
        this.waitForTheNextFrame();
    }

    /** While the viewer is animated, draws again when there is something new to see. */
    private waitForTheNextFrame(): void {
        const textureAnimated = this.textureLump !== null && this.textureLump.isAnimated();
        if (
            this.viewer === null ||
            this.isCovered() ||
            (!this.viewer.isAnimated() && !textureAnimated && !this.soundBar.isAnimated()) ||
            this.animationFrame !== null ||
            this.disposed ||
            this.gl === null ||
            this.gl.isContextLost()
        ) {
            return;
        }
        this.animationFrame = requestAnimationFrame(() => {
            this.animationFrame = null;
            const now = performance.now() / 1000.0;
            if (
                this.viewer !== null &&
                ((this.viewer.isAnimated() && this.viewer.isFrameDue(now)) ||
                    this.textureLumpStepAt(now) !== this.textureLumpStep ||
                    this.soundBar.isAnimated())
            ) {
                this.draw();
            } else {
                this.waitForTheNextFrame();
            }
        });
    }

    /** Whether a view of the page covers the one of the maps, which is not drawn then */
    private isCovered(): boolean {
        return this.music !== null || this.shownInstruments !== null;
    }

    private async drawFrame(): Promise<void> {
        const gl = this.gl;
        const viewer = this.viewer;
        const canvas = this.canvas;
        if (gl === null || viewer === null || canvas === null || gl.isContextLost() || this.isCovered()) {
            return;
        }
        const width = Math.max(1, Math.floor(canvas.clientWidth * window.devicePixelRatio));
        const height = Math.max(1, Math.floor(canvas.clientHeight * window.devicePixelRatio));
        if (canvas.width !== width || canvas.height !== height) {
            canvas.width = width;
            canvas.height = height;
        }
        viewer.reshape(gl, width, height);
        if (viewer.isAnimated()) {
            viewer.tick(performance.now() / 1000.0);
        }
        await viewer.display(gl);
        if (viewer.getDemoName() !== null) {
            this.updateTitle();
        }
        this.followTheDemo();
        const hud = this.paletteHud;
        if (hud !== null) {
            await this.paletteRenderer.draw(gl, hud.palette, hud.name, hud.color, 0, 0, width, height);
        }
        const colorMapHud = this.colorMapHud;
        if (colorMapHud !== null) {
            await this.colorMapRenderer.draw(gl, colorMapHud.original, colorMapHud.map, 0, 0, width, height);
        }
        const textScreen = this.textScreen;
        const vgaFont = this.vgaFont;
        if (textScreen !== null && vgaFont !== null) {
            await this.textScreenRenderer.draw(gl, textScreen, vgaFont, 0, 0, width, height);
        }
        const textureLump = this.textureLump;
        const composition = this.textureComposition;
        const palettes = textureLump === null && composition === null ? null : this.palettesOf("PLAYPAL");
        const now = performance.now() / 1000.0;
        this.textureLumpStep = this.textureLumpStepAt(now);
        if (textureLump !== null && palettes !== null && palettes.size() > 0) {
            await this.textureLumpRenderer.draw(
                gl,
                textureLump,
                palettes.get(0),
                DoomAssetViewer.ticOf(now),
                width,
                height,
            );
        }
        if (composition !== null && palettes !== null && palettes.size() > 0) {
            await this.textureCompositionRenderer.draw(
                gl,
                composition,
                palettes.get(0),
                this.selectedPatch,
                width,
                height,
            );
        }
        if (this.soundBar.getPlayer() !== null) {
            const bar = this.soundBar.getBar();
            bar.reshape(width, height);
            this.soundBar.update();
            await this.soundBarRenderer.draw(gl, bar, width, height);
        }
    }

    private static messageOf(error: unknown, fallback: string): string {
        return error instanceof Error ? error.message : fallback;
    }
}

/** The module that `AssetViewerRegistry.load("doom")` gives. */
export const DOOM_ASSET_VIEWER_MODULE: AssetViewerModule = {
    descriptor: DOOM_ASSET_VIEWER_DESCRIPTOR,
    create: () => new DoomAssetViewer(),
};
