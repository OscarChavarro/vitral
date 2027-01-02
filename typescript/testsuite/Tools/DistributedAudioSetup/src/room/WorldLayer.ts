import type { Camera, CameraController, ColorRgb, Ray, Vector3Dd } from "@vitral/base";
import type { Room } from "./Room";
import type { RoomEdits } from "./RoomEdits";

/** A text that a layer writes over a point of the world */
export interface WorldLayerLabel {
    readonly place: Vector3Dd;
    readonly text: string;
}

/**
Something else that a world has under its devices, with its own camera and its own tools, as a building that is edited.

While it is active, the pointer is for it: `pressPointer` tells whether the drag is for it too, or for the camera.
*/
export interface WorldLayer {
    /** Gives the world its devices. @returns who makes the edits of them */
    connectRoom(room: Room): RoomEdits;
    /** The camera of the world is the one that it controls */
    getCameraController(): CameraController;
    /** Whether the camera moves by itself, so that the frames go on */
    isAnimated(): boolean;
    isActive(): boolean;

    movePointer(event: MouseEvent, ray: Ray): void;
    leavePointer(): void;
    pressPointer(event: MouseEvent, ray: Ray): boolean;
    dragPointer(event: MouseEvent, ray: Ray): void;
    /** Ends what `pressPointer` took */
    releasePointer(event: MouseEvent, ray: Ray): void;
    /** A click that `pressPointer` did not take */
    clickPointer(event: MouseEvent, ray: Ray): void;
    cancelPointer(): void;
    /** @returns whether the key was for it */
    processKey(event: KeyboardEvent): boolean;

    /** The color behind all, or null for the usual one of the world */
    getBackground(): ColorRgb | null;
    /** The color of the sources, or null for the one of their models */
    getSourceColor(): ColorRgb | null;
    prepare(gl: WebGL2RenderingContext): Promise<void>;
    /** Draws it, before the devices */
    draw(gl: WebGL2RenderingContext, camera: Camera): Promise<void>;
    /** Draws what the tools show, over all */
    drawFeedback(gl: WebGL2RenderingContext, camera: Camera, pixelRatio: number): Promise<void>;
    listLabels(): readonly WorldLayerLabel[];
}
