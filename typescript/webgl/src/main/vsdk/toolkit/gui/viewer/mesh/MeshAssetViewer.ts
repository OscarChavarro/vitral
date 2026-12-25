import {
    CameraControllerOrbiter,
    EOFException,
    GuiViewerController,
    IOException,
    JavaMath,
    MonitoredPersistenceElement,
    RGBImageUncompressed,
    Reader3ds,
    SimpleScene,
    Vector3Dd,
    type ColorRgb,
    type Image,
    type LabelImageProvider,
    type PersistenceElement,
} from "@vitral/base";
import { WebImagePersistence } from "../../../io/image/WebImagePersistence.js";
import { WebSystem } from "../../WebSystem.js";
import type { AssetViewer, AssetViewerContext, AssetViewerModule } from "../AssetViewer.js";
import { ImageMediaType } from "../common/ImageMediaType.js";
import { ViewerCameraInteraction } from "../common/ViewerCameraInteraction.js";
import { ViewerCameraMove } from "../common/ViewerCameraMove.js";
import { ViewerRendererConfigurationInteraction } from "../common/ViewerRendererConfigurationInteraction.js";
import { WebGLContextRecovery } from "../common/WebGLContextRecovery.js";
import { MESH_ASSET_VIEWER_DESCRIPTOR } from "./MeshAssetViewerDescriptor.js";
import { MeshViewerAnimationController } from "./MeshViewerAnimationController.js";
import { MeshViewerChunkIndex } from "./MeshViewerChunkIndex.js";
import { MeshViewerElementPath } from "./MeshViewerElementPath.js";
import { MeshViewerKeyboardInteraction } from "./MeshViewerKeyboardInteraction.js";
import { MeshViewerModel } from "./MeshViewerModel.js";
import { MeshViewerMouseInteraction } from "./MeshViewerMouseInteraction.js";
import { MeshViewerSelectionGeometry } from "./MeshViewerSelectionGeometry.js";
import { WebGLMeshViewerRenderer } from "./WebGLMeshViewerRenderer.js";

/**
The viewer of 3D Studio meshes, from `java/testsuite/Jogl4Examples/MeshExample`
(and its TypeScript port in the testsuite): it shows the bodies of the scene
lit by two point lights, on the blue background of the example, orbits the
camera around the scene with the mouse, and has the keyboard bindings of the
example (see `MeshViewerKeyboardInteraction`): the renderer configuration
keys switch surfaces, wires and points, and `r`/`R` drive the ray gizmo.

It draws on a WebGL2 `<canvas>` that it creates inside the host element and
that fills it, follows the size of the host, and recovers a lost WebGL
context. The scene is read from the primary `PersistenceElement` of the load
context, from its start, with `Reader3ds`, which reads that element and
nothing else. The texture maps the materials name are companions of the
file: a first reading lists them, the host opens them, and a second reading
gives them to the meshes. A texture that cannot be decoded becomes a test
pattern, and one that is not found is left out.

The escape key is left to the host.

As a `GuiViewerController`, it shows the element of the file its host
selects (the paths of `MeshViewerElementPath`): the last reading goes through
a `MonitoredPersistenceElement`, whose labels `MeshViewerChunkIndex` keeps, so
the viewer knows which object or material each chunk of the editor is, by its
name, and where each face of the file went in its mesh. The selected
triangles are drawn in red (with a cross at a selected vertex), the surfaces
at 80% opacity so the hidden parts show through, and the camera moves to the
center of the selection; for one face or one vertex it also turns to face it.
Selecting nothing moves it back to the center of the scene. A command that
arrives while a file loads is applied when it is loaded.
*/
export class MeshAssetViewer extends GuiViewerController implements AssetViewer {
    /** The vertical of 3DS scenes, which the camera keeps upright while it moves to a selection. */
    private static readonly MODEL_UP = new Vector3Dd(0, 0, 1);

    private readonly model = new MeshViewerModel();
    private readonly orbiter: CameraControllerOrbiter;
    private readonly cameraMove: ViewerCameraMove;
    private readonly mouseInteraction: MeshViewerMouseInteraction;
    private readonly keyboardInteraction: MeshViewerKeyboardInteraction;
    private readonly labelImageProvider: LabelImageProvider = {
        createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
            WebSystem.calculateLabelImage(text, color, fontSize),
    };
    private readonly renderer = new WebGLMeshViewerRenderer(this.model, this.labelImageProvider);
    private readonly animationController = new MeshViewerAnimationController();

    private canvas: HTMLCanvasElement | null = null;
    private gl: WebGL2RenderingContext | null = null;
    private resizeObserver: ResizeObserver | null = null;
    private readonly cleanups: (() => void)[] = [];
    private rendering = false;
    private repaintRequested = false;
    private disposed = false;
    private reportStatus: (message: string | null) => void = () => {};
    private chunkIndex: MeshViewerChunkIndex | null = null;
    private sceneCenter = new Vector3Dd();
    private request: { elementName: string; type: string } | null = null;

    public constructor() {
        super();
        this.orbiter = new CameraControllerOrbiter(this.model.getCamera());
        const cameraController = new ViewerCameraInteraction(this.orbiter);
        this.cameraMove = new ViewerCameraMove(this.model.getCamera(), this.orbiter, MeshAssetViewer.MODEL_UP, () =>
            this.draw(),
        );
        this.mouseInteraction = new MeshViewerMouseInteraction(cameraController);
        this.keyboardInteraction = new MeshViewerKeyboardInteraction(
            this.model,
            cameraController,
            new ViewerRendererConfigurationInteraction(this.model.getQualitySelection()),
        );
    }

    public async attach(host: HTMLElement): Promise<void> {
        const canvas = document.createElement("canvas");
        canvas.tabIndex = 0;
        canvas.setAttribute("aria-label", MESH_ASSET_VIEWER_DESCRIPTOR.name);
        canvas.style.display = "block";
        canvas.style.width = "100%";
        canvas.style.height = "100%";
        canvas.style.outline = "none";
        canvas.style.touchAction = "none";
        host.appendChild(canvas);
        this.canvas = canvas;

        const gl = canvas.getContext("webgl2", { antialias: true, depth: true });
        if (gl === null) {
            throw new Error("The mesh viewer needs WebGL2");
        }
        this.gl = gl;
        this.cleanups.push(
            WebGLContextRecovery.attach(
                canvas,
                () => this.renderer.init(gl),
                () => this.draw(),
                (error) => this.reportStatus(MeshAssetViewer.messageOf(error, "WebGL context recovery failed")),
            ),
        );
        this.listen(canvas, "pointerdown", (e) => this.onPointerDown(e as PointerEvent));
        this.listen(canvas, "pointermove", (e) => this.onPointerMove(e as PointerEvent));
        this.listen(canvas, "pointerup", (e) => this.onPointerUp(e as PointerEvent));
        this.listen(canvas, "pointerleave", (e) => this.onPointerUp(e as PointerEvent));
        this.listen(canvas, "wheel", (e) => this.onWheel(e as WheelEvent), { passive: false });
        this.listen(canvas, "keydown", (e) => this.onKeyDown(e as KeyboardEvent));
        this.listen(canvas, "keyup", (e) => this.onKeyUp(e as KeyboardEvent));
        await this.renderer.init(gl);
        const ratio = window.devicePixelRatio || 1;
        this.renderer
            .getViewportSet()
            .getElementScaler()
            .setScreenResolution(
                JavaMath.round(window.screen.width * ratio),
                JavaMath.round(window.screen.height * ratio),
            );
        this.resizeObserver = new ResizeObserver(() => this.draw());
        this.resizeObserver.observe(canvas);
        this.draw();
    }

    public async load(context: AssetViewerContext): Promise<void> {
        this.reportStatus = (message) => context.reportStatus(message);
        this.animationController.stop();
        this.cameraMove.stop();
        this.chunkIndex = null;
        this.model.setSelectionGeometry(null);
        context.reportStatus("Reading " + context.primaryName + " ...");
        const textureNames = new Set<string>();
        let index = new MeshViewerChunkIndex();
        let scene = this.readScene(context, index, (filename) => {
            textureNames.add(filename);
            return null;
        });
        if (textureNames.size > 0) {
            context.reportStatus("Reading the textures ...");
            const textures = await this.loadTextures(context, textureNames);
            if (context.signal.aborted || this.disposed) {
                return;
            }
            if (textures.size > 0) {
                index = new MeshViewerChunkIndex();
                scene = this.readScene(context, index, (filename) => textures.get(filename) ?? null);
            }
        }
        if (context.signal.aborted || this.disposed) {
            return;
        }
        if (scene.getSimpleBodies().isEmpty()) {
            throw new IOException('"' + context.primaryName + '" has no triangle meshes');
        }
        this.model.setScene(scene);
        const center = this.model.configureInitialViewAndLightToScene();
        this.sceneCenter = center ?? new Vector3Dd();
        this.orbiter.setPointOfInterest(this.sceneCenter);
        this.chunkIndex = index;
        context.reportStatus(null);
        this.applyRequest();
        this.animationController.start(this.model, () => this.draw());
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

    public dispose(): void {
        this.disposed = true;
        this.cameraMove.stop();
        this.animationController.stop();
        this.resizeObserver?.disconnect();
        this.resizeObserver = null;
        this.cleanups.splice(0).forEach((cleanup) => cleanup());
        if (this.gl !== null) {
            this.renderer.dispose(this.gl);
            this.gl = null;
        }
        this.canvas?.remove();
        this.canvas = null;
    }

    /** Reads the scene, giving the labels of the reading to the index. */
    private readScene(
        context: AssetViewerContext,
        index: MeshViewerChunkIndex,
        textures: (filename: string) => Image | null,
    ): SimpleScene {
        const scene = new SimpleScene();
        try {
            Reader3ds.read(
                new MonitoredPersistenceElement(context.primary, index.getSink()),
                context.primaryName,
                textures,
                scene,
            );
        } catch (e) {
            if (e instanceof EOFException) {
                throw new IOException('3DS file "' + context.primaryName + '" ends before its data');
            }
            throw e;
        }
        return scene;
    }

    /**
    The images of the texture maps, by the name the materials give them.
    3DS files name them in upper case, as DOS did: each is looked for in
    lower case, then as named.
    */
    private async loadTextures(context: AssetViewerContext, names: Set<string>): Promise<Map<string, Image>> {
        const textures = new Map<string, Image>();
        for (const name of names) {
            const fileName = name.substring(Math.max(name.lastIndexOf("/"), name.lastIndexOf("\\")) + 1);
            let element: PersistenceElement | null;
            try {
                element = await context.companions.open("texture", [...new Set([fileName.toLowerCase(), fileName])]);
            } catch (e) {
                console.error('MeshAssetViewer: the texture "' + name + '" could not be opened: ' + String(e));
                continue;
            }
            if (element !== null) {
                textures.set(name, await MeshAssetViewer.decodeImage(element, name));
            }
        }
        return textures;
    }

    private static async decodeImage(element: PersistenceElement, name: string): Promise<Image> {
        try {
            const bytes = new Uint8Array(element.length());
            element.seek(0);
            element.readBytes(bytes, 0, bytes.length);
            return await WebImagePersistence.importRGBFromBytes(bytes, ImageMediaType.of(bytes), name);
        } catch (e) {
            console.error(
                'MeshAssetViewer: the texture "' + name + '" could not be decoded, using a test pattern: ' + String(e),
            );
            const pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        } finally {
            element.close();
        }
    }

    /** Shows the element of the last command of the host, once the scene is loaded. */
    private applyRequest(): void {
        const index = this.chunkIndex;
        if (index === null || this.disposed) {
            return;
        }
        const scene = this.model.getScene();
        const selection =
            this.request === null ? null : MeshViewerElementPath.parse(this.request.elementName, index, scene);
        const geometry = selection === null ? null : MeshViewerSelectionGeometry.build(scene, selection);
        this.model.setSelectionGeometry(geometry);
        if (geometry === null) {
            this.cameraMove.moveTo(this.sceneCenter);
        } else {
            this.cameraMove.moveTo(geometry.getCenter(), selection!.faced ? geometry.getNormal() : null);
        }
        this.draw();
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

    private onPointerDown(event: PointerEvent): void {
        const canvas = this.canvas!;
        canvas.focus({ preventScroll: true });
        canvas.setPointerCapture(event.pointerId);
        if (this.mouseInteraction.processPointerDownEvent(event, canvas)) {
            this.draw();
        }
    }

    private onPointerMove(event: PointerEvent): void {
        if (this.mouseInteraction.processPointerMoveEvent(event, this.canvas!)) {
            this.draw();
        }
    }

    private onPointerUp(event: PointerEvent): void {
        if (this.mouseInteraction.processPointerUpEvent()) {
            this.draw();
        }
        if (this.canvas!.hasPointerCapture(event.pointerId)) {
            this.canvas!.releasePointerCapture(event.pointerId);
        }
    }

    private onWheel(event: WheelEvent): void {
        event.preventDefault();
        if (this.mouseInteraction.processMouseWheelEvent(event, this.canvas!)) {
            this.draw();
        }
    }

    private onKeyDown(event: KeyboardEvent): void {
        const webEvent = WebSystem.web2vsdkKeyEvent(event);
        if (webEvent.keycode === "KEY_ESC") {
            return;
        }
        if (this.keyboardInteraction.processKeyPressedEvent(webEvent, WebSystem.toVitralKeyEvent(event))) {
            event.preventDefault();
            this.draw();
        }
    }

    private onKeyUp(event: KeyboardEvent): void {
        if (this.keyboardInteraction.processKeyReleasedEvent(WebSystem.web2vsdkKeyEvent(event))) {
            this.draw();
        }
    }

    private draw(): void {
        this.repaintRequested = true;
        if (this.rendering) {
            return;
        }
        void this.renderLoop().catch((error: unknown) =>
            this.reportStatus(MeshAssetViewer.messageOf(error, "The mesh viewer could not draw")),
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
    }

    private async drawFrame(): Promise<void> {
        const gl = this.gl;
        const canvas = this.canvas;
        if (gl === null || canvas === null || gl.isContextLost()) {
            return;
        }
        const width = Math.max(1, Math.floor(canvas.clientWidth * window.devicePixelRatio));
        const height = Math.max(1, Math.floor(canvas.clientHeight * window.devicePixelRatio));
        if (canvas.width !== width || canvas.height !== height) {
            canvas.width = width;
            canvas.height = height;
        }
        this.renderer.reshape(gl, width, height);
        await this.renderer.display(gl);
    }

    private static messageOf(error: unknown, fallback: string): string {
        return error instanceof Error ? error.message : fallback;
    }
}

/** The module that `AssetViewerRegistry.load("mesh")` gives. */
export const MESH_ASSET_VIEWER_MODULE: AssetViewerModule = {
    descriptor: MESH_ASSET_VIEWER_DESCRIPTOR,
    create: () => new MeshAssetViewer(),
};
