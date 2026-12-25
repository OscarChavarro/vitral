import {
    ArrayList,
    Camera,
    CameraControllerAquynza,
    CameraControllerWalker,
    DoomLineSideElevation,
    DoomMapWallPicker,
    DoomMapMediaPersistence,
    DoomDemoPlayback,
    DoomPictureAnimationRange,
    DoomPlayerMotion,
    DoomMapPersistence,
    DoomSceneWalker,
    DoomSkyBackground,
    IOException,
    KeyEvent,
    RendererConfiguration,
    RendererConfigurationController,
    Vector3Dd,
    WadArchivePersistence,
    WadDirectory,
    type CameraController,
    type ColorRgb,
    type DoomDemo,
    type DoomLineSideElevationPart,
    type MouseEvent,
    type PersistenceElement,
} from "@vitral/base";
import { WebGLImageRenderer } from "../../../render/webgl/WebGLImageRenderer.js";
import { WebGLLineRenderer } from "../../../render/webgl/WebGLLineRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "../../../render/webgl/WebGLRendererConfigurationShaderSelector.js";
import { WebGLDoomLineSideElevationRenderer } from "../../../render/webgl/WebGLDoomLineSideElevationRenderer.js";
import { WebGLDoomBspLeafRenderer } from "../../../render/webgl/WebGLDoomBspLeafRenderer.js";
import { WebGLDoomBspLineSegmentElevationRenderer } from "../../../render/webgl/WebGLDoomBspLineSegmentElevationRenderer.js";
import { WebGLDoomLineBlockGridRenderer } from "../../../render/webgl/WebGLDoomLineBlockGridRenderer.js";
import { WebGLDoomSectorReachPairRenderer } from "../../../render/webgl/WebGLDoomSectorReachPairRenderer.js";
import { WebGLDoomBspNodeRenderer } from "../../../render/webgl/WebGLDoomBspNodeRenderer.js";
import { WebGLDoomSectorFlatsRenderer } from "../../../render/webgl/WebGLDoomSectorFlatsRenderer.js";
import { WebGLDoomMapThingRenderer } from "../../../render/webgl/WebGLDoomMapThingRenderer.js";
import { WebGLDoomMapThingViewerRenderer } from "../../../render/webgl/WebGLDoomMapThingViewerRenderer.js";
import { WebGLDoomMapLineRenderer } from "../../../render/webgl/WebGLDoomMapLineRenderer.js";
import { WebGLDoomMapVertexRenderer } from "../../../render/webgl/WebGLDoomMapVertexRenderer.js";
import { WebSystem } from "../../WebSystem.js";
import { DoomMapLineViewer } from "./DoomMapLineViewer.js";
import { DoomMapScene } from "./DoomMapScene.js";
import { DoomMapLeafViewer } from "./DoomMapLeafViewer.js";
import { DoomMapLineSegmentViewer } from "./DoomMapLineSegmentViewer.js";
import { DoomMapBlockGridViewer } from "./DoomMapBlockGridViewer.js";
import { DoomMapSectorReachViewer } from "./DoomMapSectorReachViewer.js";
import { DoomMapNodeViewer } from "./DoomMapNodeViewer.js";
import { DoomMapSectorViewer } from "./DoomMapSectorViewer.js";
import { DoomMapVertexViewer } from "./DoomMapVertexViewer.js";

/**
 * The demo that plays: its commands, the player that walks with them, with its
 * own eyes for the free mode, and the mode of the camera before it
 */
interface DoomMapViewerDemo {
    readonly name: string;
    readonly playback: DoomDemoPlayback;
    player: CameraControllerWalker;
    readonly eyes: Camera;
    readonly previousMode: number;
    paused: boolean;
}

/**
 * What the viewer goes back to when none of its vertices, lines, their sides, sectors, nodes, leaves or line segments,
 * nor its REJECT matrix or its BLOCKMAP, are selected any more
 */
interface DoomMapViewerBeforePlan {
    readonly quality: RendererConfiguration;
    readonly mode: number;
    /**
     * What the plan view was entered for: `PLAN_OF_VERTICES`, `PLAN_OF_LINES`, `PLAN_OF_LINE_SIDES`, `PLAN_OF_SECTORS`
     * `PLAN_OF_NODES`, `PLAN_OF_LEAVES`, `PLAN_OF_LINE_SEGMENTS`, `PLAN_OF_SECTOR_REACH` or `PLAN_OF_BLOCK_GRID`
     */
    readonly plan: number;
}

/**
 * Port of `cpp/testsuite/OpenGL4Examples/DoomExample` `DoomMapViewer`.
 *
 * Shows the maps of a WAD file with WebGL, one at a time, with their
 * textures, their flats and their sky (`DoomMapScene`). It is a component
 * without a window: its host gives it a WebGL context and calls its
 * lifecycle (`display`, `reshape`, `dispose`) and its key and mouse methods.
 * The camera starts in `GAME_MODE`: it is the eyes of the first player, which
 * starts where its thing is and walks on the map as in the game
 * (`CameraControllerWalker` with a `DoomSceneWalker`: the arrows, W A S D,
 * Shift, Alt, Caps Lock and dragging the mouse), climbing the steps, falling
 * and with the bob of the walk. There is no game: no weapon, no doors that
 * open, no exits. The map does not change, so the player goes through the
 * lines with a sector behind them (the doors, the secret doors, the windows)
 * and only the one sided walls stop it. Home puts the player at its start
 * again. Tab goes to the free camera, over the whole map and looking at its
 * center, with a yellow arrow where the player is and facing where it looks
 * (`WebGLDoomMapThingViewerRenderer`), which flies with the keys and the mouse of
 * `CameraControllerAquynza` (Home puts it over the map again), and back to the
 * player where it was. The function keys change the configuration of the
 * renderer (`RendererConfigurationController`: F2 wires, F3 surfaces, F7 the
 * shading, F8 or T the textures, ...). Page Down and Page Up show the next and
 * the previous map, going round; Shift-2 and Shift-1 show the next and the
 * previous map, and do nothing at the last and at the first map. The host
 * calls `tick` with the time while `isAnimated` is true. Escape is left to the
 * host.
 *
 * `playDemo` plays a demo (`DoomDemoPlayback`): it shows the map of the demo
 * and the camera is the eyes of the player, which walks with the commands of
 * the demo from the start of the first player instead of the keys and the
 * mouse. Only the walk: there are no monsters, no weapons and no doors
 * that open, so the walk drifts from the one of the game as soon as the game
 * would have gone another way. `pauseDemoAt` stops it after a given tic, going
 * forward from the tic where it is or playing it again from its start to go
 * back, and `resumeDemo` goes on from there. The demo goes on in both modes: Tab goes to the
 * free camera, where the yellow arrow walks with the player while the camera
 * flies with the keys and the mouse, and back to the eyes of the player. At
 * the eyes of the player only Tab and the keys of the renderer act, and the
 * maps do not change while it plays; `stopDemo` goes back to the mode before
 * it.
 *
 * `selectThings` shows things of the map in its scene (`WebGLDoomMapThingViewerRenderer`):
 * all of them or one, as blocks of the shape and the color of their category
 * (yellow arrows for the starts of the players, red arrows for the monsters,
 * cyan stars for the destinations of the teleports...), in both modes: over
 * the scene in the free mode, and in it at the eyes of the player.
 * `unselectAllThings` removes them, and showing another map too.
 *
 * `selectVertices` shows vertices of the map (`DoomMapVertexViewer`): all of
 * them or one, as white boxes from the lowest to the highest 3D vertex of each
 * one, with its index. It turns off everything of the configuration of the
 * renderer but the points, so that the map is only its vertices, red, over
 * black, and goes to the free mode with the camera in a plan view: orthogonal,
 * looking down, with the whole map framed, or the selected vertex in its center
 * with what is around it (Home frames it again). `pickVertexAt` gives the vertex
 * under the pointer there. Tab goes to the eyes of the player, where the vertices and the
 * boxes are seen in 3D, and back to the plan view. `unselectAllVertices` gives
 * back the configuration and the mode before it, and showing another map or
 * playing a demo too.
 *
 * `selectLines` does the same with the lines of the map
 * (`DoomMapLineViewer`): all of them or one, as yellow frames with a line at
 * each height of the floors and the ceilings at its sides. The configuration
 * keeps the points and the wires, so that the edges of the 3D model are white
 * lines and its vertices red points; the numbers of the vertices are written
 * over them, or only those of the two vertices of the selected line, and the
 * plan view frames that line with what is around it. `pickLineAt` gives the
 * line under the pointer, and `unselectAllLines` gives back what was before.
 * `selectLineSides` shows their oriented edges instead, over the surfaces of the
 * map without its wires and points, which are the sides of the lines: each one with a mark into its sector, which is at its right; one
 * alone is drawn among the other edges of its sector, which the plan view
 * frames, and its wall is seen from the front, with its textures, in the upper
 * right corner (`DoomLineSideElevation`), in both modes. `pickLineSideAt` also
 * works at the eyes of the player, where it gives the wall under the pointer.
 *
 * `selectSectors` shows the sectors of the map (`DoomMapSectorViewer`): the
 * configuration keeps only the wires, so that the map is the white edges of its
 * 3D model, and a sector alone is drawn with its surfaces, its floor, its
 * ceiling and the walls that face it, with their textures and without wires,
 * which the plan view frames with what is around it. With all of them selected
 * the whole map is framed. A sector alone also has its ceiling over its floor
 * in the upper left corner, each one with its name (`DoomSectorFlatsPainter`),
 * in both modes. `pickSectorAt` gives the sector of the surface under the
 * pointer, in the plan view and at the eyes of the player.
 *
 * `selectNodes` shows the nodes of the BSP of the map (`DoomMapNodeViewer`)
 * in the same plan view, with the wires of the map as the sectors do: a node
 * alone has the sub sectors of its subtree drawn with their surfaces among the
 * wires of the rest of the map, and over them its figure
 * (`DoomBspNodePainter`), the frames of the boxes of its children, of the
 * colors of their boxes in the drawing of the tree (`DoomBspTreeLayout`), its
 * partition line clipped to the box of the vertices of the map and the arrow
 * of its direction from the square of its origin, and the view frames its
 * boxes with what is around them. With all of them selected the whole map is
 * framed, with the root of the tree drawn the same way, its number followed by
 * `(root)`, and its subtree, the whole map, with its surfaces.
 *
 * `selectLeaves` shows the leaves of the BSP of the map, its sub sectors
 * (`DoomMapLeafViewer`), in the same plan view, with the wires of the map as
 * the nodes do: a leaf alone is drawn with its surfaces among the wires of the
 * rest of the map, and over it its figure (`DoomBspLeafPainter`): its walls,
 * the line segments of the leaf, in yellow with a mark into it, and its
 * openings, the edges that the partition lines of the nodes above it make, in
 * dashed cyan with the number of the node of each one, with its table (its
 * sector, its line segments and its openings) in the upper left corner; the
 * view frames it with what is around it. With all of them selected the whole
 * map is framed with its surfaces and every leaf over it, thin.
 * `pickLeafAt` gives the leaf of the surface under the pointer, in the plan
 * view and at the eyes of the player.
 *
 * `selectLineSegments` shows the line segments of the BSP of the map, its
 * segs (`DoomMapLineSegmentViewer`), in the same plan view and with the same
 * configuration as the leaves: a line segment alone is drawn inside its leaf,
 * which the viewer of the leaves draws (its surfaces, its walls, its openings
 * and its table, where the row of the line segment is white), as an oriented
 * edge with a mark into the leaf and the numbers of its vertices, and its wall
 * is seen from the front in the upper right corner, in both modes: the wall of
 * the whole side of its line, with its textures, the span of the line segment
 * framed in white, the rest under a veil and the cuts of the BSP in cyan
 * (`DoomBspLineSegmentElevation`). With all of them selected the whole map is
 * framed with its surfaces and every line segment over it.
 * `pickLineSegmentAt` gives the line segment of the side where the pointer is,
 * near a line, in the plan view, and the one of the wall that is seen at the
 * eyes of the player.
 *
 * `selectSectorReach` shows a cell of the REJECT matrix of the map, a pair of
 * sectors (`DoomMapSectorReachViewer`), in the same plan view and with the same
 * configuration as the sectors: both sectors with their surfaces among the
 * wires of the rest of the map, the sight line from the center of the first one
 * to the center of the second one, yellow, with their numbers at its ends, and
 * in the upper left corner the two sectors and what the bit of the pair says.
 * The view frames both sectors; with the matrix alone it frames the whole map.
 *
 * `selectBlockGrid` shows the BLOCKMAP of the map (`DoomMapBlockGridViewer`)
 * in the same plan view, over the wires of the map: the grid of blocks of 128
 * map units with its origin, and the lines of every list, yellow the two sided
 * ones and red the one sided ones; or the block of an offset, or the blocks of
 * a list, veiled and framed in cyan, with the lines of their list, thick and
 * numbered, and the line of a selected word of the list in white. The HUD says
 * the size of the grid, or the blocks, their list and its lines.
 *
 * The configuration of the plan view is set only when it is entered: what the
 * user changes then with the function keys (the surfaces, the textures) stays
 * while other elements of the same kind are selected. Vertices, lines, sides,
 * sectors, nodes, leaves, line segments, the cells of the REJECT matrix and the BLOCKMAP have each their own. The
 * sides, the sectors, the nodes, the leaves, the line segments, the cells of the REJECT matrix and the BLOCKMAP also
 * keep the mode: the plan view is entered in the free mode, and the eyes
 * of the player (Tab) stay while other elements of the same kind are selected.
 *
 * The liquids and the walls that change or scroll in the game do it here too,
 * with the tics of the clock that the host gives to `tick`; when nothing else
 * moves, `isFrameDue` says when there is something new to draw.
 *
 * The C++ viewer opens the WAD file by its path; a browser opens it
 * asynchronously, so the host opens it and the viewer takes it. The viewer
 * keeps the context it last displayed with (`context`), as C++ relies on the
 * current OpenGL context, to release a scene when another map is shown.
 * `prepare` (not in C++) compiles the shader programs before the first frame.
 */
export class DoomMapViewer {
    /** The modes of the camera */
    static readonly FREE_MODE = 0;
    static readonly GAME_MODE = 1;

    /** The kinds of the plan view, each one with its own configuration */
    private static readonly PLAN_OF_VERTICES = 0;
    private static readonly PLAN_OF_LINES = 1;
    private static readonly PLAN_OF_LINE_SIDES = 2;
    private static readonly PLAN_OF_SECTORS = 3;
    private static readonly PLAN_OF_NODES = 4;
    private static readonly PLAN_OF_LEAVES = 5;
    private static readonly PLAN_OF_LINE_SEGMENTS = 6;
    private static readonly PLAN_OF_SECTOR_REACH = 7;
    private static readonly PLAN_OF_BLOCK_GRID = 8;

    /** The distance a key moves the camera, in map units */
    private static readonly CAMERA_STEP = 32.0;
    /** The vertical field of view of the engine, in degrees: 2 atan(100 / 160) */
    private static readonly GAME_FIELD_OF_VIEW = 64.0107;

    private readonly wadName: string;
    private wad: PersistenceElement | null;
    /** Whether the viewer closes the WAD, or its host does */
    private readonly ownsWad: boolean;
    private directory: WadDirectory;
    private maps: ArrayList<number>;
    private readonly skyFlat: string;
    private readonly skyTexture: string;
    private current: number;
    private mode: number;
    private readonly camera: Camera;
    private readonly controller: CameraControllerAquynza;
    /** The player on the map, also in the free mode, where the arrow shows it */
    private walker: DoomSceneWalker | null;
    /** The camera at the eyes of the player in `GAME_MODE`, or null in the free mode */
    private gameController: CameraControllerWalker | null;
    private readonly quality: RendererConfiguration;
    private readonly qualityController: RendererConfigurationController;
    private scene: DoomMapScene | null;
    /** The selected things of the map, and where the player is in the free mode */
    private readonly things: WebGLDoomMapThingViewerRenderer;
    private readonly vertices: DoomMapVertexViewer;
    private readonly lines: DoomMapLineViewer;
    private readonly sectors: DoomMapSectorViewer;
    private readonly nodes: DoomMapNodeViewer;
    private readonly leaves: DoomMapLeafViewer;
    /** The selected line segments, inside their leaves, with the wall of one in the HUD */
    private readonly segs: DoomMapLineSegmentViewer;
    /** The REJECT matrix, with the two sectors of its chosen cell */
    private readonly reach: DoomMapSectorReachViewer;
    /** The BLOCKMAP, with its selected blocks and their lines */
    private readonly blockGrid: DoomMapBlockGridViewer;
    /** The wall of the selected side of a line, seen from the front in the HUD, or null */
    private elevation: DoomLineSideElevation | null;
    private readonly elevationRenderer: WebGLDoomLineSideElevationRenderer;
    /** The flats of the selected sector, in the HUD */
    private readonly flatsRenderer: WebGLDoomSectorFlatsRenderer;
    /** The tic of the animations of the images, from the clock of the host */
    private animationTic: number;
    /** What was before the plan view of the vertices or of the lines, or null when none is selected */
    private beforePlan: DoomMapViewerBeforePlan | null;
    /** Whether the plan view is as it was framed: the camera was not moved since then */
    private planFramed: boolean;
    /** True once the scene went to the GPU */
    private drawn: boolean;
    /** The context of the last frame, which holds the GPU copies of the scene */
    private context: WebGL2RenderingContext | null;
    /** The demo that plays, with the mode of the camera before it, or null */
    private demo: DoomMapViewerDemo | null;

    /**
     * Reads the directory of the WAD and the first map to show.
     * @param wadPath the WAD file, by its name or URL
     * @param inWad the WAD file, open, kept open while the viewer lives
     * @param mapName the first map to show (E1M1, MAP01), or empty for the first
     * map of the file
     * @param inSkyFlat the flat of the ceilings of the sky, which are not drawn
     * @param inSkyTexture the sky texture, or empty for the one of the engine for
     * the name of each map (`skyTextureOf`)
     * @param inOwnsWad whether the viewer closes the WAD (when it fails and in
     * `dispose`), or leaves it to its host (not in C++)
     * @throws IOException when the file cannot be read, has no maps, or
     * has not the map asked for
     */
    constructor(
        wadPath: string,
        inWad: PersistenceElement,
        mapName: string,
        inSkyFlat: string,
        inSkyTexture: string,
        inOwnsWad = true,
    ) {
        this.wadName = DoomMapViewer.fileNameOf(wadPath);
        this.wad = inWad;
        this.ownsWad = inOwnsWad;
        this.directory = new WadDirectory();
        this.maps = new ArrayList<number>();
        this.skyFlat = inSkyFlat;
        this.skyTexture = inSkyTexture;
        this.current = 0;
        this.mode = DoomMapViewer.GAME_MODE;
        this.camera = new Camera();
        this.controller = new CameraControllerAquynza(this.camera);
        this.walker = null;
        this.gameController = null;
        this.quality = new RendererConfiguration();
        this.qualityController = new RendererConfigurationController(this.quality);
        this.scene = null;
        this.things = new WebGLDoomMapThingViewerRenderer();
        this.vertices = new DoomMapVertexViewer();
        this.lines = new DoomMapLineViewer();
        this.sectors = new DoomMapSectorViewer();
        this.nodes = new DoomMapNodeViewer();
        this.leaves = new DoomMapLeafViewer();
        this.segs = new DoomMapLineSegmentViewer();
        this.reach = new DoomMapSectorReachViewer();
        this.blockGrid = new DoomMapBlockGridViewer();
        this.elevation = null;
        this.elevationRenderer = new WebGLDoomLineSideElevationRenderer({
            createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
                WebSystem.calculateLabelImage(text, color, fontSize),
        });
        this.flatsRenderer = new WebGLDoomSectorFlatsRenderer({
            createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
                WebSystem.calculateLabelImage(text, color, fontSize),
        });
        this.animationTic = 0;
        this.beforePlan = null;
        this.planFramed = false;
        this.drawn = false;
        this.context = null;
        this.demo = null;
        try {
            this.directory = WadArchivePersistence.importDirectory(this.wad);
            this.maps = DoomMapPersistence.findMaps(this.directory);
            if (this.maps.size() === 0) {
                throw new IOException(wadPath + " has no maps");
            }
            let first = 0;
            if (mapName.length > 0) {
                first = -1;
                for (let i = 0; i < this.maps.size(); i++) {
                    if (this.directory.getLump(this.maps.get(i)).getName().toUpperCase() === mapName.toUpperCase()) {
                        first = i;
                    }
                }
                if (first < 0) {
                    throw new IOException(wadPath + " has no map " + mapName);
                }
            }
            this.controller.setDeltaMovement(DoomMapViewer.CAMERA_STEP);
            this.quality.setShadingType(RendererConfiguration.SHADING_TYPE_NOLIGHT);
            this.quality.setSurfaces(true);
            this.quality.setWires(false);
            this.quality.setTexture(true);
            this.show(first);
        } catch (error) {
            this.gameController = null;
            this.walker = null;
            this.scene = null;
            if (this.ownsWad) {
                this.wad.close();
            }
            this.wad = null;
            throw error;
        }
    }

    /** The name of a file, the last part of its path or URL (`java.io.File.getName`) */
    private static fileNameOf(path: string): string {
        const withoutQuery = path.split(/[?#]/)[0] ?? path;
        return withoutQuery.substring(withoutQuery.lastIndexOf("/") + 1);
    }

    /** The name of the WAD, the map, its number and its size, for the title of the window, and the demo that plays */
    getTitle(): string {
        const demo = this.demo;
        const demoTitle =
            demo === null
                ? ""
                : " - " +
                  demo.name +
                  ", tic " +
                  String(demo.playback.getTic()) +
                  " of " +
                  String(demo.playback.getDemo().getTicCount()) +
                  (demo.paused ? " (paused)" : "");
        return (
            "DoomExample - " +
            this.wadName +
            " - " +
            this.directory.getLump(this.maps.get(this.current)).getName() +
            " (" +
            String(this.current + 1) +
            " of " +
            String(this.maps.size()) +
            "), " +
            String(this.scene!.getRenderer().getTriangleCount()) +
            " triangles" +
            demoTitle
        );
    }

    /**
     * Plays a demo: shows its map and makes the player walk from its start
     * with the commands of the demo, at the eyes of the player, from the tic
     * `firstTic` (the tics before it are played at once). A demo that
     * plays is replaced, in the mode it was watched.
     * @throws IOException when the WAD has not the map of the demo
     */
    playDemo(name: string, demo: DoomDemo, firstTic: number): void {
        const mapName = demo.getMapName(this.hasEpisodes());
        const index = this.indexOfMap(mapName);
        if (index < 0) {
            throw new IOException(this.wadName + " has no map " + mapName);
        }
        this.leaveThePlan();
        const previousMode = this.demo === null ? this.mode : this.demo.previousMode;
        const mode = this.demo === null ? DoomMapViewer.GAME_MODE : this.mode;
        this.demo = null;
        this.mode = mode;
        if (index === this.current) {
            this.startThePlayer();
        } else {
            try {
                this.show(index);
            } catch (error) {
                this.setMode(previousMode);
                throw error;
            }
        }
        const playback = new DoomDemoPlayback(demo);
        for (let tic = 0; tic < firstTic; tic++) {
            const command = playback.nextCommand();
            if (command === null) {
                break;
            }
            this.walker!.tic(command);
        }
        const eyes = new Camera();
        const player = new CameraControllerWalker(eyes, this.walker!);
        player.setCommandSource(playback);
        this.demo = { name, playback, player, eyes, previousMode, paused: false };
        if (mode === DoomMapViewer.GAME_MODE) {
            this.lookAsThePlayer();
        }
    }

    /**
     * Pauses a demo after its first `tics` tics, playing it when it is not the
     * demo that plays: the tics after the current one are played at once, and
     * an earlier tic plays the demo again from its start
     * @throws IOException when the WAD has not the map of the demo
     */
    pauseDemoAt(name: string, demo: DoomDemo, tics: number): void {
        const current = this.demo;
        if (current === null || current.name !== name || tics < current.playback.getTic()) {
            this.playDemo(name, demo, tics);
        } else {
            while (current.playback.getTic() < tics) {
                const command = current.playback.nextCommand();
                if (command === null) {
                    break;
                }
                this.walker!.tic(command);
            }
        }
        const paused = this.demo!;
        paused.paused = true;
        paused.player.setCamera(this.mode === DoomMapViewer.GAME_MODE ? this.camera : paused.eyes);
    }

    /** Goes on with a paused demo, from its tic */
    resumeDemo(): void {
        const demo = this.demo;
        if (demo === null || !demo.paused) {
            return;
        }
        demo.paused = false;
        const camera = this.mode === DoomMapViewer.GAME_MODE ? this.camera : demo.eyes;
        demo.player = new CameraControllerWalker(camera, this.walker!);
        demo.player.setCommandSource(demo.playback);
        if (this.mode === DoomMapViewer.GAME_MODE) {
            this.gameController = demo.player;
        }
    }

    /** Whether a demo is paused */
    isDemoPaused(): boolean {
        return this.demo !== null && this.demo.paused;
    }

    /** Whether the player walks with a demo, which is not paused and has not ended */
    isDemoPlaying(): boolean {
        return this.demo !== null && !this.demo.paused && !this.demo.playback.isFinished();
    }

    /** The seconds from the start of the demo shown to its tic, or 0 */
    getDemoSeconds(): number {
        return this.demo === null ? 0.0 : this.demo.playback.getTic() / DoomPlayerMotion.TICS_PER_SECOND;
    }

    /** Stops the demo that plays, if any, and goes back to the mode of the camera before it */
    stopDemo(): void {
        if (this.demo === null) {
            return;
        }
        const previousMode = this.demo.previousMode;
        this.demo = null;
        this.setMode(previousMode);
    }

    /**
     * Shows the map with a name (E1M1, MAP01), unless it is the map shown or a
     * demo plays, which keeps its map
     * @param keepsThePlan whether elements of the kind shown in the plan view
     * will be selected in the new map, which keeps the configuration
     * @return whether the WAD has a map with that name
     * @throws IOException when the map cannot be read
     */
    showMapNamed(mapName: string, keepsThePlan: boolean): boolean {
        const index = this.indexOfMap(mapName);
        if (index < 0) {
            return false;
        }
        if (index !== this.current && this.demo === null) {
            const before = this.beforePlan;
            const quality = this.quality.clone();
            this.show(index);
            if (keepsThePlan && before !== null) {
                this.beforePlan = before;
                this.quality.clone(quality);
            }
        }
        return true;
    }

    /**
     * Shows things of the map with a name in its scene: all of them, or the
     * one with an index among the things of the map; nothing when it is not
     * the map shown
     * @param thing the index of the thing, or -1 for all of them
     * @return whether the map is the map shown
     */
    selectThings(mapName: string, thing: number): boolean {
        if (this.indexOfMap(mapName) !== this.current) {
            this.things.unselectAllThings();
            return false;
        }
        if (thing < 0) {
            this.things.selectAllThings();
        } else {
            this.things.selectThing(thing);
        }
        return true;
    }

    /** Removes the things shown in the scene */
    unselectAllThings(): void {
        this.things.unselectAllThings();
    }

    /**
     * Shows vertices of the map with a name, from above: all of them, or the
     * one with an index among the vertices of the map; nothing when it is not
     * the map shown or it has not that vertex. Selecting again what is
     * selected leaves the view as it is
     * @param vertex the index of the vertex, or -1 for all of them
     * @return whether the vertices are shown
     */
    selectVertices(mapName: string, vertex: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            vertex >= this.scene!.getMap().getVertices().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.vertices.isSelected(vertex)) {
            return true;
        }
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        this.enterThePlan(DoomMapViewer.PLAN_OF_VERTICES);
        if (vertex < 0) {
            this.vertices.selectAllVertices();
        } else {
            this.vertices.selectVertex(vertex);
        }
        this.setMode(DoomMapViewer.FREE_MODE);
        return true;
    }

    /**
     * Shows lines of the map with a name, from above: all of them, or the one
     * with an index among the lines of the map; nothing when it is not the map
     * shown or it has not that line. Selecting again what is selected leaves
     * the view as it is
     * @param line the index of the line, or -1 for all of them
     * @return whether the lines are shown
     */
    selectLines(mapName: string, line: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            line >= this.scene!.getMap().getLines().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.lines.isLineSelected(line)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.enterThePlan(DoomMapViewer.PLAN_OF_LINES);
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        if (line < 0) {
            this.lines.selectAllLines();
        } else {
            this.lines.selectLine(line);
        }
        this.setMode(DoomMapViewer.FREE_MODE);
        return true;
    }

    /**
     * The line of the map near a pixel of the plan view of the lines; a line
     * that only the 3D model has gets a note beside it instead, until the next
     * call
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the line among the lines of the map, or -1 for none
     */
    pickLineAt(x: number, y: number): number {
        if (!this.lines.hasLineSelection() || this.mode !== DoomMapViewer.FREE_MODE) {
            return -1;
        }
        return this.lines.pickLine(this.camera, () => this.scene!.createSurfaces(), x, y);
    }

    /**
     * Shows sides of the lines of the map with a name, as oriented edges and
     * from above: all of them, or the one with an index among the sides of the
     * map; nothing when it is not the map shown or it has not that side.
     * Selecting again what is selected leaves the view as it is, and selecting
     * other sides at the eyes of the player stays there
     * @param lineSide the index of the side, or -1 for all of them
     * @return whether the sides are shown
     */
    selectLineSides(mapName: string, lineSide: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            lineSide >= this.scene!.getMap().getLineSides().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.lines.isLineSideSelected(lineSide)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_LINE_SIDES) && this.mode === DoomMapViewer.GAME_MODE;
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        if (lineSide < 0) {
            this.lines.selectAllLineSides();
        } else {
            this.lines.selectLineSide(lineSide);
            this.elevation = DoomLineSideElevation.ofLineSide(this.scene!.getMap(), this.scene!.getMedia(), lineSide);
        }
        if (!this.lines.hasSelection()) {
            this.leaveThePlan();
            return false;
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * The side of a line of the map at a pixel while the sides are shown. In the
     * plan view it is the one where the pixel is, near the line, or the other one
     * of the line when that one is selected; with the notes of `pickLineAt`. At
     * the eyes of the player it is the one of the wall that is seen at the pixel
     * (`DoomMapWallPicker`), and none over a floor, a ceiling or the sky
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the side among the sides of the map, or -1 for none
     */
    pickLineSideAt(x: number, y: number): number {
        if (!this.lines.hasLineSideSelection()) {
            return -1;
        }
        if (this.mode === DoomMapViewer.GAME_MODE) {
            return new DoomMapWallPicker(this.scene!.getMap(), this.scene!.getMedia()).pick(this.camera, x, y);
        }
        return this.lines.pickLineSide(this.camera, () => this.scene!.createSurfaces(), x, y);
    }

    /**
     * Shows sectors of the map with a name: the whole map as its wires, and the
     * sector with an index with its surfaces, from above; all of them, framing
     * the whole map, with -1; nothing when it is not the map shown or it has not
     * that sector. Selecting again what is selected leaves the view as it is,
     * and selecting other sectors at the eyes of the player stays there
     * @param sector the index of the sector, or -1 for all of them
     * @return whether the sectors are shown
     */
    selectSectors(mapName: string, sector: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            sector >= this.scene!.getMap().getSectors().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.sectors.isSelected(sector)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_SECTORS) && this.mode === DoomMapViewer.GAME_MODE;
        if (sector < 0) {
            this.sectors.selectAllSectors();
        } else {
            this.sectors.selectSector(sector);
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * Shows nodes of the BSP of the map with a name, from above, over the wires
     * of the map: the node with an index as its figure, framing the boxes of its
     * children; all of them, framing the whole map with the root of the tree drawn,
     * with -1; nothing when it is not the map shown or it has not that node.
     * Selecting again what is selected leaves the view as it is, and selecting
     * other nodes at the eyes of the player stays there
     * @param node the index of the node, or -1 for all of them
     * @return whether the nodes are shown
     */
    selectNodes(mapName: string, node: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            node >= this.scene!.getMap().getNodes().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.nodes.isSelected(node)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        const staysAtTheEyes = !this.enterThePlan(DoomMapViewer.PLAN_OF_NODES) && this.mode === DoomMapViewer.GAME_MODE;
        if (node < 0) {
            this.nodes.selectAllNodes();
        } else {
            this.nodes.selectNode(node);
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * Shows leaves of the BSP of the map with a name (its sub sectors), from
     * above, over the wires of the map: the leaf with an index with its
     * surfaces, its walls, its openings and its table, framing it; all of them,
     * framing the whole map with its surfaces, with -1; nothing when it is not
     * the map shown or it has not that leaf. Selecting again what is selected
     * leaves the view as it is, and selecting other leaves at the eyes of the
     * player stays there
     * @param leaf the index of the leaf, or -1 for all of them
     * @return whether the leaves are shown
     */
    selectLeaves(mapName: string, leaf: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            leaf >= this.scene!.getMap().getLeaves().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.leaves.isSelected(leaf)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_LEAVES) && this.mode === DoomMapViewer.GAME_MODE;
        if (leaf < 0) {
            this.leaves.selectAllLeaves();
        } else {
            this.leaves.selectLeaf(leaf);
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * The leaf of the BSP of the surface under a pixel while the leaves are
     * shown, in the plan view and at the eyes of the player
     * (`DoomMapWallPicker`); none over the sky
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the leaf among the leaves of the map, or -1 for none
     */
    pickLeafAt(x: number, y: number): number {
        if (!this.leaves.hasSelection()) {
            return -1;
        }
        return this.leaves.pick(this.camera, x, y);
    }

    /**
     * Shows line segments of the BSP of the map with a name (its segs), from
     * above, over the wires of the map: the line segment with an index inside
     * its leaf, with its wall in the HUD, framing the leaf; all of them,
     * framing the whole map with its surfaces, with -1; nothing when it is not
     * the map shown or it has not that line segment. Selecting again what is
     * selected leaves the view as it is, and selecting other line segments at
     * the eyes of the player stays there
     * @param lineSegment the index of the line segment, or -1 for all of them
     * @return whether the line segments are shown
     */
    selectLineSegments(mapName: string, lineSegment: number): boolean {
        if (
            this.indexOfMap(mapName) !== this.current ||
            this.demo !== null ||
            lineSegment >= this.scene!.getMap().getLineSegments().size()
        ) {
            this.leaveThePlan();
            return false;
        }
        if (this.segs.isSelected(lineSegment)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_LINE_SEGMENTS) && this.mode === DoomMapViewer.GAME_MODE;
        if (lineSegment < 0) {
            this.segs.selectAllLineSegments();
        } else {
            this.segs.selectLineSegment(lineSegment);
        }
        if (!this.segs.hasSelection()) {
            this.leaveThePlan();
            return false;
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * Shows a cell of the REJECT matrix of the map with a name, from above, over
     * the wires of the map: the two sectors of the cell with their surfaces and
     * the sight line between their centers, framing both, or the matrix alone,
     * framing the whole map, with -1; nothing when it is not the map shown.
     * Selecting again what is selected leaves the view as it is, and selecting
     * other cells at the eyes of the player stays there
     * @param from the sector where the monster is, the row of the cell, or -1 for none
     * @param to the sector of its target, the column of the cell, or -1 for none
     * @return whether the matrix is shown
     */
    selectSectorReach(mapName: string, from: number, to: number): boolean {
        if (this.indexOfMap(mapName) !== this.current || this.demo !== null) {
            this.leaveThePlan();
            return false;
        }
        if (this.reach.isSelected(from, to)) {
            return true;
        }
        this.blockGrid.unselectAll();
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_SECTOR_REACH) && this.mode === DoomMapViewer.GAME_MODE;
        if (from < 0 || to < 0) {
            this.reach.selectTable();
        } else {
            this.reach.selectPair(from, to);
        }
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * Shows the BLOCKMAP of the map with a name, from above, over the wires of
     * the map: the whole grid with the lines of every list (block and list -1),
     * the block of an offset or the blocks of a list with the lines of their
     * list, framing them, and the line of a word of the list in white; nothing
     * when it is not the map shown. Selecting again what is selected leaves the
     * view as it is, and selecting other parts of the grid at the eyes of the
     * player stays there
     * @param block the block of a selected offset, or -1
     * @param list the index of a selected list, in the order of the lump, or -1
     * @param word the index of a selected word of the list, from its head, or -1
     * @return whether the grid is shown
     */
    selectBlockGrid(mapName: string, block: number, list: number, word: number): boolean {
        if (this.indexOfMap(mapName) !== this.current || this.demo !== null) {
            this.leaveThePlan();
            return false;
        }
        if (this.blockGrid.isSelected(block, list, word)) {
            return true;
        }
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        const staysAtTheEyes =
            !this.enterThePlan(DoomMapViewer.PLAN_OF_BLOCK_GRID) && this.mode === DoomMapViewer.GAME_MODE;
        this.blockGrid.select(block, list, word);
        if (!staysAtTheEyes) {
            this.setMode(DoomMapViewer.FREE_MODE);
        }
        return true;
    }

    /**
     * The line segment of the BSP at a pixel while the line segments are shown.
     * In the plan view it is the one of the side of the nearest line where the
     * pixel is, or the one of the other side when that one is selected, with
     * the notes of `pickLineAt`; at the eyes of the player it is the one of the
     * wall that is seen at the pixel (`DoomMapWallPicker`), and none over a
     * floor, a ceiling or the sky
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the line segment among the line segments of the map, or -1 for none
     */
    pickLineSegmentAt(x: number, y: number): number {
        if (!this.segs.hasSelection()) {
            return -1;
        }
        return this.segs.pick(
            this.camera,
            () => this.scene!.createSurfaces(),
            x,
            y,
            this.mode === DoomMapViewer.GAME_MODE,
        );
    }

    /**
     * The sector of the surface under a pixel while the sectors are shown, in
     * the plan view and at the eyes of the player (`DoomMapWallPicker`); none
     * over the sky
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the sector among the sectors of the map, or -1 for none
     */
    pickSectorAt(x: number, y: number): number {
        if (!this.sectors.hasSelection()) {
            return -1;
        }
        return this.sectors.pick(this.camera, x, y);
    }

    /**
     * The vertex of the map near a pixel of the plan view of the vertices; a
     * vertex that only the 3D model has gets a note beside it instead, until
     * the next call
     * @param x from the left of the viewport, in its pixels
     * @param y from the top of the viewport, in its pixels
     * @return the index of the vertex among the vertices of the map, or -1 for none
     */
    pickVertexAt(x: number, y: number): number {
        if (!this.vertices.hasSelection() || this.mode !== DoomMapViewer.FREE_MODE) {
            return -1;
        }
        return this.vertices.pick(this.camera, () => this.scene!.createSurfaces(), x, y);
    }

    /** The name of the map shown */
    getMapName(): string {
        return this.directory.getLump(this.maps.get(this.current)).getName();
    }

    /** Removes the vertices shown, and goes back to the configuration and the mode before them */
    unselectAllVertices(): void {
        if (this.vertices.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the lines shown, and goes back to the configuration and the mode before them */
    unselectAllLines(): void {
        if (this.lines.hasLineSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the sides of the lines shown, and goes back to the configuration and the mode before them */
    unselectAllLineSides(): void {
        if (this.lines.hasLineSideSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the sectors shown, and goes back to the configuration and the mode before them */
    unselectAllSectors(): void {
        if (this.sectors.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the nodes shown, and goes back to the configuration and the mode before them */
    unselectAllNodes(): void {
        if (this.nodes.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the leaves shown, and goes back to the configuration and the mode before them */
    unselectAllLeaves(): void {
        if (this.leaves.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the line segments shown, and goes back to the configuration and the mode before them */
    unselectAllLineSegments(): void {
        if (this.segs.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the REJECT matrix shown, and goes back to the configuration and the mode before it */
    unselectAllSectorReach(): void {
        if (this.reach.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /** Removes the BLOCKMAP shown, and goes back to the configuration and the mode before it */
    unselectAllBlockGrid(): void {
        if (this.blockGrid.hasSelection()) {
            this.leaveThePlan();
        }
    }

    /**
     * Whether vertices, lines, sides, sectors, nodes, leaves, line segments or the REJECT matrix of the map are
     * shown, alone and from above
     */
    private isInThePlan(): boolean {
        return (
            this.vertices.hasSelection() ||
            this.lines.hasSelection() ||
            this.sectors.hasSelection() ||
            this.nodes.hasSelection() ||
            this.leaves.hasSelection() ||
            this.segs.hasSelection() ||
            this.reach.hasSelection() ||
            this.blockGrid.hasSelection()
        );
    }

    /**
     * Keeps the configuration and the mode to go back to, and leaves in
     * the configuration of the renderer only what the plan view of a kind shows:
     * the points for the vertices, the points and the wires for the lines, the
     * surfaces for the sides of the lines, and the wires for the sectors (whose
     * selected sector has its surfaces anyway), for the nodes, for the leaves, for the line segments and for the REJECT
     * matrix (whose two sectors have their surfaces anyway). In the plan view of the same kind it
     * leaves the configuration as the user has it
     * @return whether the plan view of the kind was entered now, from another one or from outside the plan view
     */
    private enterThePlan(plan: number): boolean {
        const before = this.beforePlan;
        if (before !== null && before.plan === plan) {
            return false;
        }
        this.beforePlan = {
            quality: before === null ? this.quality.clone() : before.quality,
            mode: before === null ? this.mode : before.mode,
            plan,
        };
        this.quality.setPoints(plan === DoomMapViewer.PLAN_OF_VERTICES || plan === DoomMapViewer.PLAN_OF_LINES);
        this.quality.setWires(
            plan === DoomMapViewer.PLAN_OF_LINES ||
                plan === DoomMapViewer.PLAN_OF_SECTORS ||
                plan === DoomMapViewer.PLAN_OF_NODES ||
                plan === DoomMapViewer.PLAN_OF_LEAVES ||
                plan === DoomMapViewer.PLAN_OF_LINE_SEGMENTS ||
                plan === DoomMapViewer.PLAN_OF_SECTOR_REACH ||
                plan === DoomMapViewer.PLAN_OF_BLOCK_GRID,
        );
        this.quality.setSurfaces(plan === DoomMapViewer.PLAN_OF_LINE_SIDES);
        this.quality.setBoundingVolume(false);
        this.quality.setNormals(false);
        this.quality.setTrianglesNormals(false);
        this.quality.setSelectionCorners(false);
        return true;
    }

    /** Removes the vertices, the lines, their sides or the sectors shown, and places the camera of the mode before them */
    private leaveThePlan(): void {
        if (this.forgetThePlan()) {
            this.setMode(this.mode);
        }
    }

    /**
     * Removes the vertices, the lines, their sides or the sectors shown, with the configuration and the
     * mode before them, without placing the camera
     * @return whether there were any shown
     */
    private forgetThePlan(): boolean {
        const before = this.beforePlan;
        if (before === null) {
            return false;
        }
        this.beforePlan = null;
        this.vertices.unselectAllVertices();
        this.lines.unselectAll();
        this.sectors.unselectAll();
        this.nodes.unselectAll();
        this.leaves.unselectAll();
        this.elevation = null;
        this.segs.unselectAll();
        this.reach.unselectAll();
        this.blockGrid.unselectAll();
        this.quality.clone(before.quality);
        this.mode = before.mode;
        return true;
    }

    /** The name of the demo that plays, or null */
    getDemoName(): string | null {
        return this.demo === null ? null : this.demo.name;
    }

    /** Whether the maps of the WAD are named ExMy, the maps of the games of episodes */
    private hasEpisodes(): boolean {
        for (let i = 0; i < this.maps.size(); i++) {
            if (/^E\dM\d$/i.test(this.directory.getLump(this.maps.get(i)).getName())) {
                return true;
            }
        }
        return false;
    }

    /** The index of a map among the maps of the WAD, or -1 */
    private indexOfMap(mapName: string): number {
        for (let i = 0; i < this.maps.size(); i++) {
            if (this.directory.getLump(this.maps.get(i)).getName().toUpperCase() === mapName.toUpperCase()) {
                return i;
            }
        }
        return -1;
    }

    /**
     * The sky texture of the Doom engine for a map: SKYx for the episode x of
     * ExMy, and for MAPxx SKY1 up to MAP11, SKY2 up to MAP20 and SKY3 after it;
     * SKY1 for other names
     */
    static skyTextureOf(mapName: string): string {
        const name = mapName.toUpperCase();
        if (
            name.length === 4 &&
            name.charAt(0) === "E" &&
            name.charAt(2) === "M" &&
            name.charAt(1) >= "1" &&
            name.charAt(1) <= "9"
        ) {
            return "SKY" + name.substring(1, 2);
        }
        if (name.length === 5 && name.startsWith("MAP")) {
            const number = (name.charCodeAt(3) - "0".charCodeAt(0)) * 10 + (name.charCodeAt(4) - "0".charCodeAt(0));
            return number <= 11 ? "SKY1" : number <= 20 ? "SKY2" : "SKY3";
        }
        return "SKY1";
    }

    /**
     * Goes to a mode of the camera (`GAME_MODE`, `FREE_MODE`), as Tab does: the
     * eyes of the player, where it is, or the camera over the whole map
     */
    setMode(inMode: number): void {
        this.mode = inMode;
        if (this.mode === DoomMapViewer.GAME_MODE) {
            this.lookAsThePlayer();
        } else {
            this.lookAtTheWholeMap();
        }
    }

    /**
     * True in `GAME_MODE`, where the camera moves with the time, while a demo
     * plays, and when the images that are seen change with the time
     */
    isAnimated(): boolean {
        return this.isWalking() || this.hasScrollingImages() || this.hasAnimatedImages();
    }

    /**
     * Whether a frame drawn at a time, in seconds, is not as the last one: always
     * when the player walks, and else at the tics that change the images
     */
    isFrameDue(currentTime: number): boolean {
        if (this.isWalking()) {
            return true;
        }
        const tic = DoomMapViewer.ticOf(currentTime);
        if (this.hasScrollingImages()) {
            return tic !== this.animationTic;
        }
        const ticsPerFrame = DoomPictureAnimationRange.TICS_PER_FRAME;
        return (
            this.hasAnimatedImages() && Math.trunc(tic / ticsPerFrame) !== Math.trunc(this.animationTic / ticsPerFrame)
        );
    }

    private static ticOf(currentTime: number): number {
        return Math.floor(currentTime * DoomPlayerMotion.TICS_PER_SECOND);
    }

    private isWalking(): boolean {
        return this.mode === DoomMapViewer.GAME_MODE || this.demo !== null;
    }

    /** Whether the images of the surfaces of the map are seen */
    private showsImages(): boolean {
        return this.quality.isSurfacesSet() && this.quality.isTextureSet();
    }

    /** The parts of the wall in the HUD, of the selected side or of the side of the selected line segment, or null */
    private partsOfTheHud(): ArrayList<DoomLineSideElevationPart> | null {
        if (this.elevation !== null) {
            return this.elevation.getParts();
        }
        const lineSegment = this.segs.getElevation();
        return lineSegment === null ? null : lineSegment.getSide().getParts();
    }

    /** Whether a wall that scrolls is seen, in the map, in its selected sector or in the HUD */
    private hasScrollingImages(): boolean {
        if (this.showsImages() && this.scene!.getRenderer().hasScrollingWalls()) {
            return true;
        }
        if (
            this.sectors.hasScrollingSurfaces() ||
            this.nodes.hasScrollingSurfaces() ||
            this.leaves.hasScrollingSurfaces() ||
            this.segs.hasScrollingSurfaces() ||
            this.reach.hasScrollingSurfaces()
        ) {
            return true;
        }
        const parts = this.partsOfTheHud();
        for (let i = 0; parts !== null && i < parts.size(); i++) {
            if (parts.get(i).isScrolling()) {
                return true;
            }
        }
        return false;
    }

    /** Whether an image made of several frames is seen, in the map, in its selected sector or in the HUD */
    private hasAnimatedImages(): boolean {
        const media = this.scene!.getMedia();
        if (
            (this.showsImages() && media.getAnimations().size() > 0) ||
            this.sectors.hasAnimatedImages() ||
            this.nodes.hasAnimatedImages() ||
            this.leaves.hasAnimatedImages() ||
            this.segs.hasAnimatedImages() ||
            this.reach.hasAnimatedImages()
        ) {
            return true;
        }
        const parts = this.partsOfTheHud();
        for (let i = 0; parts !== null && i < parts.size(); i++) {
            if (media.findAnimation(parts.get(i).getImage(), false) !== null) {
                return true;
            }
        }
        const sector = this.sectors.getSelectedSector();
        return (
            sector !== null &&
            (media.findAnimation(sector.getFloorFlat(), true) !== null ||
                media.findAnimation(sector.getCeilingFlat(), true) !== null)
        );
    }

    /**
     * Reads a map and its images and builds its scene; the scene of the previous map
     * leaves the GPU, with the context that drew it
     */
    private show(index: number): void {
        const name = this.directory.getLump(this.maps.get(index)).getName();
        const sky = new DoomSkyBackground(
            this.skyFlat,
            this.skyTexture.length === 0 ? DoomMapViewer.skyTextureOf(name) : this.skyTexture,
        );
        const map = DoomMapPersistence.importMap(this.wad!, this.directory, this.maps.get(index), sky);
        const next = new DoomMapScene(
            map,
            DoomMapPersistence.importMapThings(this.wad!, this.directory, this.maps.get(index)),
            DoomMapMediaPersistence.importMedia(this.wad!, this.directory, map),
            this.camera,
        );
        if (this.drawn && this.context !== null) {
            this.scene!.dispose(this.context);
            this.drawn = false;
        }
        this.scene = next;
        this.current = index;
        this.forgetThePlan();
        this.things.setMap(next.getMap(), next.getThings());
        this.vertices.setMap(next.getMap());
        this.lines.setMap(next.getMap());
        this.sectors.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        this.nodes.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        this.leaves.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        this.segs.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        this.reach.setMap(next.getMap(), next.getMedia(), next.getRenderer().getImages());
        this.blockGrid.setMap(next.getMap());
        this.startThePlayer();
        if (this.mode === DoomMapViewer.GAME_MODE) {
            this.lookAsThePlayer();
        } else {
            this.lookAtTheWholeMap();
        }
    }

    /** Puts the player that walks on the map of the scene at its start */
    private startThePlayer(): void {
        this.gameController = null;
        this.walker = new DoomSceneWalker(this.scene!.getMap(), this.scene!.getThings());
    }

    /**
     * Puts the camera south of the map and over it, looking at its center, or
     * in the plan view of the selected elements
     */
    private lookAtTheWholeMap(): void {
        this.gameController = null;
        const minimum = this.scene!.getRenderer().getMinimum();
        const maximum = this.scene!.getRenderer().getMaximum();
        if (this.isInThePlan()) {
            if (this.lines.hasSelection()) {
                this.lines.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.sectors.hasSelection()) {
                this.sectors.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.nodes.hasSelection()) {
                this.nodes.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.leaves.hasSelection()) {
                this.leaves.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.segs.hasSelection()) {
                this.segs.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.reach.hasSelection()) {
                this.reach.lookFromAbove(this.camera, minimum, maximum);
            } else if (this.blockGrid.hasSelection()) {
                this.blockGrid.lookFromAbove(this.camera, minimum, maximum);
            } else {
                this.vertices.lookFromAbove(this.camera, minimum, maximum);
            }
            this.planFramed = true;
            return;
        }
        this.camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        const center = minimum.add(maximum).multiply(0.5);
        const size = maximum.subtract(minimum);
        const extent = size.x() > size.y() ? size.x() : size.y();
        this.camera.setUpDirect(new Vector3Dd(0, 0, 1));
        this.camera.setPosition(center.add(new Vector3Dd(0, -0.6 * extent, 0.8 * extent)));
        this.camera.setFocusedPositionMaintainingOrthogonality(center);
        this.camera.setFov(60.0);
        this.camera.setNearPlaneDistance(4.0);
        this.camera.setFarPlaneDistance(4.0 * extent + 1000.0);
        if (this.demo !== null) {
            this.demo.player.setCamera(this.demo.eyes);
        }
    }

    /**
     * Puts the camera at the eyes of the player of the map, where it is (at the start
     * of the first player when the map was just shown)
     */
    private lookAsThePlayer(): void {
        const minimum = this.scene!.getRenderer().getMinimum();
        const maximum = this.scene!.getRenderer().getMaximum();
        const size = maximum.subtract(minimum);
        const extent = size.x() > size.y() ? size.x() : size.y();
        this.camera.setProjectionMode(Camera.PROJECTION_MODE_PERSPECTIVE);
        this.camera.setFov(DoomMapViewer.GAME_FIELD_OF_VIEW);
        this.camera.setNearPlaneDistance(1.0);
        this.camera.setFarPlaneDistance(2.0 * extent + 1000.0);
        if (this.demo !== null) {
            this.demo.player.setCamera(this.camera);
            this.gameController = this.demo.player;
        } else {
            this.gameController = new CameraControllerWalker(this.camera, this.walker!);
        }
    }

    /** The controller of the events of the mode */
    private activeController(): CameraController {
        if (this.gameController !== null) {
            return this.gameController;
        }
        return this.controller;
    }

    /** Runs the tics of the player and of the animations that are due at a time, in seconds */
    tick(currentTime: number): void {
        this.animationTic = DoomMapViewer.ticOf(currentTime);
        if (this.demo !== null) {
            if (!this.demo.paused) {
                this.demo.player.tick(currentTime);
            }
        } else if (this.gameController !== null) {
            this.gameController.tick(currentTime);
        }
    }

    /** Whether the events of the keys and the mouse are ignored: at the eyes of the player of a demo */
    private isWatchingTheDemo(): boolean {
        return this.demo !== null && this.mode === DoomMapViewer.GAME_MODE;
    }

    //= Lifecycle, with the WebGL context of the host ========================

    /**
     * Compiles the shader programs that the frames use, which C++ compiles on
     * their first use: a browser fetches a GLSL source, and a frame that waited
     * for one would be presented halfway through.
     */
    static async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await WebGLImageRenderer.prepare(gl);
        await WebGLLineRenderer.prepare(gl);
        await WebGLDoomMapThingRenderer.prepare(gl);
        await WebGLDoomMapVertexRenderer.prepare(gl);
        await WebGLDoomMapLineRenderer.prepare(gl);
        await WebGLDoomLineSideElevationRenderer.prepare(gl);
        await WebGLDoomSectorFlatsRenderer.prepare(gl);
        await WebGLDoomBspNodeRenderer.prepare(gl);
        await WebGLDoomBspLeafRenderer.prepare(gl);
        await WebGLDoomBspLineSegmentElevationRenderer.prepare(gl);
        await WebGLDoomSectorReachPairRenderer.prepare(gl);
        await WebGLDoomLineBlockGridRenderer.prepare(gl);
        const shadingTypes: readonly number[] = [
            RendererConfiguration.SHADING_TYPE_NOLIGHT,
            RendererConfiguration.SHADING_TYPE_FLAT,
            RendererConfiguration.SHADING_TYPE_GOURAUD,
            RendererConfiguration.SHADING_TYPE_PHONG,
            RendererConfiguration.SHADING_TYPE_COOK_TERRANCE,
        ];
        for (const shadingType of shadingTypes) {
            const quality = new RendererConfiguration();
            quality.setShadingType(shadingType);
            await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(gl, quality, true, false);
            await WebGLRendererConfigurationShaderSelector.selectSurfaceShaderProgram(gl, quality, false, false);
        }
    }

    async display(gl: WebGL2RenderingContext): Promise<void> {
        this.context = gl;
        gl.enable(gl.DEPTH_TEST);
        this.scene!.getRenderer().setAnimationTic(this.animationTic);
        const free = this.mode === DoomMapViewer.FREE_MODE;
        if (this.isInThePlan()) {
            gl.clearColor(0.0, 0.0, 0.0, 1.0);
            gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
            if (this.sectors.drawsTheMap()) {
                await this.sectors.draw(gl, this.camera, this.quality, this.animationTic);
            } else if (this.nodes.drawsTheMap()) {
                await this.nodes.drawMap(gl, this.camera, this.quality, this.animationTic);
            } else if (this.leaves.drawsTheMap()) {
                await this.leaves.drawMap(gl, this.camera, this.quality, this.animationTic);
            } else if (this.segs.drawsTheMap()) {
                await this.segs.drawMap(gl, this.camera, this.quality, this.animationTic);
            } else if (this.reach.drawsTheMap()) {
                await this.reach.drawMap(gl, this.camera, this.quality, this.animationTic);
            } else {
                await this.scene!.drawWithoutSky(gl, this.camera, this.quality);
            }
            await this.vertices.draw(gl, this.camera, free);
            await this.lines.draw(gl, this.camera, free);
            await this.nodes.draw(gl, this.camera);
            await this.leaves.draw(gl, this.camera);
            await this.segs.draw(gl, this.camera, free);
            await this.reach.draw(gl, this.camera);
            await this.reach.drawHud(gl, this.camera.getViewportXSize(), this.camera.getViewportYSize());
            await this.blockGrid.draw(gl, this.camera);
            await this.blockGrid.drawHud(gl, this.camera.getViewportXSize(), this.camera.getViewportYSize());
            await this.segs.drawHud(
                gl,
                this.scene!.getRenderer().getImages(),
                this.animationTic,
                this.camera.getViewportXSize(),
                this.camera.getViewportYSize(),
            );
            if (this.elevation !== null) {
                await this.elevationRenderer.draw(
                    gl,
                    this.elevation,
                    this.scene!.getRenderer().getImages(),
                    this.animationTic,
                    this.camera.getViewportXSize(),
                    this.camera.getViewportYSize(),
                );
            }
            const sector = this.sectors.getSelectedSector();
            if (sector !== null) {
                await this.flatsRenderer.draw(
                    gl,
                    sector,
                    this.scene!.getMap().getSkyBackground(),
                    this.scene!.getMedia(),
                    this.scene!.getRenderer().getImages(),
                    this.animationTic,
                    this.camera.getViewportXSize(),
                    this.camera.getViewportYSize(),
                );
            }
        } else {
            gl.clearColor(0.45, 0.6, 0.85, 1.0);
            gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
            await this.scene!.draw(gl, this.camera, this.quality);
            await this.things.draw(gl, this.camera, free ? this.walker!.getMotion() : null, free);
        }
        this.drawn = true;
    }

    reshape(gl: WebGL2RenderingContext, width: number, height: number): void {
        gl.viewport(0, 0, width, height);
        const resized = this.camera.getViewportXSize() !== width || this.camera.getViewportYSize() !== height;
        this.camera.updateViewportResize(width, height);
        if (resized && this.planFramed && this.isInThePlan() && this.mode === DoomMapViewer.FREE_MODE) {
            this.lookAtTheWholeMap();
        }
    }

    /** Releases the GPU copies and closes the WAD file, when the viewer owns it */
    dispose(gl: WebGL2RenderingContext | null): void {
        if (this.drawn && gl !== null) {
            this.scene!.dispose(gl);
            this.things.dispose(gl);
            this.vertices.dispose(gl);
            this.lines.dispose(gl);
            this.sectors.dispose(gl);
            this.nodes.dispose(gl);
            this.leaves.dispose(gl);
            this.segs.dispose(gl);
            this.reach.dispose(gl);
            this.blockGrid.dispose(gl);
            this.elevationRenderer.release(gl);
            this.flatsRenderer.release(gl);
            this.drawn = false;
        }
        if (this.wad !== null) {
            if (this.ownsWad) {
                this.wad.close();
            }
            this.wad = null;
        }
    }

    //= Events ================================================================

    keyPressed(keyEvent: KeyEvent): void {
        if (this.qualityController.processKeyPressedEvent(keyEvent)) {
            return;
        }
        if (this.demo !== null) {
            this.keyPressedInTheDemo(keyEvent);
            return;
        }
        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_PAGEDOWN:
                this.show((this.current + 1) % this.maps.size());
                break;
            case KeyEvent.KEY_PAGEUP:
                this.show((this.current + this.maps.size() - 1) % this.maps.size());
                break;
            case KeyEvent.KEY_2:
                // Shift-2: the next map, none after the last one
                if ((keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) === 0) {
                    this.activeController().processKeyPressedEvent(keyEvent);
                } else if (this.current + 1 < this.maps.size()) {
                    this.show(this.current + 1);
                }
                break;
            case KeyEvent.KEY_1:
                // Shift-1: the previous map, none before the first one
                if ((keyEvent.getModifierMask() & KeyEvent.MASK_SHIFT) === 0) {
                    this.activeController().processKeyPressedEvent(keyEvent);
                } else if (this.current > 0) {
                    this.show(this.current - 1);
                }
                break;
            case KeyEvent.KEY_HOME:
                if (this.mode === DoomMapViewer.GAME_MODE) {
                    this.startThePlayer();
                    this.lookAsThePlayer();
                } else {
                    this.lookAtTheWholeMap();
                }
                break;
            case KeyEvent.KEY_TAB:
                this.setMode(this.mode === DoomMapViewer.GAME_MODE ? DoomMapViewer.FREE_MODE : DoomMapViewer.GAME_MODE);
                break;
            default:
                this.noteTheMove(this.activeController().processKeyPressedEvent(keyEvent));
                break;
        }
    }

    /** The plan view is not the framed one after its camera moves */
    private noteTheMove(moved: boolean): void {
        if (moved) {
            this.planFramed = false;
        }
    }

    /**
     * The keys while a demo plays: Tab changes the mode, and in the free mode the
     * camera flies and Home puts it over the map again; the maps do not change
     */
    private keyPressedInTheDemo(keyEvent: KeyEvent): void {
        switch (keyEvent.getKeycode()) {
            case KeyEvent.KEY_TAB:
                this.setMode(this.mode === DoomMapViewer.GAME_MODE ? DoomMapViewer.FREE_MODE : DoomMapViewer.GAME_MODE);
                break;
            case KeyEvent.KEY_PAGEDOWN:
            case KeyEvent.KEY_PAGEUP:
                break;
            case KeyEvent.KEY_HOME:
                if (this.mode === DoomMapViewer.FREE_MODE) {
                    this.lookAtTheWholeMap();
                }
                break;
            default:
                if (this.mode === DoomMapViewer.FREE_MODE) {
                    this.activeController().processKeyPressedEvent(keyEvent);
                }
                break;
        }
    }

    keyReleased(keyEvent: KeyEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processKeyReleasedEvent(keyEvent);
    }

    mousePressed(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processMousePressedEvent(mouseEvent);
    }

    mouseReleased(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processMouseReleasedEvent(mouseEvent);
    }

    mouseClicked(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processMouseClickedEvent(mouseEvent);
    }

    mouseMoved(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processMouseMovedEvent(mouseEvent);
    }

    mouseDragged(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.noteTheMove(this.activeController().processMouseDraggedEvent(mouseEvent));
    }

    mouseWheelMoved(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.noteTheMove(this.activeController().processMouseWheelEvent(mouseEvent));
    }
}
