import { FurnitureCatalog } from "../FurnitureCatalog";
import { FeedbackShapes, type FeedbackShape } from "../EditorFeedback";
import type { InteriorCommand, InteriorElement, PlanPoint, PlanWall } from "../InteriorTypes";
import type { BuildingScene } from "../BuildingScene";
import { Planar } from "../Planar";
import { BuildTool, type ToolFeedback, type ToolPointer } from "./BuildTool";

/** What would move when the pointer is dragged from a place */
type Grip =
    | { readonly kind: "element"; readonly element: InteriorElement }
    | { readonly kind: "wall"; readonly element: InteriorElement; readonly wall: PlanWall }
    | { readonly kind: "corner"; readonly element: InteriorElement; readonly corner: number; readonly place: PlanPoint }
    | {
          readonly kind: "end";
          readonly element: InteriorElement;
          readonly property: "start" | "end";
          readonly place: PlanPoint;
      }
    | {
          readonly kind: "opening";
          readonly element: InteriorElement;
          readonly wall: PlanWall;
          readonly distance: number;
      };

/**
Chooses an element with a click, and moves it with a drag: a wall, a corner, a room with what it has inside, a
partition or one of its ends, a point of a corridor, or an opening along its wall. What would move is marked before.
*/
export class HandTool extends BuildTool {
    private static readonly CORNER_REACH = 0.4;
    private static readonly WALL_REACH = 0.25;
    private static readonly MARK_SIZE = 0.12;

    private grip: Grip | null = null;
    private origin: PlanPoint | null = null;
    private height = 0.0;
    private command: InteriorCommand | null = null;

    public override move(pointer: ToolPointer): void {
        this.grip = this.findGrip(pointer);
    }

    public override press(pointer: ToolPointer): boolean {
        this.move(pointer);
        if (this.grip === null) {
            return false;
        }
        // The pointer is followed at the height where it took the thing
        this.height = pointer.picked?.point.z() ?? 0.0;
        this.origin = Planar.crossPlane(pointer.ray, this.height);
        this.command = null;
        return true;
    }

    public override drag(pointer: ToolPointer): void {
        const point = Planar.crossPlane(pointer.ray, this.height);
        if (this.grip === null || this.origin === null || point === null) {
            return;
        }
        this.command = this.commandFor(this.grip, { x: point.x - this.origin.x, y: point.y - this.origin.y }, pointer);
        if (this.command === null) {
            this.context.preview.clear();
        } else {
            const local = this.shapeOf(this.grip, this.command) ?? HandTool.marksOf(this.grip, "pending");
            this.context.preview.show(this.command, local);
        }
    }

    public override release(pointer: ToolPointer): void {
        this.drag(pointer);
        const { command, grip } = this;
        this.origin = null;
        this.command = null;
        this.context.select(grip?.element.id ?? null);
        if (command !== null) {
            void this.commit(command);
        } else {
            this.context.preview.clear();
        }
    }

    public override click(): void {
        this.context.select(null);
    }

    public override pressKey(key: string): boolean {
        const turn = BuildTool.turnOf(key);
        const element = this.context.getSelected() ?? this.grip?.element ?? null;
        const canTurn = element?.type === "furniture" || (element?.type === "light" && element.position !== undefined);
        if (turn === null || !canTurn || this.command !== null) {
            return false;
        }
        void this.commit({ command: "element_turn", element: element.id, angle: turn });
        return true;
    }

    public override cancel(): boolean {
        super.cancel();
        const wasDragging = this.command !== null;
        this.grip = null;
        this.origin = null;
        this.command = null;
        return wasDragging;
    }

    public override getFeedback(): ToolFeedback {
        if (this.grip === null || this.command !== null) {
            return BuildTool.NO_FEEDBACK;
        }
        const isWhole = this.grip.kind === "element" || this.grip.kind === "opening";
        const highlights = isWhole
            ? [{ element: this.grip.element.id, surface: null, kind: "hint" as const }]
            : this.grip.kind === "wall"
              ? [{ element: this.grip.element.id, surface: this.grip.wall.surface, kind: "hint" as const }]
              : [];
        return { shapes: HandTool.marksOf(this.grip, "hint"), highlights, labels: [] };
    }

    public override getHint(): string {
        const name = this.grip?.element.name ?? "";
        switch (this.grip?.kind) {
            case "element":
                return HandTool.isFixed(this.grip.element)
                    ? `Click to select ${name}.`
                    : `Click to select ${name}; drag to move it` +
                          (this.context.getSubject() === "building" ? "." : ", and Q and E turn it.");
            case "wall":
                return `Drag to move this wall of ${name}.`;
            case "corner":
                return `Drag to move this point of ${name}.`;
            case "end":
                return `Drag to move this end of ${name}.`;
            case "opening":
                return `Drag to slide ${name} along its wall.`;
            default: {
                const selected = this.context.getSelected();
                const what = {
                    building: "something",
                    furniture: "a piece",
                    lights: "a lamp, or a window with daylight,",
                }[this.context.getSubject()];
                return selected === null
                    ? `Click ${what} to select it. Drag outside of the building to move the view.`
                    : `${selected.name} is selected. Delete removes it.`;
            }
        }
    }

    private findGrip(pointer: ToolPointer): Grip | null {
        const scene = this.context.getScene();
        const { picked } = pointer;
        const element = this.findTarget(pointer);
        if (scene === null) {
            return null;
        }
        if (this.context.getSubject() !== "building") {
            return element === null ? null : { kind: "element", element };
        }
        if (picked === null || element === null) {
            return HandTool.findCutWall(pointer, scene);
        }
        const point = { x: picked.point.x(), y: picked.point.y() };
        if (element.type === "opening") {
            const wall = scene.findWall(element.host, element.surface);
            return wall === null ? null : { kind: "opening", element, wall, distance: element.distance };
        }
        if (element.type === "partition") {
            for (const property of ["start", "end"] as const) {
                if (Planar.distance(element[property], point) < HandTool.CORNER_REACH / 2.0) {
                    return { kind: "end", element, property, place: element[property] };
                }
            }
        }
        if ((element.type === "room" || element.type === "corridor") && picked.surface === "floor") {
            const corner = element.corners.find((each) => Planar.distance(each, point) < HandTool.CORNER_REACH);
            if (corner !== undefined) {
                return { kind: "corner", element, corner: corner.id, place: { x: corner.x, y: corner.y } };
            }
        }
        if (element.type === "room") {
            const wall =
                picked.surface === "floor"
                    ? scene.findNearestWall(point, HandTool.WALL_REACH, element.id)
                    : scene.findWall(element.id, picked.surface);
            if (wall !== null) {
                return { kind: "wall", element, wall };
            }
        }
        return { kind: "element", element };
    }

    /** Where a wall is cut nothing has an owner: it is the nearest wall of a room */
    private static findCutWall(pointer: ToolPointer, scene: BuildingScene): Grip | null {
        const point = pointer.getFloorPoint();
        const wall = point === null ? null : scene.findNearestWall(point, HandTool.WALL_REACH);
        const element = scene.getInterior().elements.find((each) => each.id === wall?.element);
        return wall === null || element?.type !== "room" ? null : { kind: "wall", element, wall };
    }

    private commandFor(grip: Grip, offset: PlanPoint, pointer: ToolPointer): InteriorCommand | null {
        const snap = !pointer.isFree;
        const element = grip.element.id;
        const offsetX = pointer.snap(offset.x);
        const offsetY = pointer.snap(offset.y);
        switch (grip.kind) {
            case "element":
                return HandTool.isFixed(grip.element) || (offsetX === 0.0 && offsetY === 0.0)
                    ? null
                    : { command: "element_move", element, offsetX, offsetY, offsetZ: 0.0, snap };
            case "wall": {
                const { start } = grip.wall;
                const moved = { x: start.x + offset.x, y: start.y + offset.y };
                const distance = pointer.snap(Planar.depthInto(grip.wall, moved));
                return distance === 0.0
                    ? null
                    : { command: "wall_move", element, surface: grip.wall.surface, distance, snap };
            }
            case "corner":
            case "end": {
                const place = { x: pointer.snap(grip.place.x + offset.x), y: pointer.snap(grip.place.y + offset.y) };
                if (Math.hypot(offset.x, offset.y) < Planar.FINEST_STEP) {
                    return null;
                }
                return grip.kind === "corner"
                    ? { command: "corner_move", element, corner: grip.corner, ...place, snap }
                    : { command: "element_update", element, properties: { [grip.property]: place } };
            }
            case "opening": {
                const { start } = grip.wall;
                const along = Planar.positionAlong(grip.wall, { x: start.x + offset.x, y: start.y + offset.y });
                const distance = pointer.snap(grip.distance + along);
                return Math.abs(along) < Planar.FINEST_STEP
                    ? null
                    : { command: "element_update", element, properties: { distance } };
            }
        }
    }

    /** What is in a wall is not moved by itself */
    private static isFixed(element: InteriorElement): boolean {
        return element.type === "paint" || (element.type === "light" && element.kind === "daylight");
    }

    /** The piece of furniture where the pointer wants it, or null for the rest */
    private shapeOf(grip: Grip, { offsetX, offsetY }: InteriorCommand): FeedbackShape[] | null {
        const piece = grip.element.type === "furniture" ? this.context.getCatalog().find(grip.element.kind) : null;
        if (grip.element.type !== "furniture" || piece === null) {
            return null;
        }
        const { position, yaw, parameters } = grip.element;
        const moved = { x: position.x + Number(offsetX), y: position.y + Number(offsetY), z: position.z };
        return [FurnitureCatalog.shapeOf(piece, parameters, { position: moved, yaw }, "pending")];
    }

    private static marksOf(grip: Grip, kind: "hint" | "pending"): FeedbackShape[] {
        if (grip.kind === "wall") {
            const ends = [grip.wall.start, grip.wall.end].map((point) => Planar.lifted(point, 0.0));
            return [FeedbackShapes.ofPath(ends, kind)];
        }
        if (grip.kind !== "corner" && grip.kind !== "end") {
            return [];
        }
        const size = HandTool.MARK_SIZE;
        const square = [
            [-size, -size],
            [size, -size],
            [size, size],
            [-size, size],
        ].map(([x, y]) => Planar.lifted({ x: grip.place.x + x, y: grip.place.y + y }, 0.0));
        return [FeedbackShapes.ofLoop(square, kind)];
    }
}
