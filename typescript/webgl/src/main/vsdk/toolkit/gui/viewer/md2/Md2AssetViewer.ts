import {
    CameraControllerOrbiter,
    EOFException,
    GuiViewerController,
    IOException,
    ImageProcessing,
    Md2Persistence,
    RGBImageUncompressed,
    Vector3Dd,
    type Image,
    type PersistenceElement,
} from "@vitral/base";
import { WebImagePersistence } from "../../../io/image/WebImagePersistence.js";
import { WebSystem } from "../../WebSystem.js";
import type { AssetViewer, AssetViewerContext, AssetViewerModule } from "../AssetViewer.js";
import { ViewerCameraInteraction } from "../common/ViewerCameraInteraction.js";
import { ViewerRendererConfigurationInteraction } from "../common/ViewerRendererConfigurationInteraction.js";
import { WebGLContextRecovery } from "../common/WebGLContextRecovery.js";
import { MD2_ASSET_VIEWER_DESCRIPTOR } from "./Md2AssetViewerDescriptor.js";
import { Md2ViewerAnimationController } from "./Md2ViewerAnimationController.js";
import { Md2ViewerElementPath } from "./Md2ViewerElementPath.js";
import { Md2ViewerKeyboardInteraction } from "./Md2ViewerKeyboardInteraction.js";
import { Md2ViewerModel } from "./Md2ViewerModel.js";
import { Md2ViewerMouseInteraction } from "./Md2ViewerMouseInteraction.js";
import { Md2ViewerSelectionGeometry } from "./Md2ViewerSelectionGeometry.js";
import { WebGLMd2ViewerRenderer } from "./WebGLMd2ViewerRenderer.js";

/**
The viewer of Quake II MD2 models: it shows the model with its skin, plays
its animations, orbits the camera with the mouse, and has the keyboard
bindings of `java/testsuite/Jogl4Examples/MD2Example`, the program it comes
from (see `Md2ViewerKeyboardInteraction`).

It draws on a WebGL2 `<canvas>` that it creates inside the host element and
that fills it, follows the size of the host, and recovers a lost WebGL
context. The model is read from the primary `PersistenceElement` of the load
context, from its start, with `Md2Persistence`. The skin is the first
companion found among the skin names of the model, when it has them, and
otherwise among `<base>.jpg`, `<base>.png`, `<base>.pcx` and `<base>.tga`;
its gamma is corrected with an exponent of 2, as the Java program does. A
skin that cannot be decoded becomes a test pattern, and a model without a
skin found is drawn without one.

The escape key is left to the host.

As a `GuiViewerController`, it shows the element of the model its host
selects (the paths of `Md2ViewerElementPath`): a triangle or an OpenGL command
is highlighted in red, the HUD describes it and labels its vertices, and the
camera moves to center it, keeping its direction and distance; the orbit then
turns around it. Selecting the whole model, or nothing, removes the highlight
and centers the camera on the model again. A command that arrives while a
file loads is applied when it is loaded.
*/
export class Md2AssetViewer extends GuiViewerController implements AssetViewer {
    private static readonly TEXTURE_GAMMA_CORRECTION = 2.0;
    private static readonly SKIN_EXTENSIONS = ["jpg", "png", "pcx", "tga"];
    private static readonly CAMERA_MOVE_MILLISECONDS = 250;
    private static readonly CAMERA_MOVE_EPSILON = 1.0e-6;
    /** The vertical of MD2 models, which the camera keeps upright while it moves to a selection. */
    private static readonly MODEL_UP = new Vector3Dd(0, 0, 1);

    private readonly model = new Md2ViewerModel();
    private readonly orbiter: CameraControllerOrbiter;
    private readonly cameraController: ViewerCameraInteraction;
    private readonly mouseInteraction: Md2ViewerMouseInteraction;
    private readonly keyboardInteraction: Md2ViewerKeyboardInteraction;
    private readonly renderer = new WebGLMd2ViewerRenderer(this.model);
    private readonly animationController = new Md2ViewerAnimationController();

    private canvas: HTMLCanvasElement | null = null;
    private gl: WebGL2RenderingContext | null = null;
    private resizeObserver: ResizeObserver | null = null;
    private readonly cleanups: (() => void)[] = [];
    private rendering = false;
    private repaintRequested = false;
    private disposed = false;
    private reportStatus: (message: string | null) => void = () => {};
    private loaded = false;
    private request: { elementName: string; type: string } | null = null;
    private cameraMove: number | null = null;

    public constructor() {
        super();
        const orbiter = new CameraControllerOrbiter(this.model.getCamera());
        orbiter.setDeltaMovement(10);
        this.orbiter = orbiter;
        this.cameraController = new ViewerCameraInteraction(orbiter);
        this.mouseInteraction = new Md2ViewerMouseInteraction(this.cameraController);
        this.keyboardInteraction = new Md2ViewerKeyboardInteraction(
            this.model,
            this.cameraController,
            new ViewerRendererConfigurationInteraction(this.model.getQualitySelection()),
        );
    }

    public async attach(host: HTMLElement): Promise<void> {
        const canvas = document.createElement("canvas");
        canvas.tabIndex = 0;
        canvas.setAttribute("aria-label", MD2_ASSET_VIEWER_DESCRIPTOR.name);
        canvas.style.display = "block";
        canvas.style.width = "100%";
        canvas.style.height = "100%";
        canvas.style.outline = "none";
        canvas.style.touchAction = "none";
        host.appendChild(canvas);
        this.canvas = canvas;

        const gl = canvas.getContext("webgl2", { antialias: true, depth: true });
        if (gl === null) {
            throw new Error("The MD2 viewer needs WebGL2");
        }
        this.gl = gl;
        this.cleanups.push(
            WebGLContextRecovery.attach(
                canvas,
                () => this.renderer.init(gl),
                () => this.draw(),
                (error) => this.reportStatus(Md2AssetViewer.messageOf(error, "WebGL context recovery failed")),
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
        this.resizeObserver = new ResizeObserver(() => this.draw());
        this.resizeObserver.observe(canvas);
        this.draw();
    }

    public async load(context: AssetViewerContext): Promise<void> {
        this.reportStatus = (message) => context.reportStatus(message);
        this.animationController.stop();
        this.loaded = false;
        this.request = null;
        this.model.setSelection(null);
        context.reportStatus("Reading " + context.primaryName + " ...");
        const mesh = this.model.getMd2Mesh();
        let read: boolean;
        try {
            read = new Md2Persistence().read(context.primary, null, mesh);
        } catch (e) {
            if (e instanceof EOFException) {
                throw new IOException('MD2 file "' + context.primaryName + '" ends before its data');
            }
            throw e;
        }
        if (!read || mesh.numFrames === 0) {
            throw new IOException('"' + context.primaryName + '" is not a Quake II MD2 model of version 8');
        }
        if (context.signal.aborted || this.disposed) {
            return;
        }
        context.reportStatus("Reading the skin ...");
        const skin = await this.loadSkin(context, mesh.skinNames);
        if (context.signal.aborted || this.disposed) {
            return;
        }
        if (skin instanceof RGBImageUncompressed) {
            ImageProcessing.gammaCorrection(skin, Md2AssetViewer.TEXTURE_GAMMA_CORRECTION);
        }
        if (skin !== null) {
            mesh.skins = [skin];
        }
        mesh.setCurrentAnimationInd(0);
        if (this.gl !== null) {
            this.renderer.dispose(this.gl);
            await this.renderer.init(this.gl);
        }
        context.reportStatus(null);
        this.loaded = true;
        this.applyRequest();
        this.animationController.start(mesh, () => this.draw());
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
        this.stopCameraMove();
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

    /** The candidate names of the skin: the names of the model, then the files named as the model. */
    public static skinCandidates(primaryName: string, skinNames: readonly string[]): string[] {
        const candidates: string[] = [];
        for (const name of skinNames) {
            const fileName = name.substring(name.lastIndexOf("/") + 1);
            const dot = fileName.lastIndexOf(".");
            const base = dot < 0 ? fileName : fileName.substring(0, dot);
            candidates.push(fileName, ...Md2AssetViewer.SKIN_EXTENSIONS.map((e) => base + "." + e));
        }
        const dot = primaryName.lastIndexOf(".");
        const base = dot < 0 ? primaryName : primaryName.substring(0, dot);
        candidates.push(...Md2AssetViewer.SKIN_EXTENSIONS.map((e) => base + "." + e));
        return [...new Set(candidates)];
    }

    private async loadSkin(context: AssetViewerContext, skinNames: readonly string[]): Promise<Image | null> {
        const candidates = Md2AssetViewer.skinCandidates(context.primaryName, skinNames);
        let element: PersistenceElement | null;
        try {
            element = await context.companions.open("skin", candidates);
        } catch (e) {
            console.error("Md2AssetViewer: the skin could not be opened: " + String(e));
            return null;
        }
        if (element === null) {
            return null;
        }
        try {
            const bytes = new Uint8Array(element.length());
            element.seek(0);
            element.readBytes(bytes, 0, bytes.length);
            return await WebImagePersistence.importRGBFromBytes(bytes, Md2AssetViewer.mediaTypeOf(bytes), "skin");
        } catch (e) {
            console.error("Md2AssetViewer: the skin could not be decoded, using a test pattern: " + String(e));
            const pattern = new RGBImageUncompressed();
            pattern.init(64, 64);
            pattern.createTestPattern();
            return pattern;
        } finally {
            element.close();
        }
    }

    /** Shows the element of the last command of the host, once the model is loaded. */
    private applyRequest(): void {
        if (!this.loaded || this.disposed) {
            return;
        }
        const request = this.request;
        if (request === null || Md2ViewerElementPath.isRoot(request.elementName)) {
            this.model.setSelection(null);
            this.moveCameraTo(new Vector3Dd());
            this.draw();
            return;
        }
        const mesh = this.model.getMd2Mesh();
        const selection = Md2ViewerElementPath.parse(request.elementName, request.type, mesh);
        this.model.setSelection(selection);
        const geometry = selection === null ? null : Md2ViewerSelectionGeometry.build(mesh, selection);
        if (geometry !== null) {
            this.moveCameraTo(geometry.center, geometry.normal);
        }
        this.draw();
    }

    /**
    Moves the camera, keeping its distance to the point of interest, until it
    looks at the target, which the orbit then turns around. With a facing
    direction, it also turns around the target until it looks at it from that
    side, against that direction; without one, it keeps its direction. The
    camera is kept upright, with the vertical of the model up; looking along
    it, the camera keeps the side it had.
    */
    private moveCameraTo(target: Vector3Dd, facing: Vector3Dd | null = null): void {
        this.stopCameraMove();
        const camera = this.model.getCamera();
        const fromFocus = this.orbiter.getPointOfInterest();
        const fromPosition = new Vector3Dd(camera.getPosition());
        const distance = fromPosition.distance(fromFocus);
        if (distance < Md2AssetViewer.CAMERA_MOVE_EPSILON) {
            return;
        }
        const fromDirection = fromPosition.subtract(fromFocus).multiply(1 / distance);
        const toDirection = facing ?? fromDirection;
        const angle = Math.acos(Math.max(-1, Math.min(1, fromDirection.dotProduct(toDirection))));
        const shift = target.subtract(fromFocus);
        if (shift.length() < Md2AssetViewer.CAMERA_MOVE_EPSILON && angle < Md2AssetViewer.CAMERA_MOVE_EPSILON) {
            return;
        }
        const turn = Md2AssetViewer.turnAxis(fromDirection, toDirection);
        const start = performance.now();
        const step = (now: number): void => {
            const s = Math.min(1, (now - start) / Md2AssetViewer.CAMERA_MOVE_MILLISECONDS);
            const eased = s * (2 - s);
            const focus = fromFocus.add(shift.multiply(eased));
            const direction = fromDirection
                .multiply(Math.cos(eased * angle))
                .add(turn.multiply(Math.sin(eased * angle)));
            camera.setPosition(focus.add(direction.multiply(distance)));
            camera.setFocusedPositionMaintainingOrthogonality(focus);
            camera.setUpMaintainingOrthogonality(Md2AssetViewer.MODEL_UP);
            this.orbiter.setPointOfInterest(focus);
            this.cameraMove = s < 1 ? requestAnimationFrame(step) : null;
            this.draw();
        };
        this.cameraMove = requestAnimationFrame(step);
    }

    /**
    @return the unit vector perpendicular to `from`, in the plane of `from`
    and `to`, toward `to`; any perpendicular one when they are parallel
    */
    private static turnAxis(from: Vector3Dd, to: Vector3Dd): Vector3Dd {
        const toward = to.subtract(from.multiply(from.dotProduct(to)));
        if (toward.length() > Md2AssetViewer.CAMERA_MOVE_EPSILON) {
            return toward.normalized();
        }
        const axis = Math.abs(from.x()) < 0.9 ? new Vector3Dd(1, 0, 0) : new Vector3Dd(0, 1, 0);
        return from.crossProduct(axis).normalized();
    }

    private stopCameraMove(): void {
        if (this.cameraMove !== null) {
            cancelAnimationFrame(this.cameraMove);
            this.cameraMove = null;
        }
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
        const vitralEvent = WebSystem.web2vsdkKeyEvent(event);
        if (vitralEvent.keycode === "KEY_ESC") {
            return;
        }
        if (this.keyboardInteraction.processKeyPressedEvent(vitralEvent)) {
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
            this.reportStatus(Md2AssetViewer.messageOf(error, "The MD2 viewer could not draw")),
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

    /** The media type of an image, from its first bytes; "" when not recognized. */
    public static mediaTypeOf(bytes: Uint8Array): string {
        const starts = (...signature: number[]): boolean => signature.every((b, i) => bytes[i] === b);
        if (starts(0xff, 0xd8, 0xff)) {
            return "image/jpeg";
        }
        if (starts(0x89, 0x50, 0x4e, 0x47)) {
            return "image/png";
        }
        if (starts(0x47, 0x49, 0x46, 0x38)) {
            return "image/gif";
        }
        if (starts(0x42, 0x4d)) {
            return "image/bmp";
        }
        if (starts(0x44, 0x44, 0x53, 0x20)) {
            return "image/vnd-ms.dds";
        }
        return "";
    }

    private static messageOf(error: unknown, fallback: string): string {
        return error instanceof Error ? error.message : fallback;
    }
}

/** The module that `AssetViewerRegistry.load("md2")` gives. */
export const MD2_ASSET_VIEWER_MODULE: AssetViewerModule = {
    descriptor: MD2_ASSET_VIEWER_DESCRIPTOR,
    create: () => new Md2AssetViewer(),
};
