import type { Vector3Dd } from "../../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PatchMesh } from "../hierarchy/PatchMesh.js";
import { SourcePolygon } from "./SourcePolygon.js";

/**
Merges the patches that have a source level into source polygons
(doc/discontinuityMeshing.md, "Sources"): patches of the same level and
material, coplanar, and connected through shared edges form one polygon.
Its boundary is found by cancelling the edges that two members share in
opposite directions and chaining the rest into loops; the collinear
vertices are removed. When the edges do not chain (a non-conforming
mesh), every member becomes a polygon of its own. Works in patch order, so
the result does not depend on the threads.

Luminaires (decision 15): the emitters (level 1) of one material that
touch each other, through a shared vertex, form a luminaire. A luminaire
made of more than MAXIMUM_POLYGONS_PER_LUMINAIRE source polygons is a
tessellated curved emitter (a sphere, a cylinder): the edges of its facets
are not discontinuities of the true source, and locating the events of its
hundreds of facets would multiply the location work by their number. Its
patches get no source polygon: they cast no discontinuities and their links
are classified by shadow rays. Stateless.
*/
export class SourcePolygonBuilder {
    private static readonly RELATIVE_TOLERANCE = 1.0e-6;
    private static readonly COLLINEAR_SINE = 1.0e-9;
    private static readonly MAXIMUM_POLYGONS_PER_LUMINAIRE = 12;

    private constructor() {}

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static toleranceOf(aRef: PatchMesh, bRef: PatchMesh): number {
        const size = Math.sqrt(aRef.getFace().getArea() + bRef.getFace().getArea());
        return SourcePolygonBuilder.RELATIVE_TOLERANCE * size;
    }

    private static samePoint(a: Vector3Dd, b: Vector3Dd, tolerance: number): boolean {
        return a.distance(b) <= tolerance;
    }

    /// BORROW: `aRef`, `bRef`: valid during the call
    private static mergeable(aRef: PatchMesh, bRef: PatchMesh): boolean {
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const pRef = aRef.getFace();
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const qRef = bRef.getFace();
        if (aRef.getMaterialId() !== bRef.getMaterialId()) {
            return false;
        }
        const tolerance = SourcePolygonBuilder.toleranceOf(aRef, bRef);
        if (pRef.getNormal().dotProduct(qRef.getNormal()) < 1.0 - SourcePolygonBuilder.COLLINEAR_SINE) {
            return false;
        }
        for (let i = 0; i < qRef.getNumberOfVertices(); i++) {
            const distance = pRef.getNormal().dotProduct(qRef.getPosition(i)) + pRef.getPlaneConstant();
            if (Math.abs(distance) > tolerance) {
                return false;
            }
        }
        // A shared edge: two consecutive vertices of p on two vertices of q
        let shared = 0;
        for (let i = 0; i < pRef.getNumberOfVertices(); i++) {
            for (let j = 0; j < qRef.getNumberOfVertices(); j++) {
                if (SourcePolygonBuilder.samePoint(pRef.getPosition(i), qRef.getPosition(j), tolerance)) {
                    shared++;
                }
            }
        }
        return shared >= 2;
    }

    /**
    Same material and a shared vertex
    */
    /// BORROW: `aRef`, `bRef`: valid during the call
    private static touching(aRef: PatchMesh, bRef: PatchMesh): boolean {
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const pRef = aRef.getFace();
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const qRef = bRef.getFace();
        if (aRef.getMaterialId() !== bRef.getMaterialId()) {
            return false;
        }
        const tolerance = SourcePolygonBuilder.toleranceOf(aRef, bRef);
        for (let i = 0; i < pRef.getNumberOfVertices(); i++) {
            for (let j = 0; j < qRef.getNumberOfVertices(); j++) {
                if (SourcePolygonBuilder.samePoint(pRef.getPosition(i), qRef.getPosition(j), tolerance)) {
                    return true;
                }
            }
        }
        return false;
    }

    /// BORROW: `parentRef`: valid during the call
    private static findRoot(parentRef: number[], i: number): number {
        while (parentRef[i] !== i) {
            parentRef[i] = parentRef[parentRef[i]!]!;
            i = parentRef[i]!;
        }
        return i;
    }

    /// BORROW: `verticesRef`, `loopStartsRef`: valid during the call
    private static buildBoundary(
        members: readonly PatchMesh[],
        verticesRef: Vector3Dd[],
        loopStartsRef: number[],
    ): boolean {
        const tolerance = SourcePolygonBuilder.toleranceOf(members[0]!, members[0]!);
        const edgeStart: Vector3Dd[] = [];
        const edgeEnd: Vector3Dd[] = [];
        for (let m = 0; m < members.length; m++) {
            /// BORROW: result of `PatchMesh.getFace`; valid in this function
            const patchRef = members[m]!.getFace();
            const n = patchRef.getNumberOfVertices();
            for (let i = 0; i < n; i++) {
                edgeStart.push(patchRef.getPosition(i));
                edgeEnd.push(patchRef.getPosition((i + 1) % n));
            }
        }
        const numberOfEdges = edgeStart.length;
        const used: number[] = [];
        for (let e = 0; e < numberOfEdges; e++) {
            used.push(0);
        }
        // Cancel the shared edges
        for (let e = 0; e < numberOfEdges; e++) {
            for (let f = e + 1; f < numberOfEdges && used[e] === 0; f++) {
                if (
                    used[f] === 0 &&
                    SourcePolygonBuilder.samePoint(edgeStart[e]!, edgeEnd[f]!, tolerance) &&
                    SourcePolygonBuilder.samePoint(edgeEnd[e]!, edgeStart[f]!, tolerance)
                ) {
                    used[e] = 1;
                    used[f] = 1;
                }
            }
        }
        // Chain the boundary edges into loops
        const loop: Vector3Dd[] = [];
        for (let e = 0; e < numberOfEdges; e++) {
            if (used[e] !== 0) {
                continue;
            }
            loop.length = 0;
            let current = e;
            while (true) {
                used[current] = 1;
                loop.push(edgeStart[current]!);
                if (SourcePolygonBuilder.samePoint(edgeEnd[current]!, loop[0]!, tolerance)) {
                    break;
                }
                let next = -1;
                for (let f = 0; f < numberOfEdges && next < 0; f++) {
                    if (used[f] === 0 && SourcePolygonBuilder.samePoint(edgeStart[f]!, edgeEnd[current]!, tolerance)) {
                        next = f;
                    }
                }
                if (next < 0) {
                    return false;
                }
                current = next;
            }
            // Without the collinear vertices
            const n = loop.length;
            const start = verticesRef.length;
            for (let i = 0; i < n; i++) {
                const previous = loop[(i + n - 1) % n]!;
                const vertex = loop[i]!;
                const next = loop[(i + 1) % n]!;
                const inward = vertex.subtract(previous);
                const outward = next.subtract(vertex);
                if (
                    inward.crossProduct(outward).length() >
                    SourcePolygonBuilder.COLLINEAR_SINE * inward.length() * outward.length()
                ) {
                    verticesRef.push(vertex);
                }
            }
            if (verticesRef.length - start < 3) {
                return false;
            }
            loopStartsRef.push(start);
        }
        return loopStartsRef.length > 0;
    }

    /// BORROW: `sourcesRef`: valid during the call
    private static addPolygon(members: readonly PatchMesh[], level: number, sourcesRef: SourcePolygon[]): void {
        const vertices: Vector3Dd[] = [];
        const loopStarts: number[] = [];
        const memberIndices: number[] = [];
        for (let m = 0; m < members.length; m++) {
            memberIndices.push(members[m]!.getIndex());
        }
        /// BORROW: result of `PatchMesh.getFace`; valid in this function
        const firstRef = members[0]!.getFace();
        if (!SourcePolygonBuilder.buildBoundary(members, vertices, loopStarts)) {
            if (members.length > 1) {
                for (let m = 0; m < members.length; m++) {
                    SourcePolygonBuilder.addPolygon([members[m]!], level, sourcesRef);
                }
                return;
            }
            // A single patch: its own vertices
            vertices.length = 0;
            loopStarts.length = 0;
            loopStarts.push(0);
            for (let i = 0; i < firstRef.getNumberOfVertices(); i++) {
                vertices.push(firstRef.getPosition(i));
            }
        }
        const index = sourcesRef.length;
        sourcesRef.push(
            new SourcePolygon(
                index,
                level,
                firstRef.getNormal(),
                firstRef.getPlaneConstant(),
                vertices,
                loopStarts,
                memberIndices,
            ),
        );
        for (let m = 0; m < members.length; m++) {
            members[m]!.setSourcePolygonIndex(index);
        }
    }

    /**
    Builds the source polygons of levels 1 to maximumLevel from the source
    level of every mesh, and gives every member mesh the index of its polygon
    */
    /// BORROW: `meshesRef`, `sourcesRef`: valid during the call
    public static build(meshesRef: readonly PatchMesh[], maximumLevel: number, sourcesRef: SourcePolygon[]): void {
        const findRoot = SourcePolygonBuilder.findRoot;
        for (let level = 1; level <= maximumLevel; level++) {
            const candidates: PatchMesh[] = [];
            for (let i = 0; i < meshesRef.length; i++) {
                if (meshesRef[i]!.getSourceLevel() === level) {
                    candidates.push(meshesRef[i]!);
                }
            }
            const n = candidates.length;
            const parent: number[] = [];
            for (let i = 0; i < n; i++) {
                parent.push(i);
            }
            for (let i = 0; i < n; i++) {
                for (let j = i + 1; j < n; j++) {
                    if (SourcePolygonBuilder.mergeable(candidates[i]!, candidates[j]!)) {
                        const a = findRoot(parent, i);
                        const b = findRoot(parent, j);
                        if (a !== b) {
                            parent[a < b ? b : a] = a < b ? a : b;
                        }
                    }
                }
            }
            // Luminaires of the emitters, and the number of polygons (groups) of each
            const luminaire: number[] = [];
            const polygonsOfLuminaire: number[] = [];
            for (let i = 0; i < n; i++) {
                luminaire.push(i);
                polygonsOfLuminaire.push(0);
            }
            if (level === 1) {
                for (let i = 0; i < n; i++) {
                    for (let j = i + 1; j < n; j++) {
                        const a = findRoot(luminaire, i);
                        const b = findRoot(luminaire, j);
                        if (a !== b && SourcePolygonBuilder.touching(candidates[i]!, candidates[j]!)) {
                            luminaire[a < b ? b : a] = a < b ? a : b;
                        }
                    }
                }
            }
            for (let i = 0; i < n; i++) {
                if (findRoot(parent, i) === i) {
                    const root = findRoot(luminaire, i);
                    polygonsOfLuminaire[root] = polygonsOfLuminaire[root]! + 1;
                }
            }
            // Groups in the order of their first member
            for (let i = 0; i < n; i++) {
                if (
                    findRoot(parent, i) !== i ||
                    polygonsOfLuminaire[findRoot(luminaire, i)]! > SourcePolygonBuilder.MAXIMUM_POLYGONS_PER_LUMINAIRE
                ) {
                    continue;
                }
                const members: PatchMesh[] = [];
                for (let j = i; j < n; j++) {
                    if (findRoot(parent, j) === i) {
                        members.push(candidates[j]!);
                    }
                }
                SourcePolygonBuilder.addPolygon(members, level, sourcesRef);
            }
        }
    }
}
