import type { Vector3Dd } from "../../../../../common/linealAlgebra/Vector3Dd.js";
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

    private static toleranceOf(a: PatchMesh, b: PatchMesh): number {
        const size = Math.sqrt(a.getFace().getArea() + b.getFace().getArea());
        return SourcePolygonBuilder.RELATIVE_TOLERANCE * size;
    }

    private static samePoint(a: Vector3Dd, b: Vector3Dd, tolerance: number): boolean {
        return a.distance(b) <= tolerance;
    }

    private static mergeable(a: PatchMesh, b: PatchMesh): boolean {
        const p = a.getFace();
        const q = b.getFace();
        if (a.getMaterialId() !== b.getMaterialId()) {
            return false;
        }
        const tolerance = SourcePolygonBuilder.toleranceOf(a, b);
        if (p.getNormal().dotProduct(q.getNormal()) < 1.0 - SourcePolygonBuilder.COLLINEAR_SINE) {
            return false;
        }
        for (let i = 0; i < q.getNumberOfVertices(); i++) {
            const distance = p.getNormal().dotProduct(q.getPosition(i)) + p.getPlaneConstant();
            if (Math.abs(distance) > tolerance) {
                return false;
            }
        }
        // A shared edge: two consecutive vertices of p on two vertices of q
        let shared = 0;
        for (let i = 0; i < p.getNumberOfVertices(); i++) {
            for (let j = 0; j < q.getNumberOfVertices(); j++) {
                if (SourcePolygonBuilder.samePoint(p.getPosition(i), q.getPosition(j), tolerance)) {
                    shared++;
                }
            }
        }
        return shared >= 2;
    }

    /**
    Same material and a shared vertex
    */
    private static touching(a: PatchMesh, b: PatchMesh): boolean {
        const p = a.getFace();
        const q = b.getFace();
        if (a.getMaterialId() !== b.getMaterialId()) {
            return false;
        }
        const tolerance = SourcePolygonBuilder.toleranceOf(a, b);
        for (let i = 0; i < p.getNumberOfVertices(); i++) {
            for (let j = 0; j < q.getNumberOfVertices(); j++) {
                if (SourcePolygonBuilder.samePoint(p.getPosition(i), q.getPosition(j), tolerance)) {
                    return true;
                }
            }
        }
        return false;
    }

    private static findRoot(parent: number[], i: number): number {
        while (parent[i] !== i) {
            parent[i] = parent[parent[i]!]!;
            i = parent[i]!;
        }
        return i;
    }

    private static buildBoundary(members: readonly PatchMesh[], vertices: Vector3Dd[], loopStarts: number[]): boolean {
        const tolerance = SourcePolygonBuilder.toleranceOf(members[0]!, members[0]!);
        const edgeStart: Vector3Dd[] = [];
        const edgeEnd: Vector3Dd[] = [];
        for (let m = 0; m < members.length; m++) {
            const patch = members[m]!.getFace();
            const n = patch.getNumberOfVertices();
            for (let i = 0; i < n; i++) {
                edgeStart.push(patch.getPosition(i));
                edgeEnd.push(patch.getPosition((i + 1) % n));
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
            const start = vertices.length;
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
                    vertices.push(vertex);
                }
            }
            if (vertices.length - start < 3) {
                return false;
            }
            loopStarts.push(start);
        }
        return loopStarts.length > 0;
    }

    private static addPolygon(members: readonly PatchMesh[], level: number, sources: SourcePolygon[]): void {
        const vertices: Vector3Dd[] = [];
        const loopStarts: number[] = [];
        const memberIndices: number[] = [];
        for (let m = 0; m < members.length; m++) {
            memberIndices.push(members[m]!.getIndex());
        }
        const first = members[0]!.getFace();
        if (!SourcePolygonBuilder.buildBoundary(members, vertices, loopStarts)) {
            if (members.length > 1) {
                for (let m = 0; m < members.length; m++) {
                    SourcePolygonBuilder.addPolygon([members[m]!], level, sources);
                }
                return;
            }
            // A single patch: its own vertices
            vertices.length = 0;
            loopStarts.length = 0;
            loopStarts.push(0);
            for (let i = 0; i < first.getNumberOfVertices(); i++) {
                vertices.push(first.getPosition(i));
            }
        }
        const index = sources.length;
        sources.push(
            new SourcePolygon(
                index,
                level,
                first.getNormal(),
                first.getPlaneConstant(),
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
    public static build(meshes: readonly PatchMesh[], maximumLevel: number, sources: SourcePolygon[]): void {
        const findRoot = SourcePolygonBuilder.findRoot;
        for (let level = 1; level <= maximumLevel; level++) {
            const candidates: PatchMesh[] = [];
            for (let i = 0; i < meshes.length; i++) {
                if (meshes[i]!.getSourceLevel() === level) {
                    candidates.push(meshes[i]!);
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
                SourcePolygonBuilder.addPolygon(members, level, sources);
            }
        }
    }
}
