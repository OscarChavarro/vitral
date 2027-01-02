import { FeedbackShapes } from "../EditorFeedback";
import type { InteriorCommand, PlanPoint } from "../InteriorTypes";
import { Planar } from "../Planar";
import { BuildTool, type ToolContext, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** Something that is made with a click for each of its points: a room of any outline, or a corridor */
export class PathTool extends BuildTool {
    /** A point that is this near to other one is the same one */
    private static readonly NEAR = 0.25;

    private readonly points: PlanPoint[] = [];
    private next: PlanPoint | null = null;
    private isFree = false;

    /** @param isClosed whether the points are the corners of a room, and not the axis of a corridor */
    public constructor(
        context: ToolContext,
        private readonly isClosed: boolean,
    ) {
        super(context);
    }

    public override move(pointer: ToolPointer): void {
        this.isFree = pointer.isFree;
        const point = pointer.getGridPoint();
        this.next = point === null ? null : this.align(point);
        this.updatePreview();
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.next === null) {
            return;
        }
        const end = this.isClosed ? this.points[0] : this.points[this.points.length - 1];
        if (end !== undefined && Planar.distance(end, this.next) < PathTool.NEAR) {
            this.finish();
            return;
        }
        this.points.push(this.next);
        this.updatePreview();
    }

    public override pressKey(key: string): boolean {
        if (key === "Enter" && this.points.length > 0) {
            this.finish();
            return true;
        }
        if (key === "Backspace" && this.points.length > 0) {
            this.points.pop();
            this.updatePreview();
            return true;
        }
        return false;
    }

    public override cancel(): boolean {
        super.cancel();
        const hadPoints = this.points.length > 0;
        this.points.length = 0;
        this.next = null;
        return hadPoints;
    }

    public override getFeedback(): ToolFeedback {
        const last = this.points[this.points.length - 1];
        const path = [...this.points, ...(this.next === null ? [] : [this.next])];
        const shapes =
            path.length < 2
                ? []
                : [
                      FeedbackShapes.ofPath(
                          path.map((point) => Planar.lifted(point, 0.0)),
                          "hint",
                      ),
                  ];
        const isMeasured = last !== undefined && this.next !== null && Planar.distance(last, this.next) > 0.0;
        const labels = isMeasured
            ? [
                  BuildTool.label(
                      Planar.lifted({ x: (last.x + this.next!.x) / 2.0, y: (last.y + this.next!.y) / 2.0 }, 0.0),
                      BuildTool.meters(Planar.distance(last, this.next!)),
                  ),
              ]
            : [];
        return { shapes, highlights: [], labels };
    }

    public override getHint(): string {
        const count = this.points.length;
        if (count === 0) {
            return this.isClosed
                ? "Click the first corner of the room."
                : "Click where the corridor begins: a room, or a point of the floor.";
        }
        if (count < this.getSmallestCount()) {
            return "Click the next point. Backspace removes the last one.";
        }
        return this.isClosed
            ? "Click the next corner; Enter, or a click in the first one, closes the room."
            : "Click the next point; Enter, or a click in the last one, ends the corridor.";
    }

    private finish(): void {
        if (this.points.length >= this.getSmallestCount()) {
            const points = [...this.points];
            const command = this.commandFor(points);
            this.points.length = 0;
            this.next = null;
            void this.commit(command).then((result) => {
                // What was refused can be corrected
                if (result === null && this.points.length === 0) {
                    this.points.push(...points);
                }
            });
        }
    }

    private getSmallestCount(): number {
        return this.isClosed ? 3 : 2;
    }

    /** Small turns are an error of the hand: the walls that are almost along an axis are along it */
    private align(point: PlanPoint): PlanPoint {
        if (this.isFree) {
            return point;
        }
        let { x, y } = point;
        // The first corner too, because the last wall ends there
        const last = this.points[this.points.length - 1];
        for (const other of this.isClosed ? [this.points[0], last] : [last]) {
            if (other !== undefined) {
                x = Math.abs(x - other.x) < PathTool.NEAR ? other.x : x;
                y = Math.abs(y - other.y) < PathTool.NEAR ? other.y : y;
            }
        }
        return { x, y };
    }

    private updatePreview(): void {
        const last = this.points[this.points.length - 1];
        const isNew = this.next !== null && (last === undefined || Planar.distance(last, this.next) > 0.0);
        const points = isNew ? [...this.points, this.next!] : this.points;
        if (points.length < this.getSmallestCount()) {
            this.context.preview.clear();
            return;
        }
        const path = points.map((point) => Planar.lifted(point, 0.0));
        const shape = this.isClosed ? FeedbackShapes.ofLoop(path, "pending") : FeedbackShapes.ofPath(path, "pending");
        this.context.preview.show(this.commandFor(points), [shape]);
    }

    private commandFor(points: readonly PlanPoint[]): InteriorCommand {
        const { roomHeight, corridorWidth, corridorHeight } = this.context.values;
        const snap = !this.isFree;
        return this.isClosed
            ? { command: "room_add_polygon", outline: [...points], height: roomHeight, snap }
            : { command: "corridor_add", axis: [...points], width: corridorWidth, height: corridorHeight, snap };
    }
}
