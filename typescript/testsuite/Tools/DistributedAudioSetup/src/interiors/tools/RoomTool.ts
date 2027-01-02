import type { InteriorCommand, PlanPoint } from "../InteriorTypes";
import { FeedbackShapes } from "../EditorFeedback";
import { Planar } from "../Planar";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** A rectangle over the floor */
interface Rectangle {
    readonly x: number;
    readonly y: number;
    readonly sizeX: number;
    readonly sizeY: number;
}

/** Puts a rectangular room: the one that is dragged, or with a click the one of the sizes that are typed */
export class RoomTool extends BuildTool {
    /** A shorter drag is a click */
    private static readonly SMALLEST_SIZE = 0.3;

    private anchor: PlanPoint | null = null;
    private rectangle: Rectangle | null = null;
    private isFree = false;

    public override move(pointer: ToolPointer): void {
        const point = pointer.getFloorPoint();
        const { sizeX, sizeY } = this.context.values;
        this.show(
            point === null
                ? null
                : { x: pointer.snap(point.x - sizeX / 2.0), y: pointer.snap(point.y - sizeY / 2.0), sizeX, sizeY },
            pointer,
        );
    }

    public override press(pointer: ToolPointer): boolean {
        this.anchor = pointer.getGridPoint();
        return this.anchor !== null;
    }

    public override drag(pointer: ToolPointer): void {
        const point = pointer.getGridPoint();
        if (this.anchor === null || point === null) {
            return;
        }
        const sizeX = Number(Math.abs(point.x - this.anchor.x).toFixed(6));
        const sizeY = Number(Math.abs(point.y - this.anchor.y).toFixed(6));
        if (Math.max(sizeX, sizeY) < RoomTool.SMALLEST_SIZE) {
            this.move(pointer);
        } else if (Math.min(sizeX, sizeY) >= RoomTool.SMALLEST_SIZE) {
            this.show(
                { x: Math.min(point.x, this.anchor.x), y: Math.min(point.y, this.anchor.y), sizeX, sizeY },
                pointer,
            );
        } else {
            this.show(null, pointer);
        }
    }

    public override release(pointer: ToolPointer): void {
        this.drag(pointer);
        this.anchor = null;
        if (this.rectangle !== null) {
            void this.commit(this.commandFor(this.rectangle));
            this.rectangle = null;
        }
    }

    public override cancel(): boolean {
        super.cancel();
        const wasDragging = this.anchor !== null;
        this.anchor = null;
        this.rectangle = null;
        return wasDragging;
    }

    public override getFeedback(): ToolFeedback {
        if (this.rectangle === null) {
            return BuildTool.NO_FEEDBACK;
        }
        const { x, y, sizeX, sizeY } = this.rectangle;
        const text = BuildTool.meters(sizeX) + " x " + BuildTool.meters(sizeY);
        const place = Planar.lifted({ x: x + sizeX / 2.0, y: y + sizeY / 2.0 }, 0.0);
        return { shapes: [], highlights: [], labels: [BuildTool.label(place, text)] };
    }

    public override getHint(): string {
        return "Drag a rectangle, or click to put a room of the sizes at the right. Alt leaves the grid.";
    }

    private show(rectangle: Rectangle | null, pointer: ToolPointer): void {
        this.rectangle = rectangle;
        this.isFree = pointer.isFree;
        if (rectangle === null) {
            this.context.preview.clear();
            return;
        }
        const { x, y, sizeX, sizeY } = rectangle;
        const outline = [
            { x, y },
            { x: x + sizeX, y },
            { x: x + sizeX, y: y + sizeY },
            { x, y: y + sizeY },
        ];
        const volume = { element: "", outline, bottom: 0.0, top: this.context.values.roomHeight };
        this.context.preview.show(this.commandFor(rectangle), [FeedbackShapes.ofOutline(volume, "pending")]);
    }

    private commandFor(rectangle: Rectangle): InteriorCommand {
        return {
            command: "room_add",
            ...rectangle,
            height: this.context.values.roomHeight,
            snap: !this.isFree,
        };
    }
}
