import {
    ArrayList,
    Camera,
    CameraControllerAquynza,
    CameraControllerWalker,
    DoomMapMediaPersistence,
    DoomDemoPlayback,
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
    type DoomDemo,
    type MouseEvent,
    type PersistenceElement,
} from "@vitral/base";
import { WebGLImageRenderer } from "../../../render/webgl/WebGLImageRenderer.js";
import { WebGLLineRenderer } from "../../../render/webgl/WebGLLineRenderer.js";
import { WebGLRendererConfigurationShaderSelector } from "../../../render/webgl/WebGLRendererConfigurationShaderSelector.js";
import { WebGLDoomMapThingRenderer } from "../../../render/webgl/WebGLDoomMapThingRenderer.js";
import { DoomMapScene } from "./DoomMapScene.js";
import { DoomMapThingViewer } from "./DoomMapThingViewer.js";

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
 * (`DoomMapThingViewer`), which flies with the keys and the mouse of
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
 * `selectThings` shows things of the map in its scene (`DoomMapThingViewer`):
 * all of them or one, as blocks of the shape and the color of their category
 * (yellow arrows for the starts of the players, red arrows for the monsters,
 * cyan stars for the destinations of the teleports...), in both modes: over
 * the scene in the free mode, and in it at the eyes of the player.
 * `unselectAllThings` removes them, and showing another map too.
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
    private readonly things: DoomMapThingViewer;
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
        this.things = new DoomMapThingViewer();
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
     * @return whether the WAD has a map with that name
     * @throws IOException when the map cannot be read
     */
    showMapNamed(mapName: string): boolean {
        const index = this.indexOfMap(mapName);
        if (index < 0) {
            return false;
        }
        if (index !== this.current && this.demo === null) {
            this.show(index);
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

    /** True in `GAME_MODE`, where the camera moves with the time, and while a demo plays */
    isAnimated(): boolean {
        return this.mode === DoomMapViewer.GAME_MODE || this.demo !== null;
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
        this.things.setMap(next.getMap(), next.getThings());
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

    /** Puts the camera south of the map and over it, looking at its center */
    private lookAtTheWholeMap(): void {
        this.gameController = null;
        const minimum = this.scene!.getRenderer().getMinimum();
        const maximum = this.scene!.getRenderer().getMaximum();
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

    /** Runs the tics of the player that are due at a time, in seconds */
    tick(currentTime: number): void {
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
        gl.clearColor(0.45, 0.6, 0.85, 1.0);
        gl.clear(gl.COLOR_BUFFER_BIT | gl.DEPTH_BUFFER_BIT);
        await this.scene!.draw(gl, this.camera, this.quality);
        const free = this.mode === DoomMapViewer.FREE_MODE;
        await this.things.draw(gl, this.camera, free ? this.walker!.getMotion() : null, free);
        this.drawn = true;
    }

    reshape(gl: WebGL2RenderingContext, width: number, height: number): void {
        gl.viewport(0, 0, width, height);
        this.camera.updateViewportResize(width, height);
    }

    /** Releases the GPU copies and closes the WAD file, when the viewer owns it */
    dispose(gl: WebGL2RenderingContext | null): void {
        if (this.drawn && gl !== null) {
            this.scene!.dispose(gl);
            this.things.dispose(gl);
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
        switch (keyEvent.keycode) {
            case KeyEvent.KEY_PAGEDOWN:
                this.show((this.current + 1) % this.maps.size());
                break;
            case KeyEvent.KEY_PAGEUP:
                this.show((this.current + this.maps.size() - 1) % this.maps.size());
                break;
            case KeyEvent.KEY_2:
                // Shift-2: the next map, none after the last one
                if ((keyEvent.modifierMask & KeyEvent.MASK_SHIFT) === 0) {
                    this.activeController().processKeyPressedEvent(keyEvent);
                } else if (this.current + 1 < this.maps.size()) {
                    this.show(this.current + 1);
                }
                break;
            case KeyEvent.KEY_1:
                // Shift-1: the previous map, none before the first one
                if ((keyEvent.modifierMask & KeyEvent.MASK_SHIFT) === 0) {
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
                this.activeController().processKeyPressedEvent(keyEvent);
                break;
        }
    }

    /**
     * The keys while a demo plays: Tab changes the mode, and in the free mode the
     * camera flies and Home puts it over the map again; the maps do not change
     */
    private keyPressedInTheDemo(keyEvent: KeyEvent): void {
        switch (keyEvent.keycode) {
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
        this.activeController().processMouseDraggedEvent(mouseEvent);
    }

    mouseWheelMoved(mouseEvent: MouseEvent): void {
        if (this.isWatchingTheDemo()) {
            return;
        }
        this.activeController().processMouseWheelEvent(mouseEvent);
    }
}
