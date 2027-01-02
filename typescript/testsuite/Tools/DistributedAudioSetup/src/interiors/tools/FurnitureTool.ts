import { FurnitureCatalog, type FurnitureSizes } from "../FurnitureCatalog";
import type { CatalogPiece, InteriorCommand, PlanPoint } from "../InteriorTypes";
import { BuildTool, type ToolPointer } from "./BuildTool";

/** Puts the piece of furniture that was chosen in the catalog: over the floor, or in the wall that is near */
export class FurnitureTool extends BuildTool {
    private static readonly WALL_REACH = 1.0;

    private command: InteriorCommand | null = null;
    private pointer: ToolPointer | null = null;

    public override move(pointer: ToolPointer): void {
        this.pointer = pointer;
        const { values } = this.context;
        const piece = this.context.getCatalog().find(values.furnitureKind);
        const point = piece === null ? null : FurnitureTool.pointOf(piece, pointer);
        if (piece === null || point === null) {
            this.command = null;
            this.context.preview.clear();
            return;
        }
        const isOnWall = piece.place === "wall";
        const position = { ...point, z: isOnWall ? values.furnitureElevation : 0.0 };
        const wall = isOnWall ? this.context.getScene()?.findNearestWall(point, FurnitureTool.WALL_REACH) : null;
        const yaw = wall ? FurnitureCatalog.yawFor(wall) : isOnWall ? 0.0 : values.furnitureYaw;
        this.command = {
            command: "furniture_add",
            kind: piece.kind,
            position,
            ...(isOnWall ? {} : { yaw }),
            parameters: FurnitureTool.changedSizes(piece, values.furnitureSizes),
            snap: !pointer.isFree,
        };
        this.context.preview.show(this.command, [
            FurnitureCatalog.shapeOf(piece, values.furnitureSizes, { position, yaw }, "pending"),
        ]);
    }

    public override click(pointer: ToolPointer): void {
        this.move(pointer);
        if (this.command !== null) {
            void this.commit(this.command);
            this.command = null;
        }
    }

    public override pressKey(key: string): boolean {
        const turn = BuildTool.turnOf(key);
        if (turn === null) {
            return false;
        }
        const { values } = this.context;
        values.furnitureYaw = (values.furnitureYaw + turn + 360.0) % 360.0;
        if (this.pointer !== null) {
            this.move(this.pointer);
        }
        return true;
    }

    public override getHint(): string {
        const piece = this.context.getCatalog().find(this.context.values.furnitureKind);
        if (piece === null) {
            return "Choose a piece of the catalog.";
        }
        const name = piece.name.toLowerCase();
        return piece.place === "wall"
            ? `Click near a wall to hang the ${name} from it.`
            : `Click over the floor to put the ${name}. Q and E turn it; with Shift, a little.`;
    }

    /** A wall is followed by the point of it that is seen; the rest, by the floor */
    private static pointOf(piece: CatalogPiece, pointer: ToolPointer): PlanPoint | null {
        const { picked } = pointer;
        if (piece.place === "wall" && picked !== null) {
            return { x: pointer.snap(picked.point.x()), y: pointer.snap(picked.point.y()) };
        }
        return pointer.getGridPoint();
    }

    private static changedSizes(piece: CatalogPiece, sizes: FurnitureSizes): FurnitureSizes {
        return Object.fromEntries(
            Object.entries(sizes).filter(([name, value]) => FurnitureCatalog.sizeOf(piece, {}, name) !== value),
        );
    }
}
