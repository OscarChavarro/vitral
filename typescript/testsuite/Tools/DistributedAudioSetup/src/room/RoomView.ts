import {
    Camera,
    CameraControllerOrbiter,
    CameraRaySampler,
    MediaPlayerBar,
    MediaPlayerBarController,
    PcmSoundPlayer,
    Vector3Dd,
    type CameraController,
    type ColorRgb,
    type LabelImageProvider,
    type PcmSound,
    type Ray,
} from "@vitral/base";
import { WebAudioPcmSoundOutput, WebGLMediaPlayerBarRenderer, WebSystem } from "@vitral/webgl";
import { ViewerCameraInteraction } from "@vitral/webgl/viewers/common/ViewerCameraInteraction";
import { WebGLContextRecovery } from "@vitral/webgl/viewers/common/WebGLContextRecovery";
import { Device } from "./Device";
import { DeviceGizmos, type GizmoKind } from "./DeviceGizmos";
import type { DeviceModels } from "./DeviceModels";
import { MicrophoneSet } from "./MicrophoneSet";
import { Room } from "./Room";
import { LocalRoomEdits, type PlacedKind, type RoomEdits } from "./RoomEdits";
import { WebGLRoomRenderer, type RoomFeedback, type WorldName } from "./WebGLRoomRenderer";
import type { WorldLayer } from "./WorldLayer";
import type { SoundEntry } from "../sounds/SoundEntry";

/** What a click in the room does: choose a device, choose it and show its gizmo, or put a new one */
export type RoomTool = "select" | GizmoKind | PlacedKind;

/** Who is told of what the user does in the view */
export interface RoomViewListener {
    /** Something was put, removed or selected, or other world is shown */
    roomChanged(): void;
    /** The user chose a device, or none */
    deviceChosen(device: Device | null): void;
    reportError(message: string): void;
}

/** A world with its own camera, selection and way to make its edits */
class WorldStage {
    public readonly camera: Camera;
    public readonly cameraInteraction: ViewerCameraInteraction;
    public readonly gizmos: DeviceGizmos;

    private constructor(
        public readonly room: Room,
        public readonly edits: RoomEdits,
        controller: CameraController,
    ) {
        this.camera = controller.getCamera();
        this.gizmos = new DeviceGizmos(this.camera, (target, before) =>
            this.edits.place(target as Device | MicrophoneSet, before),
        );
        this.cameraInteraction = new ViewerCameraInteraction(controller);
    }

    /** A stage whose camera is the one of its layer */
    public static withLayer(room: Room, layer: WorldLayer): WorldStage {
        return new WorldStage(room, layer.connectRoom(room), layer.getCameraController());
    }

    /** A stage whose camera orbits around a point */
    public static withOrbit(room: Room, eye: Vector3Dd, center: Vector3Dd): WorldStage {
        const camera = new Camera();
        camera.setPosition(eye);
        camera.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        camera.setFocusedPositionMaintainingOrthogonality(center);
        camera.setNearPlaneDistance(0.05);
        camera.setFarPlaneDistance(100.0);
        const orbiter = new CameraControllerOrbiter(camera);
        orbiter.setPointOfInterest(center);
        return new WorldStage(room, new LocalRoomEdits(room), orbiter);
    }
}

/**
The view of the real and the virtual worlds in a WebGL canvas, one at a time (`showWorld`), with the bar of a player in
its bottom (`MediaPlayerBar`), which is the same for both.

The bar takes first the events of the mouse, and then the gizmo of the selected device, when the tool has one
(`setTool`). The other ones move the camera, which orbits around the center of the room as `CameraControllerOrbiter`
does, but a click, with the pointer still, chooses the device under it; or puts a device on the floor, with the tools
that do it. The key Delete removes what is selected. The edits are made by the `RoomEdits` of the world.

The virtual world has a layer under its devices, the building, with its own camera. While the layer is active, the
pointer is for its tools and not for the devices.

The host asks for the device that takes sounds under a point while it drags a sound over the view (`setDropTargetAt`).
*/
export class RoomView {
    /** Pixels of the page that the pointer may move in a click */
    private static readonly CLICK_DISTANCE = 4;
    /** Half the side of the floor of the virtual world, in meters */
    private static readonly VIRTUAL_HALF_SIDE = 30.0;

    private readonly stages: Readonly<Record<WorldName, WorldStage>>;
    private world: WorldName = "real";
    private readonly renderer: WebGLRoomRenderer;
    private readonly playerBar = new MediaPlayerBarController(new MediaPlayerBar());
    private readonly playerBarRenderer: WebGLMediaPlayerBarRenderer;
    private readonly cleanups: (() => void)[] = [];

    private canvas: HTMLCanvasElement | null = null;
    private gl: WebGL2RenderingContext | null = null;
    private placedKind: PlacedKind | null = null;
    private tool: RoomTool = "select";
    private placingPoint: Vector3Dd | null = null;
    private dropTarget: Device | null = null;
    /** Where the pointer was pressed, while it may be a click */
    private pressed: { x: number; y: number } | null = null;
    /** The layer took the press, and has the pointer until it is released */
    private isLayerDragged = false;
    private rendering = false;
    private repaintRequested = false;
    private animationFrame: number | null = null;

    public constructor(
        models: DeviceModels,
        private readonly listener: RoomViewListener,
        private readonly layer: WorldLayer,
    ) {
        const provider: LabelImageProvider = {
            createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
                WebSystem.calculateLabelImage(text, color, fontSize),
        };
        this.stages = {
            real: WorldStage.withOrbit(new Room(models), new Vector3Dd(0.0, -3.4, 1.6), new Vector3Dd(0.0, 0.0, 0.2)),
            virtual: WorldStage.withLayer(new Room(models, RoomView.VIRTUAL_HALF_SIDE), layer),
        };
        this.renderer = new WebGLRoomRenderer(provider);
        this.playerBarRenderer = new WebGLMediaPlayerBarRenderer(provider);
    }

    /** The world that is shown */
    public getRoom(): Room {
        return this.getStage().room;
    }

    public showWorld(newWorld: WorldName): void {
        this.world = newWorld;
        this.dropTarget = null;
        this.placingPoint = null;
        this.pressed = null;
        this.listener.roomChanged();
        this.draw();
    }

    public async attach(canvas: HTMLCanvasElement): Promise<void> {
        // A frame may wait for the shaders of something that is drawn for the first time: without the buffer preserved,
        // the browser would erase what the frame has drawn before
        const gl = canvas.getContext("webgl2", {
            antialias: true,
            depth: true,
            stencil: true,
            preserveDrawingBuffer: true,
        });
        if (gl === null) {
            throw new Error("The room needs WebGL2");
        }
        this.canvas = canvas;
        this.gl = gl;
        this.cleanups.push(
            WebGLContextRecovery.attach(
                canvas,
                () => this.prepare(gl),
                () => this.draw(),
                (error) => this.listener.reportError(RoomView.messageOf(error)),
            ),
        );
        this.listen(canvas, "pointerdown", (event) => this.onPointerDown(event as PointerEvent));
        this.listen(canvas, "pointermove", (event) => this.onPointerMove(event as PointerEvent));
        this.listen(canvas, "pointerup", (event) => this.onPointerUp(event as PointerEvent));
        this.listen(canvas, "pointercancel", () => this.onPointerCancel());
        this.listen(canvas, "pointerleave", () => this.onPointerLeave());
        this.listen(canvas, "contextmenu", (event) => event.preventDefault());
        this.listen(canvas, "wheel", (event) => this.onWheel(event as WheelEvent), { passive: false });
        this.listen(canvas, "keydown", (event) => this.onKeyDown(event as KeyboardEvent));
        this.listen(canvas, "keyup", (event) => this.onKeyUp(event as KeyboardEvent));
        const resizeObserver = new ResizeObserver(() => this.draw());
        this.cleanups.push(() => resizeObserver.disconnect());
        await this.prepare(gl);
        if (this.gl !== null) {
            resizeObserver.observe(canvas);
        }
    }

    public dispose(): void {
        this.cleanups.splice(0).forEach((cleanup) => cleanup());
        if (this.animationFrame !== null) {
            cancelAnimationFrame(this.animationFrame);
            this.animationFrame = null;
        }
        this.playerBar.showPlayer(null, "");
        if (this.gl !== null && !this.gl.isContextLost()) {
            this.renderer.dispose(this.gl);
            this.playerBarRenderer.release(this.gl);
        }
        this.gl = null;
        this.canvas = null;
    }

    /** Takes the models that arrived, for the devices that are already in the room too */
    public modelsChanged(): void {
        this.stages.real.room.refreshModels();
        this.stages.virtual.room.refreshModels();
        this.draw();
    }

    /** Shows in the bar a sound, stopped at its start; the one before is no longer heard. Null takes the bar away. */
    public showSound(sound: PcmSound | null, title: string): void {
        this.playerBar.showPlayer(
            sound === null ? null : new PcmSoundPlayer(sound, new WebAudioPcmSoundOutput(sound)),
            title,
        );
        this.draw();
    }

    /** Changes the text of the bar, and nothing in what is heard */
    public setSoundTitle(title: string): void {
        this.playerBar.getBar().setTitle(title);
        this.draw();
    }

    public setTool(newTool: RoomTool): void {
        this.tool = newTool;
        const gizmoKind = newTool === "translate" || newTool === "rotate" ? newTool : null;
        this.placedKind = newTool === "select" || newTool === gizmoKind ? null : (newTool as PlacedKind);
        this.stages.real.gizmos.setKind(gizmoKind);
        this.stages.virtual.gizmos.setKind(gizmoKind);
        this.placingPoint = null;
        this.draw();
    }

    /**
    Marks the device under the pointer as the one that would take a sound.
    @param event the pointer, or null to mark none
    @returns the device, or null when there it is none that takes sounds
    */
    public setDropTargetAt(event: MouseEvent | null): Device | null {
        const picked = event === null ? null : this.getRoom().pick(this.rayAt(event));
        const target = picked instanceof Device && picked.takesSound() ? picked : null;
        if (target !== this.dropTarget) {
            this.dropTarget = target;
            this.draw();
        }
        return target;
    }

    public select(target: Device | MicrophoneSet | null): void {
        this.getRoom().select(target);
        this.selectionChanged();
    }

    public removeSelected(): void {
        const selected = this.getRoom().getSelected();
        if (selected !== null) {
            this.getStage().edits.remove(selected);
            this.selectionChanged();
        }
    }

    /** Gives a sound to a device that takes them */
    public setSoundOf(device: Device, sound: SoundEntry): void {
        this.getStage().edits.setSound(device, sound);
        this.draw();
    }

    /** Tells that the devices, the sets or the selection of the room that is shown are not the ones of before */
    public selectionChanged(): void {
        this.placeGizmo();
        this.listener.roomChanged();
        this.draw();
    }

    /** Asks for a frame; while a sound is heard, the frames go on */
    public draw(): void {
        this.repaintRequested = true;
        if (!this.rendering) {
            void this.renderLoop().catch((error: unknown) => this.listener.reportError(RoomView.messageOf(error)));
        }
    }

    private async prepare(gl: WebGL2RenderingContext): Promise<void> {
        await Promise.all([this.renderer.prepare(gl), this.layer.prepare(gl), WebGLMediaPlayerBarRenderer.prepare(gl)]);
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

    /** The layer of the world that is shown, while its tools are in use */
    private getActiveLayer(): WorldLayer | null {
        return this.world === "virtual" && this.layer.isActive() ? this.layer : null;
    }

    private onPointerCancel(): void {
        this.pressed = null;
        this.getStage().gizmos.endDrag();
        if (this.isLayerDragged) {
            this.isLayerDragged = false;
            this.layer.cancelPointer();
        }
    }

    private onPointerLeave(): void {
        this.setPlacingPoint(null);
        this.getActiveLayer()?.leavePointer();
    }

    private onPointerDown(event: PointerEvent): void {
        const canvas = this.canvas!;
        canvas.focus({ preventScroll: true });
        canvas.setPointerCapture(event.pointerId);
        this.pressed = null;
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        const isForTheBar = this.playerBar.processMousePressedEvent(surfaceEvent);
        const layer = this.getActiveLayer();
        this.isLayerDragged =
            !isForTheBar && event.button === 0 && layer !== null && layer.pressPointer(event, this.rayAt(event));
        if (this.isLayerDragged) {
            return;
        }
        if (
            !isForTheBar &&
            !(event.button === 0 && layer === null && this.getStage().gizmos.processMousePressedEvent(surfaceEvent))
        ) {
            this.pressed = event.button === 0 ? { x: event.clientX, y: event.clientY } : null;
            this.getStage().cameraInteraction.processPointerDown(event, canvas);
        }
        this.draw();
    }

    private onPointerMove(event: PointerEvent): void {
        const canvas = this.canvas!;
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        if (this.isLayerDragged) {
            this.layer.dragPointer(event, this.rayAt(event));
            return;
        }
        const layer = this.getActiveLayer();
        if (event.buttons === 0) {
            const isOverTheBar = this.playerBar.processMouseMovedEvent(surfaceEvent);
            if (layer !== null && !isOverTheBar) {
                canvas.style.cursor = "";
                layer.movePointer(event, this.rayAt(event));
                return;
            }
            layer?.leavePointer();
            this.setPlacingPoint(
                this.placedKind === null || isOverTheBar ? null : this.getRoom().floorPointOf(this.rayAt(event)),
            );
            const isOverTheGizmo = !isOverTheBar && this.getStage().gizmos.processMouseMovedEvent(surfaceEvent);
            canvas.style.cursor = this.cursorOf(isOverTheBar, isOverTheGizmo);
            this.draw();
            return;
        }
        if (
            this.playerBar.processMouseDraggedEvent(surfaceEvent) ||
            (layer === null && this.getStage().gizmos.processMouseDraggedEvent(surfaceEvent))
        ) {
            this.draw();
            return;
        }
        if (this.pressed !== null) {
            const distance = Math.hypot(event.clientX - this.pressed.x, event.clientY - this.pressed.y);
            if (distance <= RoomView.CLICK_DISTANCE) {
                return;
            }
            this.pressed = null;
            this.setPlacingPoint(null);
        }
        if (this.getStage().cameraInteraction.processPointerMove(event, canvas)) {
            this.draw();
        }
    }

    private onPointerUp(event: PointerEvent): void {
        const canvas = this.canvas!;
        if (canvas.hasPointerCapture(event.pointerId)) {
            canvas.releasePointerCapture(event.pointerId);
        }
        const isClick = this.pressed !== null;
        this.pressed = null;
        if (this.isLayerDragged) {
            this.isLayerDragged = false;
            this.layer.releasePointer(event, this.rayAt(event));
            return;
        }
        const layer = this.getActiveLayer();
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        if (
            !this.playerBar.processMouseReleasedEvent(surfaceEvent) &&
            !(layer === null && this.getStage().gizmos.processMouseReleasedEvent(surfaceEvent))
        ) {
            this.getStage().cameraInteraction.processPointerUp();
            if (isClick && layer !== null) {
                layer.clickPointer(event, this.rayAt(event));
            } else if (isClick) {
                this.click(event);
            }
        }
        this.draw();
    }

    private click(event: PointerEvent): void {
        const ray = this.rayAt(event);
        if (this.placedKind === null) {
            const picked = this.getRoom().pick(ray);
            this.select(picked);
            this.listener.deviceChosen(picked instanceof Device ? picked : null);
            return;
        }
        const point = this.getRoom().floorPointOf(ray);
        if (point !== null) {
            this.getStage().edits.add(this.placedKind, point);
            this.selectionChanged();
        }
    }

    private onWheel(event: WheelEvent): void {
        event.preventDefault();
        if (this.getStage().cameraInteraction.processWheel(event, this.canvas!)) {
            this.draw();
        }
    }

    private onKeyDown(event: KeyboardEvent): void {
        const isOfTheVirtualWorld = this.world === "virtual";
        if (isOfTheVirtualWorld && !this.isTyping(event) && this.layer.processKey(event)) {
            event.preventDefault();
            event.stopPropagation();
        } else if (event.key === "Delete" && !isOfTheVirtualWorld) {
            this.removeSelected();
            event.preventDefault();
        } else if (this.getStage().gizmos.processKeyPressedEvent(WebSystem.toVitralKeyEvent(event))) {
            // Escape while a number is typed forgets it, and the tool does not change
            event.preventDefault();
            event.stopPropagation();
            this.draw();
        } else if (event.key !== "Escape" && !event.ctrlKey && !event.metaKey) {
            if (this.getStage().cameraInteraction.processKeyPressed(WebSystem.web2vsdkKeyEvent(event))) {
                event.preventDefault();
                this.draw();
            }
        }
    }

    private onKeyUp(event: KeyboardEvent): void {
        if (this.getStage().cameraInteraction.processKeyReleased(WebSystem.web2vsdkKeyEvent(event))) {
            this.draw();
        }
    }

    /** The numbers of a gizmo are typed in the view, and some are keys of the layer */
    private isTyping(event: KeyboardEvent): boolean {
        return this.getStage().gizmos.isVisible() && /^[0-9.,+-]$|^Escape$/.test(event.key);
    }

    private getStage(): WorldStage {
        return this.stages[this.world];
    }

    private placeGizmo(): void {
        const { room, gizmos } = this.getStage();
        const selected = room.getSelected();
        const hasPlace = !(selected instanceof MicrophoneSet) || selected.canBePlaced();
        gizmos.setTarget(hasPlace ? selected : null);
    }

    private placingCircle(): RoomFeedback["placing"] {
        const kind = this.placedKind;
        if (kind === null || this.placingPoint === null) {
            return null;
        }
        const radius = kind === "head" ? MicrophoneSet.HEAD_RADIUS : Device.radiusOf(kind);
        return { radius, point: this.placingPoint, heading: this.getStage().edits.getHeading() };
    }

    private cursorOf(isOverTheBar: boolean, isOverTheGizmo: boolean): string {
        if (isOverTheBar) {
            return "pointer";
        }
        if (isOverTheGizmo) {
            return this.tool === "rotate" ? "grab" : "move";
        }
        return this.placedKind === null ? "" : "crosshair";
    }

    private setPlacingPoint(point: Vector3Dd | null): void {
        if (point !== this.placingPoint) {
            this.placingPoint = point;
            this.draw();
        }
    }

    private rayAt(event: MouseEvent): Ray {
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, this.canvas!);
        const sampler = new CameraRaySampler(this.getStage().camera);
        return sampler.generateRayThroughPosition(surfaceEvent.getX() + 0.5, surfaceEvent.getY() + 0.5);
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
        const isLayerAnimated = this.world === "virtual" && this.layer.isAnimated();
        if (this.gl !== null && this.animationFrame === null && (this.playerBar.isAnimated() || isLayerAnimated)) {
            this.animationFrame = requestAnimationFrame((time) => {
                this.animationFrame = null;
                if (isLayerAnimated) {
                    this.layer.getCameraController().tick(time / 1000.0);
                }
                this.draw();
            });
        }
    }

    private async drawFrame(): Promise<void> {
        const gl = this.gl;
        const canvas = this.canvas;
        if (gl === null || canvas === null || gl.isContextLost()) {
            return;
        }
        const ratio = window.devicePixelRatio;
        const width = Math.max(1, Math.floor(canvas.clientWidth * ratio));
        const height = Math.max(1, Math.floor(canvas.clientHeight * ratio));
        if (canvas.width !== width || canvas.height !== height) {
            canvas.width = width;
            canvas.height = height;
        }
        const { room, camera, gizmos } = this.getStage();
        camera.updateViewportResize(width, height);
        const placing = this.placingCircle();
        const bar = this.playerBar.getBar();
        bar.reshape(width, height);
        const isBarShown = this.playerBar.getPlayer() !== null;
        const bottom = isBarShown ? bar.getPanelY() : height;
        const feedback = { dropTarget: this.dropTarget, placing };
        this.placeGizmo();
        const layer = this.world === "virtual" ? this.layer : null;
        await this.renderer.draw(gl, this.world, room, camera, feedback, gizmos, ratio, bottom, layer);
        if (isBarShown) {
            this.playerBar.update();
            await this.playerBarRenderer.draw(gl, bar, width, height);
        }
    }

    private static messageOf(error: unknown): string {
        return error instanceof Error ? error.message : String(error);
    }
}
