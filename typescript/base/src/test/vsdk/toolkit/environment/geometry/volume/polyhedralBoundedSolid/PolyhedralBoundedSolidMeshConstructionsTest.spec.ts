import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { PolyhedralBoundedSolidMeshConstructions } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.js";
import { PolyhedralBoundedSolidTopologySummary } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";

/**
Solids built from polygon meshes: with handles, with several shells, and the
meshes which are not a closed oriented surface.
*/
const SIZE = 8;

function nodeOf(x: number, y: number, z: number): number {
    return x + SIZE * (y + SIZE * z);
}

function createNodes(): ArrayList<Vector3Dd> {
    const nodes = new ArrayList<Vector3Dd>();
    for (let z = 0; z < SIZE; z++) {
        for (let y = 0; y < SIZE; y++) {
            for (let x = 0; x < SIZE; x++) {
                nodes.add(new Vector3Dd(x, y, z));
            }
        }
    }
    return nodes;
}

function polygonOf(a: number, b: number, c: number, d: number): number[] {
    return [a, b, c, d];
}

function triangleOf(a: number, b: number, c: number): number[] {
    return [a, b, c];
}

// The cells are characters of rows (x) of layers (y), one after another in z
function isFull(cells: string, nx: number, ny: number, nz: number, x: number, y: number, z: number): boolean {
    if (x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz) {
        return false;
    }
    return cells.charAt(x + nx * (y + ny * z)) === "#";
}

// The squares between the full cells and the empty ones
function boundaryOf(cells: string, nx: number, ny: number, nz: number): ArrayList<number[]> {
    const faces = new ArrayList<number[]>();
    for (let z = 0; z < nz; z++) {
        for (let y = 0; y < ny; y++) {
            for (let x = 0; x < nx; x++) {
                if (!isFull(cells, nx, ny, nz, x, y, z)) {
                    continue;
                }
                if (!isFull(cells, nx, ny, nz, x - 1, y, z)) {
                    faces.add(
                        polygonOf(nodeOf(x, y, z), nodeOf(x, y, z + 1), nodeOf(x, y + 1, z + 1), nodeOf(x, y + 1, z)),
                    );
                }
                if (!isFull(cells, nx, ny, nz, x + 1, y, z)) {
                    faces.add(
                        polygonOf(
                            nodeOf(x + 1, y, z),
                            nodeOf(x + 1, y + 1, z),
                            nodeOf(x + 1, y + 1, z + 1),
                            nodeOf(x + 1, y, z + 1),
                        ),
                    );
                }
                if (!isFull(cells, nx, ny, nz, x, y - 1, z)) {
                    faces.add(
                        polygonOf(nodeOf(x, y, z), nodeOf(x + 1, y, z), nodeOf(x + 1, y, z + 1), nodeOf(x, y, z + 1)),
                    );
                }
                if (!isFull(cells, nx, ny, nz, x, y + 1, z)) {
                    faces.add(
                        polygonOf(
                            nodeOf(x, y + 1, z),
                            nodeOf(x, y + 1, z + 1),
                            nodeOf(x + 1, y + 1, z + 1),
                            nodeOf(x + 1, y + 1, z),
                        ),
                    );
                }
                if (!isFull(cells, nx, ny, nz, x, y, z - 1)) {
                    faces.add(
                        polygonOf(nodeOf(x, y, z), nodeOf(x, y + 1, z), nodeOf(x + 1, y + 1, z), nodeOf(x + 1, y, z)),
                    );
                }
                if (!isFull(cells, nx, ny, nz, x, y, z + 1)) {
                    faces.add(
                        polygonOf(
                            nodeOf(x, y, z + 1),
                            nodeOf(x + 1, y, z + 1),
                            nodeOf(x + 1, y + 1, z + 1),
                            nodeOf(x, y + 1, z + 1),
                        ),
                    );
                }
            }
        }
    }
    return faces;
}

// The Euler characteristic of a surface is 2 for each shell, less 2 for each handle
function expectSolid(cells: string, nx: number, ny: number, nz: number, shells: number, handles: number): void {
    const nodes = createNodes();
    const faces = boundaryOf(cells, nx, ny, nz);
    const solid = PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces);
    const summary = PolyhedralBoundedSolidTopologySummary.from(solid);

    expect(solid!.getPolygonsList().size()).toBe(faces.size());
    expect(solid!.getEdgesList().size()).toBe(2 * faces.size());
    expect(summary.getShellCount()).toBe(shells);
    expect(summary.getAdjustedEulerCharacteristic()).toBe(2 * shells - 2 * handles);
    expect(summary.hasUniversalContradiction()).toBe(false);
    expect(PolyhedralBoundedSolidValidationEngine.validateStrict(solid!)).toBe(true);
}

function expectRejected(faces: ArrayList<number[]>): void {
    const nodes = createNodes();
    expect(() => PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces)).toThrow(
        IllegalArgumentException,
    );
}

describe("PolyhedralBoundedSolidMeshConstructionsTest", () => {
    it("given_meshesWithHandles_when_built_then_theTopologyIsTheOneOfTheMesh", () => {
        // One cell, a ring, two holes, four holes, and the edges of a cube
        expectSolid("#", 1, 1, 1, 1, 0);
        expectSolid("####.####", 3, 3, 1, 1, 1);
        expectSolid("######.#.######", 5, 3, 1, 1, 2);
        expectSolid("######.#.#######.#.######", 5, 5, 1, 1, 4);
        expectSolid("####.#####.#...#.#####.####", 3, 3, 3, 1, 5);
    });

    it("given_ringsAlongTheOtherAxes_when_built_then_theTopologyIsTheSame", () => {
        expectSolid("####.####", 3, 1, 3, 1, 1);
        expectSolid("####.####", 1, 3, 3, 1, 1);
        expectSolid("######.#.#######.#.######", 5, 1, 5, 1, 4);
        expectSolid("######.#.#######.#.######", 1, 5, 5, 1, 4);
    });

    it("given_severalComponents_when_built_then_eachOneIsAShell", () => {
        // Two cells apart, and a closed cavity inside a cube
        expectSolid("#.#", 3, 1, 1, 2, 0);
        expectSolid("#############.#############", 3, 3, 3, 2, 0);
    });

    it("given_noFaces_when_built_then_thereIsNoSolid", () => {
        const nodes = createNodes();
        const faces = new ArrayList<number[]>();
        expect(PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(nodes, faces)).toBeNull();
    });

    it("given_meshesWhichAreNotAClosedSurface_when_built_then_areRejected", () => {
        // 1. Arrange
        const open = boundaryOf("#", 1, 1, 1);
        open.remove(open.size() - 1);
        const repeatedFace = boundaryOf("#", 1, 1, 1);
        repeatedFace.add(repeatedFace.get(0));
        const twoVertices = boundaryOf("#", 1, 1, 1);
        twoVertices.add([0, 1]);
        const repeatedVertex = new ArrayList<number[]>();
        repeatedVertex.add(triangleOf(0, 0, 1));
        const unknownVertex = new ArrayList<number[]>();
        unknownVertex.add(triangleOf(-1, 0, 1));
        const vertexTooLarge = new ArrayList<number[]>();
        vertexTooLarge.add(triangleOf(SIZE * SIZE * SIZE, 0, 1));

        // Action / Assert
        expectRejected(open);
        expectRejected(repeatedFace);
        expectRejected(twoVertices);
        expectRejected(repeatedVertex);
        expectRejected(unknownVertex);
        expectRejected(vertexTooLarge);
    });
});
