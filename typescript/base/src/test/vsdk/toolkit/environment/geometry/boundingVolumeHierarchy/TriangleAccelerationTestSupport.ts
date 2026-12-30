// Support code shared by the tests of this package and the ones of the classes that use it.
import { expect } from "vitest";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import { TriangleAccelerationStructure } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.js";
import { TriangleMesh } from "vsdk/toolkit/environment/geometry/surface/TriangleMesh.js";

// Deterministic pseudo random numbers in [0, 1) (no platform rand()).
export class TriangleAccelerationTestRandom {
    private state: number;
    public constructor(seed: number) {
        this.state = seed;
    }
    public next(): number {
        // Low 31 bits of the C++ unsigned long arithmetic.
        this.state = (Math.imul(this.state, 1103515245) + 12345) & 0x7fffffff;
        return this.state / 2147483648.0;
    }
}

export const addVertex = (positions: number[], x: number, y: number, z: number): void => {
    positions.push(x);
    positions.push(y);
    positions.push(z);
};

export const addTriangle = (indexes: number[], a: number, b: number, c: number): void => {
    indexes.push(a);
    indexes.push(b);
    indexes.push(c);
};

// Triangle soup: overlapping triangles of mixed sizes in [-1, 1]^3.
export const buildSoup = (triangleCount: number, positions: number[], indexes: number[]): void => {
    const random = new TriangleAccelerationTestRandom(7);
    for (let i = 0; i < triangleCount; i++) {
        const cx = random.next() * 2 - 1;
        const cy = random.next() * 2 - 1;
        const cz = random.next() * 2 - 1;
        const size = random.next() < 0.1 ? 0.8 : 0.08;
        for (let k = 0; k < 3; k++) {
            addVertex(
                positions,
                cx + (random.next() - 0.5) * size,
                cy + (random.next() - 0.5) * size,
                cz + (random.next() - 0.5) * size,
            );
        }
        addTriangle(indexes, 3 * i, 3 * i + 1, 3 * i + 2);
    }
};

// Closed height field with shared vertices and edges, and an axis aligned
// flat part (zero thickness boxes) to exercise ties and degenerate slabs.
export const buildGrid = (n: number, positions: number[], indexes: number[]): void => {
    for (let j = 0; j <= n; j++) {
        for (let i = 0; i <= n; i++) {
            const x = (i / n) * 2 - 1;
            const y = (j / n) * 2 - 1;
            const z = x < 0 ? 0.0 : 0.3 * x * y;
            addVertex(positions, x, y, z);
        }
    }
    for (let j = 0; j < n; j++) {
        for (let i = 0; i < n; i++) {
            const a = j * (n + 1) + i;
            addTriangle(indexes, a, a + 1, a + n + 2);
            addTriangle(indexes, a, a + n + 2, a + n + 1);
        }
    }
};

export const randomRay = (random: TriangleAccelerationTestRandom, k: number): Ray => {
    const origin = new Vector3Dd(random.next() * 6 - 3, random.next() * 6 - 3, random.next() * 6 - 3);
    const target = new Vector3Dd(random.next() * 2 - 1, random.next() * 2 - 1, random.next() * 2 - 1);
    let direction = target.subtract(origin).normalized();
    // Some rays exactly parallel to the axes, through vertices and edges.
    if (k % 7 === 0) direction = new Vector3Dd(0, 0, k % 2 === 0 ? -1 : 1);
    if (k % 11 === 0) return new Ray(new Vector3Dd(0, 0, 2), new Vector3Dd(0, 0, -1));
    if (k % 13 === 0) return new Ray(new Vector3Dd(-0.5, 0.25, 2), new Vector3Dd(0, 0, -1));
    return new Ray(origin, direction);
};

/**
C++ assigns the arrays (`mesh.getVertexPositions() = positions`) and leaves
the triangle normals empty, so they are computed on the first intersection;
here the arrays are filled in place and the normals computed right away.
*/
export const assignMeshArrays = (mesh: TriangleMesh, positions: number[], indexes: number[]): void => {
    mesh.initVertexPositionsArray(positions.length / 3);
    mesh.getVertexPositions()!.set(positions);
    mesh.initTriangleArrays(indexes.length / 3);
    mesh.getTriangleIndexes()!.set(indexes);
    mesh.calculateNormals();
};

export const expectVectorEq = (expected: Vector3Dd, actual: Vector3Dd, message: string): void => {
    expect([actual.x(), actual.y(), actual.z()], message).toEqual([expected.x(), expected.y(), expected.z()]);
};

export const expectSameAsBruteForceWith = (
    hierarchy: TriangleAccelerationStructure,
    positions: number[],
    indexes: number[],
    rayCount: number,
): void => {
    hierarchy.build(positions, indexes);
    const random = new TriangleAccelerationTestRandom(11);
    let hits = 0;
    for (let k = 0; k < rayCount; k++) {
        const ray = randomRay(random, k);
        const t0 = [0],
            u0 = [0],
            v0 = [0],
            t1 = [0],
            u1 = [0],
            v1 = [0];
        const tri0 = [-1],
            tri1 = [-1];
        const hit0 = TriangleAccelerationStructure.firstHitBruteForce(ray, positions, indexes, t0, u0, v0, tri0);
        const hit1 = hierarchy.firstHit(ray, positions, indexes, t1, u1, v1, tri1);
        expect(hit1, "ray " + k).toBe(hit0);
        if (hit0) {
            hits++;
            expect(tri1[0], "ray " + k).toBe(tri0[0]);
            expect(t1[0], "ray " + k).toBe(t0[0]);
            expect(u1[0], "ray " + k).toBe(u0[0]);
            expect(v1[0], "ray " + k).toBe(v0[0]);
        }
    }
    expect(hits).toBeGreaterThan(Math.trunc(rayCount / 10));
};
