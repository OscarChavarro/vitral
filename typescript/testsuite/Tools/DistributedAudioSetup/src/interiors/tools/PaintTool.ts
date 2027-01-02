import type { Vector3Dd } from "@vitral/base";
import type { PickedSurface } from "../BuildingScene";
import { FeedbackShapes, type FeedbackHighlight } from "../EditorFeedback";
import type { InteriorCommand, PlanPoint, PlanWall } from "../InteriorTypes";
import { Planar } from "../Planar";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** A point of a wall: meters along it and over the floor */
interface WallPoint {
    readonly distance: number;
    readonly height: number;
}

/**
Gives the chosen material to a surface with a click; with Shift, to all the walls of the room; with Control, the surface
goes back to the material that it inherits. A drag over a wall paints a rectangle; with Shift, a band of the whole wall.
*/
export class PaintTool extends BuildTool {
    private static readonly SMALLEST_SIZE = 0.1;

    private target: PickedSurface | null = null;
    private isGroup = false;
    private isClearing = false;
    private isFree = false;
    private wall: PlanWall | null = null;
    private start: WallPoint | null = null;
    private end: WallPoint | null = null;

    public override move(pointer: ToolPointer): void {
        this.target = pointer.picked?.surface === "opening" ? null : pointer.picked;
        this.isGroup = pointer.isShift && this.isOnAWall();
        this.isClearing = pointer.isControl;
    }

    public override press(pointer: ToolPointer): boolean {
        this.move(pointer);
        const { target } = this;
        const scene = this.context.getScene();
        if (target === null || scene === null) {
            return false;
        }
        // Only the sides where the distances are measured can have a paint
        this.wall =
            scene.getWalls().find((each) => each.element === target.element && each.surface === target.surface) ?? null;
        this.start = this.wall === null ? null : PaintTool.wallPointOf(this.wall, pointer, target.point);
        return true;
    }

    public override drag(pointer: ToolPointer): void {
        if (this.wall === null || this.start === null || this.isClearing) {
            return;
        }
        this.isGroup = pointer.isShift;
        this.isFree = pointer.isFree;
        const point = this.crossWall(pointer);
        this.end = point === null ? this.end : PaintTool.wallPointOf(this.wall, pointer, point);
        const command = this.getPaintCommand();
        if (command === null) {
            this.context.preview.clear();
            return;
        }
        const loop = this.listCorners().map(({ distance, height }) =>
            Planar.lifted(Planar.pointAt(this.wall!, distance), height),
        );
        this.context.preview.show(command, [FeedbackShapes.ofLoop(loop, "pending")]);
    }

    public override release(pointer: ToolPointer): void {
        this.drag(pointer);
        const command = this.getPaintCommand() ?? this.getSurfaceCommand();
        this.forgetDrag();
        if (command !== null) {
            void this.commit(command);
        }
    }

    public override cancel(): boolean {
        super.cancel();
        const wasDragging = this.end !== null;
        this.forgetDrag();
        this.target = null;
        return wasDragging;
    }

    public override getFeedback(): ToolFeedback {
        if (this.target === null || this.getPaintCommand() !== null) {
            return BuildTool.NO_FEEDBACK;
        }
        const { element, surface, point } = this.target;
        const kind = this.isClearing ? "hint" : "valid";
        const walls = this.context.getScene()?.getWalls() ?? [];
        const surfaces = this.isGroup
            ? walls.filter((wall) => wall.element === element).map((wall) => wall.surface)
            : [surface];
        const highlights: FeedbackHighlight[] = surfaces.map((each) => ({ element, surface: each, kind }));
        const name = this.context
            .getScene()
            ?.getInterior()
            .elements.find((each) => each.id === element)?.name;
        const text = (name ?? element) + ": " + (this.isGroup ? "walls" : surface);
        return { shapes: [], highlights, labels: [BuildTool.label(point, text)] };
    }

    public override getHint(): string {
        return (
            "Click a surface to give it the material. Shift: all the walls. Control: back to the one before. " +
            "Drag over a wall: a rectangle, or with Shift a band."
        );
    }

    private isOnAWall(): boolean {
        const walls = this.context.getScene()?.getWalls() ?? [];
        return walls.some((wall) => wall.element === this.target?.element && wall.surface === this.target.surface);
    }

    private forgetDrag(): void {
        this.wall = null;
        this.start = null;
        this.end = null;
    }

    private getSurfaceCommand(): InteriorCommand | null {
        if (this.target === null) {
            return null;
        }
        const { element, surface } = this.target;
        const interior = this.context.getScene()?.getInterior();
        const paint = interior?.elements.find((each) => each.id === element && each.type === "paint");
        const { material } = this.context.values;
        if (paint !== undefined) {
            return this.isClearing
                ? { command: "element_remove", element }
                : { command: "element_update", element, properties: { material } };
        }
        const isPartition = this.isGroup && surface === "left";
        const name = this.isGroup ? (isPartition ? "sides" : "walls") : surface;
        return this.isClearing
            ? { command: "surface_clear", element, surface: name }
            : { command: "surface_set_material", element, surface: name, material };
    }

    private getPaintCommand(): InteriorCommand | null {
        const { wall, start, end } = this;
        if (wall === null || start === null || end === null || this.isClearing) {
            return null;
        }
        const isNarrow = !this.isGroup && Math.abs(end.distance - start.distance) < PaintTool.SMALLEST_SIZE;
        if (isNarrow || Math.abs(end.height - start.height) < PaintTool.SMALLEST_SIZE) {
            return null;
        }
        return {
            command: "surface_paint",
            element: wall.element,
            surface: wall.surface,
            polygon: this.listCorners(),
            material: this.context.values.material,
        };
    }

    private listCorners(): WallPoint[] {
        const wall = this.wall!;
        const length = Number(Planar.lengthOf(wall).toFixed(6));
        const distances = this.isGroup ? [0.0, length] : [this.start!.distance, this.end!.distance];
        const [left, right] = distances.sort((first, second) => first - second);
        const [bottom, top] = [this.start!.height, this.end!.height].sort((first, second) => first - second);
        return [
            { distance: left, height: bottom },
            { distance: right, height: bottom },
            { distance: right, height: top },
            { distance: left, height: top },
        ];
    }

    /** The point of the plane of the wall under the pointer, which can be out of the wall */
    private crossWall(pointer: ToolPointer): Vector3Dd | null {
        const wall = this.wall!;
        const origin = pointer.ray.getOrigin();
        const direction = pointer.ray.getDirection();
        const planarOrigin: PlanPoint = { x: origin.x(), y: origin.y() };
        const ahead: PlanPoint = { x: origin.x() + direction.x(), y: origin.y() + direction.y() };
        const depth = Planar.depthInto(wall, planarOrigin);
        const speed = Planar.depthInto(wall, ahead) - depth;
        const distance = -depth / speed;
        return Number.isFinite(distance) && distance > 0.0 ? origin.add(direction.multiply(distance)) : null;
    }

    private static wallPointOf(wall: PlanWall, pointer: ToolPointer, point: Vector3Dd): WallPoint {
        const clamp = (value: number, largest: number): number =>
            Number(Math.max(0.0, Math.min(largest, value)).toFixed(6));
        return {
            distance: clamp(
                pointer.snap(Planar.positionAlong(wall, { x: point.x(), y: point.y() })),
                Planar.lengthOf(wall),
            ),
            height: clamp(pointer.snap(point.z()), wall.height),
        };
    }
}
