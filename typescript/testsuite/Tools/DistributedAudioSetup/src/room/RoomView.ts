import {
    Camera,
    CameraControllerOrbiter,
    CameraRaySampler,
    MediaPlayerBar,
    MediaPlayerBarController,
    PcmSoundPlayer,
    Vector3Dd,
    type ColorRgb,
    type LabelImageProvider,
    type PcmSound,
    type Ray,
} from "@vitral/base";
import { WebAudioPcmSoundOutput, WebGLMediaPlayerBarRenderer, WebSystem } from "@vitral/webgl";
import { ViewerCameraInteraction } from "@vitral/webgl/viewers/common/ViewerCameraInteraction";
import { WebGLContextRecovery } from "@vitral/webgl/viewers/common/WebGLContextRecovery";
import { Device, type DeviceKind } from "./Device";
import { DeviceGizmos, type GizmoKind } from "./DeviceGizmos";
import type { DeviceModels } from "./DeviceModels";
import { MicrophoneSet } from "./MicrophoneSet";
import { Room } from "./Room";
import { WebGLRoomRenderer, type WorldName } from "./WebGLRoomRenderer";

/** What a click puts in a world: a device, or the set of microphones of a head */
export type PlacedKind = DeviceKind | "head";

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

/** A world with its own camera and selection */
class WorldStage {
    public readonly room: Room;
    public readonly camera = new Camera();
    public readonly cameraInteraction: ViewerCameraInteraction;
    public readonly gizmos: DeviceGizmos;

    public constructor(models: DeviceModels, eye: Vector3Dd, center: Vector3Dd) {
        this.room = new Room(models);
        this.camera.setPosition(eye);
        this.camera.setUpDirect(new Vector3Dd(0.0, 0.0, 1.0));
        this.camera.setFocusedPositionMaintainingOrthogonality(center);
        this.camera.setNearPlaneDistance(0.05);
        this.camera.setFarPlaneDistance(100.0);
        this.gizmos = new DeviceGizmos(this.camera);
        const orbiter = new CameraControllerOrbiter(this.camera);
        orbiter.setPointOfInterest(center);
        this.cameraInteraction = new ViewerCameraInteraction(orbiter);
    }
}

/**
The view of the real and the virtual worlds in a WebGL canvas, one at a time (`showWorld`), with the bar of a player in
its bottom (`MediaPlayerBar`), which is the same for both.

The bar takes first the events of the mouse, and then the gizmo of the selected device, when the tool has one
(`setTool`). The other ones move the camera, which orbits around the center of the room as `CameraControllerOrbiter`
does, but a click, with the pointer still, chooses the device under it; or puts a device on the floor, with the tools
that do it. The key Delete removes what is selected.

The host asks for the device that takes sounds under a point while it drags a sound over the view (`setDropTargetAt`).
*/
export class RoomView {
    /** Pixels of the page that the pointer may move in a click */
    private static readonly CLICK_DISTANCE = 4;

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
    private rendering = false;
    private repaintRequested = false;
    private animationFrame: number | null = null;

    public constructor(
        models: DeviceModels,
        private readonly listener: RoomViewListener,
    ) {
        const provider: LabelImageProvider = {
            createLabelImage: (text: string, color: ColorRgb, fontSize: number) =>
                WebSystem.calculateLabelImage(text, color, fontSize),
        };
        this.stages = {
            real: new WorldStage(models, new Vector3Dd(0.0, -3.4, 1.6), new Vector3Dd(0.0, 0.0, 0.2)),
            virtual: new WorldStage(models, new Vector3Dd(0.0, -4.2, 2.6), new Vector3Dd(0.0, 0.0, 1.0)),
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
        const gl = canvas.getContext("webgl2", { antialias: true, depth: true, preserveDrawingBuffer: true });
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
        this.listen(canvas, "pointercancel", () => (this.pressed = null));
        this.listen(canvas, "pointerleave", () => this.setPlacingPoint(null));
        this.listen(canvas, "contextmenu", (event) => event.preventDefault());
        this.listen(canvas, "wheel", (event) => this.onWheel(event as WheelEvent), { passive: false });
        this.listen(canvas, "keydown", (event) => this.onKeyDown(event as KeyboardEvent));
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
        this.getRoom().removeSelected();
        this.selectionChanged();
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
        await Promise.all([this.renderer.prepare(gl), WebGLMediaPlayerBarRenderer.prepare(gl)]);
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
        this.pressed = null;
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        if (
            !this.playerBar.processMousePressedEvent(surfaceEvent) &&
            !(event.button === 0 && this.getStage().gizmos.processMousePressedEvent(surfaceEvent))
        ) {
            this.pressed = event.button === 0 ? { x: event.clientX, y: event.clientY } : null;
            this.getStage().cameraInteraction.processPointerDown(event, canvas);
        }
        this.draw();
    }

    private onPointerMove(event: PointerEvent): void {
        const canvas = this.canvas!;
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        if (event.buttons === 0) {
            const isOverTheBar = this.playerBar.processMouseMovedEvent(surfaceEvent);
            this.setPlacingPoint(
                this.placedKind === null || isOverTheBar ? null : Room.floorPointOf(this.rayAt(event)),
            );
            const isOverTheGizmo = !isOverTheBar && this.getStage().gizmos.processMouseMovedEvent(surfaceEvent);
            canvas.style.cursor = this.cursorOf(isOverTheBar, isOverTheGizmo);
            this.draw();
            return;
        }
        if (
            this.playerBar.processMouseDraggedEvent(surfaceEvent) ||
            this.getStage().gizmos.processMouseDraggedEvent(surfaceEvent)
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
        const surfaceEvent = WebSystem.toVitralSurfaceMouseEvent(event, canvas);
        if (
            !this.playerBar.processMouseReleasedEvent(surfaceEvent) &&
            !this.getStage().gizmos.processMouseReleasedEvent(surfaceEvent)
        ) {
            this.getStage().cameraInteraction.processPointerUp();
            if (isClick) {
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
        const point = Room.floorPointOf(ray);
        if (point !== null) {
            if (this.placedKind === "head") {
                this.getRoom().addHead(point);
            } else {
                this.getRoom().addDevice(this.placedKind, point);
            }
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
        if (event.key === "Delete") {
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

    private getStage(): WorldStage {
        return this.stages[this.world];
    }

    private placeGizmo(): void {
        const { room, gizmos } = this.getStage();
        const selected = room.getSelected();
        const hasPlace = !(selected instanceof MicrophoneSet) || selected.canBePlaced();
        gizmos.setTarget(hasPlace ? selected : null);
    }

    private placingCircle(): { radius: number; point: Vector3Dd } | null {
        const kind = this.placedKind;
        if (kind === null || this.placingPoint === null) {
            return null;
        }
        const radius = kind === "head" ? MicrophoneSet.HEAD_RADIUS : Device.radiusOf(kind);
        return { radius, point: this.placingPoint };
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
        if (this.gl !== null && this.animationFrame === null && this.playerBar.isAnimated()) {
            this.animationFrame = requestAnimationFrame(() => {
                this.animationFrame = null;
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
        await this.renderer.draw(gl, this.world, room, camera, feedback, gizmos, ratio, bottom);
        if (isBarShown) {
            this.playerBar.update();
            await this.playerBarRenderer.draw(gl, bar, width, height);
        }
    }

    private static messageOf(error: unknown): string {
        return error instanceof Error ? error.message : String(error);
    }
}
