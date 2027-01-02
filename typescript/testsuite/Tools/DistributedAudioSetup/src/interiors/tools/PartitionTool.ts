import { FeedbackShapes } from "../EditorFeedback";
import type { InteriorCommand, PlanPoint } from "../InteriorTypes";
import { Planar } from "../Planar";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** Puts a wall inside a room, from one end of the drag to the other */
export class PartitionTool extends BuildTool {
    /** An end that is this near to a wall goes to it */
    private static readonly WALL_REACH = 0.2;
    private static readonly SMALLEST_LENGTH = 0.1;

    private start: PlanPoint | null = null;
    private end: PlanPoint | null = null;
    private isFree = false;

    public override move(pointer: ToolPointer): void {
        this.end = this.pointOf(pointer);
    }

    public override press(pointer: ToolPointer): boolean {
        this.start = this.pointOf(pointer);
        this.end = this.start;
        return this.start !== null;
    }

    public override drag(pointer: ToolPointer): void {
        const point = this.pointOf(pointer);
        if (this.start === null || point === null) {
            return;
        }
        // Without Alt it goes along the grid
        const isAlongX = Math.abs(point.x - this.start.x) >= Math.abs(point.y - this.start.y);
        this.end = pointer.isFree
            ? point
            : isAlongX
              ? { x: point.x, y: this.start.y }
              : { x: this.start.x, y: point.y };
        const command = this.getCommand();
        if (command === null) {
            this.context.preview.clear();
            return;
        }
        const path = [this.start, this.end].map((each) => Planar.lifted(each, 0.0));
        this.context.preview.show(command, [FeedbackShapes.ofPath(path, "pending")]);
    }

    public override release(pointer: ToolPointer): void {
        this.drag(pointer);
        const command = this.getCommand();
        this.start = null;
        if (command !== null) {
            void this.commit(command);
        }
    }

    public override cancel(): boolean {
        super.cancel();
        const wasDragging = this.start !== null;
        this.start = null;
        this.end = null;
        return wasDragging;
    }

    public override getFeedback(): ToolFeedback {
        if (this.start === null || this.end === null) {
            return BuildTool.NO_FEEDBACK;
        }
        const length = Planar.distance(this.start, this.end);
        const label = BuildTool.label(Planar.lifted(this.end, 0.0), BuildTool.meters(length));
        return { shapes: [], highlights: [], labels: [label] };
    }

    public override getHint(): string {
        return "Drag inside a room from one end of the partition to the other. With Alt it can be oblique.";
    }

    private pointOf(pointer: ToolPointer): PlanPoint | null {
        this.isFree = pointer.isFree;
        const point = pointer.getFloorPoint();
        const grid = pointer.getGridPoint();
        if (point === null || grid === null) {
            return null;
        }
        const scene = this.context.getScene();
        const wall = pointer.isFree ? null : (scene?.findNearestWall(point, PartitionTool.WALL_REACH) ?? null);
        if (wall === null) {
            return grid;
        }
        const along = Planar.snapped(Planar.positionAlong(wall, grid), Planar.FINEST_STEP);
        const inWall = Planar.pointAt(wall, Math.max(0.0, Math.min(Planar.lengthOf(wall), along)));
        return { x: Number(inWall.x.toFixed(6)), y: Number(inWall.y.toFixed(6)) };
    }

    private getCommand(): InteriorCommand | null {
        const { start, end } = this;
        if (start === null || end === null || Planar.distance(start, end) < PartitionTool.SMALLEST_LENGTH) {
            return null;
        }
        const { partitionThickness, partitionHeight } = this.context.values;
        return {
            command: "partition_add",
            start,
            end,
            thickness: partitionThickness,
            ...(partitionHeight > 0.0 ? { height: partitionHeight } : {}),
            snap: !this.isFree,
        };
    }
}
