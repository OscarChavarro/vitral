// Support code shared by the tests of this package and the ones of the classes that use it.
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { PlanarFace } from "vsdk/toolkit/environment/geometry/element/PlanarFace.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";
import type { PrimitiveRayTest } from "vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.js";
import type { SpatialIndex } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.js";
import { SpatialIndexWorkspace } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.js";
import { SpatialQueryMode } from "vsdk/toolkit/environment/geometry/spatialIndex/SpatialQueryMode.js";

// Deterministic generator, so that every run builds the same scene and rays
export class Sequence {
    private state: number;

    public constructor(seed: number) {
        this.state = seed >>> 0;
    }

    public next(): number {
        this.state = (Math.imul(this.state, 1664525) + 1013904223) >>> 0;
        return (this.state >>> 8) / (1 << 24);
    }
}

// A scene of single precision triangles with padded boxes, as an RPK scene
// gives its faces to the index
export class Scene {
    private readonly faces: PlanarFace[] = [];
    private readonly boxes: ArrayList<number> = new ArrayList<number>();

    public add(a: Vector3Dd, b: Vector3Dd, c: Vector3Dd): void {
        this.faces.push(new PlanarFace(3, [a, b, c]));
        const padding = 1e-4;
        const v = [a, b, c];
        const lo = [1e30, 1e30, 1e30];
        const hi = [-1e30, -1e30, -1e30];
        for (let i = 0; i < 3; i++) {
            const q = [v[i]!.x(), v[i]!.y(), v[i]!.z()];
            for (let k = 0; k < 3; k++) {
                lo[k] = q[k]! < lo[k]! ? q[k]! : lo[k]!;
                hi[k] = q[k]! > hi[k]! ? q[k]! : hi[k]!;
            }
        }
        for (let k = 0; k < 3; k++) {
            this.boxes.add(lo[k]! - padding);
        }
        for (let k = 0; k < 3; k++) {
            this.boxes.add(hi[k]! + padding);
        }
    }

    public face(i: number): PlanarFace {
        return this.faces[i]!;
    }

    public size(): number {
        return this.faces.length;
    }

    public getBoxes(): ArrayList<number> {
        return this.boxes;
    }
}

// The exact test of the caller: PlanarFace.rayHit on the single precision
// ray, both sides accepted, with an optional excluded face and the lowest id
// winning ties, as brute force
export class FaceRayTest implements PrimitiveRayTest {
    private readonly scene: Scene;
    private readonly origin: Vector3Dd;
    private readonly direction: Vector3Dd;
    private readonly excluded: number;
    private acceptedPrimitive: number;

    public constructor(inScene: Scene, inOrigin: Vector3Dd, inDirection: Vector3Dd, inExcluded = -1) {
        this.scene = inScene;
        this.origin = inOrigin;
        this.direction = inDirection;
        this.excluded = inExcluded;
        this.acceptedPrimitive = -1;
    }

    public test(primitive: number, minimumT: number, maximumT: number, hitT: number[]): boolean {
        if (primitive === this.excluded) {
            return false;
        }
        const hit = new PlanarFace.RayHit();
        if (!this.scene.face(primitive).rayHit(this.origin, this.direction, true, true, minimumT, maximumT, hit)) {
            return false;
        }
        const t = hit.getDistance();
        if (t === maximumT && this.acceptedPrimitive >= 0 && primitive > this.acceptedPrimitive) {
            return false;
        }
        this.acceptedPrimitive = primitive;
        hitT[0] = t;
        return true;
    }
}

export function affineRay(origin: Vector3Dd, direction: Vector3Dd): Ray {
    return Ray.fromAffine(
        new Vector3Dd(origin.x(), origin.y(), origin.z()),
        new Vector3Dd(direction.x(), direction.y(), direction.z()),
    );
}

export interface Answer {
    hit: boolean;
    primitive: number;
    parameter: number;
}

export function ask(
    index: SpatialIndex,
    scene: Scene,
    origin: Vector3Dd,
    direction: Vector3Dd,
    minimumT: number,
    maximumT: number,
    mode: SpatialQueryMode,
    workspace: SpatialIndexWorkspace,
    excluded = -1,
): Answer {
    const test = new FaceRayTest(scene, origin, direction, excluded);
    const result = index.query(affineRay(origin, direction), minimumT, maximumT, mode, test, workspace);
    return {
        hit: result.hasHit(),
        primitive: result.getPrimitive(),
        parameter: result.hasHit() ? result.getParameter() : 0.0,
    };
}

/** @return origin and direction (C++ output pointers) */
export function randomRay(s: Sequence): [Vector3Dd, Vector3Dd] {
    const origin = new Vector3Dd(-2.0 + 14.0 * s.next(), -2.0 + 14.0 * s.next(), -2.0 + 14.0 * s.next());
    // Not normalized: the index works with the affine parameter of the test
    const direction = new Vector3Dd(-1.0 + 2.0 * s.next(), -1.0 + 2.0 * s.next(), -1.0 + 2.0 * s.next());
    return [origin, direction];
}

/**
The C++ tests run the workers on threads, one shared index, one workspace
and one test per worker; JavaScript has no shared memory threads for these
objects, so the workers run one after the other, each with its own
workspace, over the same interleaved ray assignment.
*/
export function runWorkers(numberOfWorkers: number, body: (w: number) => void): void {
    for (let w = 0; w < numberOfWorkers; w++) {
        body(w);
    }
}
