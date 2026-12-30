import { ArrayList } from "java/util/ArrayList.js";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidMeshConstructions } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.js";
import { PolyhedralBoundedSolidTopologyEditing } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.js";

/**
Set of unit cells of a grid. Set operations on it are exact: the volume is
the number of cells, and it is known whether the boundary is a manifold. Two
of them have every kind of contact between faces, edges and vertices. The
solid is built without set operations.
*/
export class CellSolid {
    /** Cells per axis. */
    private static readonly SIZE = 4;

    /** The grid with a layer of empty cells around it. */
    private static readonly PADDED = CellSolid.SIZE + 2;

    private readonly cells = new Array<boolean>(CellSolid.PADDED * CellSolid.PADDED * CellSolid.PADDED).fill(false);

    private static index(x: number, y: number, z: number): number {
        return ((x + 1) * CellSolid.PADDED + y + 1) * CellSolid.PADDED + z + 1;
    }

    public has(x: number, y: number, z: number): boolean {
        return this.cells[CellSolid.index(x, y, z)]!;
    }

    /** Fills or empties the cells from a corner to the opposite one. */
    public set(x0: number, y0: number, z0: number, x1: number, y1: number, z1: number, value: boolean): void {
        let x: number;
        let y: number;
        let z: number;

        for (x = x0; x < x1; x++) {
            for (y = y0; y < y1; y++) {
                for (z = z0; z < z1; z++) {
                    this.cells[CellSolid.index(x, y, z)] = value;
                }
            }
        }
    }

    /** Boxes of 6 numbers each: a corner and the opposite one. */
    public static ofBoxes(...corners: number[]): CellSolid {
        const solid = new CellSolid();
        let i: number;

        for (i = 0; i < corners.length; i += 6) {
            solid.set(
                corners[i]!,
                corners[i + 1]!,
                corners[i + 2]!,
                corners[i + 3]!,
                corners[i + 4]!,
                corners[i + 5]!,
                true,
            );
        }
        return solid;
    }

    public volume(): number {
        return this.cells.filter((cell) => cell).length;
    }

    public combine(other: CellSolid, op: number): CellSolid {
        const result = new CellSolid();
        let i: number;

        for (i = 0; i < this.cells.length; i++) {
            const a = this.cells[i]!;
            const b = other.cells[i]!;
            result.cells[i] =
                op === PolyhedralBoundedSolidModeler.UNION
                    ? a || b
                    : op === PolyhedralBoundedSolidModeler.INTERSECTION
                      ? a && b
                      : a && !b;
        }
        return result;
    }

    /**
    True when around every point of the grid the full cells are connected by
    their faces, and the empty ones too.
    */
    public isManifold(): boolean {
        let x: number;
        let y: number;
        let z: number;

        for (x = 0; x <= CellSolid.SIZE; x++) {
            for (y = 0; y <= CellSolid.SIZE; y++) {
                for (z = 0; z <= CellSolid.SIZE; z++) {
                    const corner = this.cellsAround(x, y, z);
                    if (!CellSolid.isConnected(corner) || !CellSolid.isConnected(~corner & 255)) {
                        return false;
                    }
                }
            }
        }
        return true;
    }

    /** One bit for each of the 8 cells around a point. */
    private cellsAround(x: number, y: number, z: number): number {
        let bits = 0;
        let k: number;

        for (k = 0; k < 8; k++) {
            if (this.has(x - 1 + (k & 1), y - 1 + ((k >> 1) & 1), z - 1 + ((k >> 2) & 1))) {
                bits |= 1 << k;
            }
        }
        return bits;
    }

    private static isConnected(bits: number): boolean {
        let reached = bits & -bits;
        let step: number;
        let k: number;

        for (step = 0; step < 8; step++) {
            for (k = 0; k < 8; k++) {
                if ((reached & (1 << k)) !== 0) {
                    reached |= bits & ((1 << (k ^ 1)) | (1 << (k ^ 2)) | (1 << (k ^ 4)));
                }
            }
        }
        return reached === bits;
    }

    public toSolid(motion: Matrix4x4d): PolyhedralBoundedSolid {
        const points = CellSolid.SIZE + 1;
        const vertexAt = new Array<number>(points * points * points).fill(0);
        const positions = new ArrayList<Vector3Dd>();
        const faces = new ArrayList<number[]>();
        let x: number;
        let y: number;
        let z: number;
        let axis: number;
        let side: number;
        let i: number;

        for (x = 0; x < CellSolid.SIZE; x++) {
            for (y = 0; y < CellSolid.SIZE; y++) {
                for (z = 0; z < CellSolid.SIZE; z++) {
                    for (axis = 0; this.has(x, y, z) && axis < 3; axis++) {
                        for (side = 0; side < 2; side++) {
                            const step = side === 1 ? 1 : -1;
                            if (
                                this.has(
                                    x + (axis === 0 ? step : 0),
                                    y + (axis === 1 ? step : 0),
                                    z + (axis === 2 ? step : 0),
                                )
                            ) {
                                continue;
                            }
                            const face = new Array<number>(4).fill(0);
                            for (i = 0; i < 4; i++) {
                                const p = [x, y, z];
                                p[axis]! += side;
                                p[(axis + 1) % 3]! += i === 1 || i === 2 ? 1 : 0;
                                p[(axis + 2) % 3]! += i >= 2 ? 1 : 0;
                                const key = (p[0]! * points + p[1]!) * points + p[2]!;
                                if (vertexAt[key] === 0) {
                                    positions.add(motion.multiply(new Vector3Dd(p[0]!, p[1]!, p[2]!)));
                                    vertexAt[key] = positions.size();
                                }
                                face[side === 1 ? i : 3 - i] = vertexAt[key]! - 1;
                            }
                            faces.add(face);
                        }
                    }
                }
            }
        }

        const solid = PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(positions, faces)!;
        PolyhedralBoundedSolidTopologyEditing.maximizeFaces(solid);
        return solid;
    }
}
