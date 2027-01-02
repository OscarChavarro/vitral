import { Vector3Dd } from "@vitral/base";
import { FeedbackShapes, type FeedbackKind, type FeedbackShape } from "./EditorFeedback";
import type { CatalogPiece, PlanWall } from "./InteriorTypes";

/** The sizes of a piece that are not the ones of its catalog, in meters */
export type FurnitureSizes = Readonly<Record<string, number>>;

/** Where a piece is, and its turn in degrees */
export interface FurniturePlace {
    readonly position: { readonly x: number; readonly y: number; readonly z: number };
    readonly yaw: number;
}

/** The pieces of furniture that the backend can make */
export class FurnitureCatalog {
    public constructor(private readonly pieces: readonly CatalogPiece[] = []) {}

    public getPieces(): readonly CatalogPiece[] {
        return this.pieces;
    }

    public find(kind: string): CatalogPiece | null {
        return this.pieces.find((piece) => piece.kind === kind) ?? null;
    }

    public static sizeOf(piece: CatalogPiece, sizes: FurnitureSizes, name: string): number {
        return sizes[name] ?? piece.parameters.find((parameter) => parameter.name === name)?.value ?? 0.0;
    }

    /**
    The edges of a piece, for a place that the backend refused. They are the ones of the usual piece, stretched to its
    sizes: only the backend knows the parts of the others.
    */
    public static shapeOf(
        piece: CatalogPiece,
        sizes: FurnitureSizes,
        place: FurniturePlace,
        kind: FeedbackKind,
    ): FeedbackShape {
        const scaleOf = (...names: string[]): number =>
            names.reduce((scale, name) => {
                const usual = piece.parameters.find((parameter) => parameter.name === name)?.value;
                return usual === undefined ? scale : scale * (FurnitureCatalog.sizeOf(piece, sizes, name) / usual);
            }, 1.0);
        const scales = [scaleOf("width", "diameter"), scaleOf("depth", "diameter"), scaleOf("height")];
        const angle = (place.yaw * Math.PI) / 180.0;
        const placed = (corner: readonly number[]): Vector3Dd => {
            const [x, y, z] = corner.map((value, axis) => value * scales[axis]);
            return new Vector3Dd(
                place.position.x + x * Math.cos(angle) - y * Math.sin(angle),
                place.position.y + x * Math.sin(angle) + y * Math.cos(angle),
                place.position.z + z,
            );
        };
        const loops = piece.faces.map(({ corners }) => FeedbackShapes.ofLoop(corners.map(placed), kind));
        return { kind, areas: [], lines: loops.flatMap(({ lines }) => lines) };
    }

    /** The turn of a piece whose back is in a wall */
    public static yawFor({ start, end }: PlanWall): number {
        return (Math.atan2(end.y - start.y, end.x - start.x) * 180.0) / Math.PI + 180.0;
    }
}
