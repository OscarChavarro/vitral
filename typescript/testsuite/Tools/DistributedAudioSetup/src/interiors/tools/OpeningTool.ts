import { FeedbackShapes } from "../EditorFeedback";
import type { InteriorCommand, OpeningKind, PlanWall } from "../InteriorTypes";
import { Planar } from "../Planar";
import { BuildTool, type ToolContext, type ToolPointer } from "./BuildTool";

/** Puts a door, a window or a passage in the wall that is nearest to the pointer */
export class OpeningTool extends BuildTool {
    private static readonly ROOM_REACH = 1.0;
    private static readonly OUTSIDE_REACH = 0.5;
    /** The backend leaves this much at each corner */
    private static readonly MARGIN = 0.05;

    private command: InteriorCommand | null = null;

    public constructor(
        context: ToolContext,
        private readonly kind: OpeningKind,
    ) {
        super(context);
    }

    public override move(pointer: ToolPointer): void {
        const scene = this.context.getScene();
        const { picked } = pointer;
        // The wall that is seen under the pointer, or the nearest one to a point of the floor
        let wall: PlanWall | null = null;
        let point = picked === null ? pointer.getFloorPoint() : { x: picked.point.x(), y: picked.point.y() };
        if (scene !== null && point !== null) {
            if (picked === null) {
                wall = scene.findNearestWall(point, OpeningTool.OUTSIDE_REACH);
            } else if (picked.surface === "floor") {
                wall = scene.findNearestWall(point, OpeningTool.ROOM_REACH);
            } else {
                wall = scene.getWalls().some(({ element }) => element === picked.element)
                    ? scene.findWall(picked.element, picked.surface)
                    : scene.findNearestWall(point, OpeningTool.OUTSIDE_REACH);
            }
        }
        if (wall === null || point === null) {
            this.command = null;
            this.context.preview.clear();
            return;
        }
        const { width, height, sill } = this.getSizes();
        const margin = OpeningTool.MARGIN;
        const last = Planar.lengthOf(wall) - margin - width;
        const wanted = pointer.snap(Planar.positionAlong(wall, point) - width / 2.0);
        const distance = Number(Math.max(margin, Math.min(last, wanted)).toFixed(6));
        this.command = {
            command: "opening_add",
            kind: this.kind,
            host: wall.element,
            surface: wall.surface,
            distance,
            width,
            height,
            ...(this.kind === "window" ? { sill } : {}),
            ...(this.kind === "door" ? { open: this.context.values.isDoorOpen } : {}),
            // The distance is already in the grid, or at the corner of an oblique wall
            snap: false,
        };
        const thickness = scene!.getInterior().wallThickness;
        const outline = [
            Planar.pointAt(wall, distance),
            Planar.pointAt(wall, distance, thickness),
            Planar.pointAt(wall, distance + width, thickness),
            Planar.pointAt(wall, distance + width),
        ];
        const volume = { element: "", outline, bottom: sill, top: sill + height };
        this.context.preview.show(this.command, [FeedbackShapes.ofOutline(volume, "pending")]);
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.command !== null) {
            void this.commit(this.command);
            this.command = null;
        }
    }

    public override getHint(): string {
        return this.kind === "passage"
            ? "Click a wall to open a passage in it."
            : `Click a wall to put a ${this.kind} in it.`;
    }

    private getSizes(): { width: number; height: number; sill: number } {
        const values = this.context.values;
        switch (this.kind) {
            case "door":
                return { width: values.doorWidth, height: values.doorHeight, sill: 0.0 };
            case "window":
                return { width: values.windowWidth, height: values.windowHeight, sill: values.windowSill };
            case "passage":
                return { width: values.passageWidth, height: values.passageHeight, sill: 0.0 };
        }
    }
}
