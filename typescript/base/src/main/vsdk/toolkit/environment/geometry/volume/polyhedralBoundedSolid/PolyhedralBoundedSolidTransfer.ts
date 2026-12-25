import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
import { PolyhedralBoundedSolid } from "./PolyhedralBoundedSolid.js";
import { _PolyhedralBoundedSolidEdge } from "./nodes/_PolyhedralBoundedSolidEdge.js";
import { _PolyhedralBoundedSolidFace } from "./nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidHalfEdge } from "./nodes/_PolyhedralBoundedSolidHalfEdge.js";
import { _PolyhedralBoundedSolidLoop } from "./nodes/_PolyhedralBoundedSolidLoop.js";
import { _PolyhedralBoundedSolidVertex } from "./nodes/_PolyhedralBoundedSolidVertex.js";

/**
A `PolyhedralBoundedSolid` encoded in typed arrays, so it can travel to a
worker by structured clone (which copies data but not classes) and be rebuilt
there with its whole half-edge topology (see `PolyhedralBoundedSolidTransfer`).

Nodes are referenced by their position in their table: vertices, edges,
faces, loops (in the order of their faces) and half-edges (in the order of
their loops); -1 is a null reference.
*/
export interface PolyhedralBoundedSolidDescriptor {
    readonly [key: string]: string | number | boolean | Int32Array | Float64Array;
    /** Always `PolyhedralBoundedSolidTransfer.FORMAT` */
    readonly format: string;
    /** `PolyhedralBoundedSolidTransfer.VERSION` of the encoder */
    readonly version: number;
    readonly maxVertexId: number;
    readonly maxFaceId: number;
    readonly valid: boolean;
    /** Vertices of the vertex list, followed by those only reached from a loop */
    readonly listedVertices: number;
    readonly vertexIds: Int32Array;
    /** x, y and z of each vertex */
    readonly vertexPositions: Float64Array;
    /** Half-edge of each vertex, or -1 */
    readonly vertexEmanatingHalfEdges: Int32Array;
    /** Edges of the edge list, followed by those only reached from a half-edge */
    readonly listedEdges: number;
    readonly edgeIds: Int32Array;
    readonly edgeLeftHalves: Int32Array;
    readonly edgeRightHalves: Int32Array;
    readonly faceIds: Int32Array;
    /** Number of loops of each face */
    readonly faceLoopCounts: Int32Array;
    /** Number of half-edges of each loop */
    readonly loopHalfEdgeCounts: Int32Array;
    /** First half-edge of the boundary of each loop, or -1 */
    readonly loopStartHalfEdges: Int32Array;
    readonly halfEdgeIds: Int32Array;
    readonly halfEdgeVertices: Int32Array;
    /** Parent edge of each half-edge, or -1 */
    readonly halfEdgeEdges: Int32Array;
}

/**
Carries a `PolyhedralBoundedSolid` to another JavaScript realm (a Web Worker or
a Node worker): `encode` writes it in a `PolyhedralBoundedSolidDescriptor` and
`decode` rebuilds it, with new nodes and all their cross references.

It has no Java counterpart: Java threads share the solid itself. The
rebuilt solid is the one `PolyhedralBoundedSolidStructuralCopy.copy` makes
(the same steps, in the same order): vertices, edges, faces, loops and
half-edges with their identifiers, the order of every list, the start
half-edge of every loop, the halves of every edge and the emanating half-edge
of every vertex; the largest vertex and face identifiers and the validation
state. Vertex positions keep their bits. As in the structural copy, the
debugging colors of the nodes are not carried (the rebuilt nodes get the
default ones), and what the solid computes from its nodes (face planes,
bounding box, visibility-query caches) is computed again where it is used.

A structured clone of the object graph of the solid (see `ObjectGraphTransfer`)
would carry the topology too, but as one record per node, field by field;
these flat tables are smaller and faster to encode, compare and decode, and
`sameDescriptor` tells whether a solid changed since it was last sent.
*/
export class PolyhedralBoundedSolidTransfer {
    public static readonly FORMAT = "vitral.PolyhedralBoundedSolid";
    public static readonly VERSION = 1;

    private constructor() {}

    /**
    @param solid solid to encode (not modified)
    @return its descriptor
    */
    public static encode(solid: PolyhedralBoundedSolid): PolyhedralBoundedSolidDescriptor {
        const vertexIndex: Map<_PolyhedralBoundedSolidVertex, number> = new Map();
        const edgeIndex: Map<_PolyhedralBoundedSolidEdge, number> = new Map();
        const halfEdgeIndex: Map<_PolyhedralBoundedSolidHalfEdge, number> = new Map();
        const vertices: _PolyhedralBoundedSolidVertex[] = [];
        const edges: _PolyhedralBoundedSolidEdge[] = [];
        const halfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];
        const faceIds: number[] = [];
        const faceLoopCounts: number[] = [];
        const loopHalfEdgeCounts: number[] = [];
        const loops: _PolyhedralBoundedSolidLoop[] = [];
        let i: number;
        let j: number;
        let k: number;

        for (i = 0; i < solid.getVerticesList().size(); i++) {
            const v = solid.getVerticesList().get(i)!;
            vertexIndex.set(v, vertices.length);
            vertices.push(v);
        }
        const listedVertices: number = vertices.length;
        for (i = 0; i < solid.getEdgesList().size(); i++) {
            const e = solid.getEdgesList().get(i)!;
            edgeIndex.set(e, edges.length);
            edges.push(e);
        }
        const listedEdges: number = edges.length;
        const halfEdgeVertices: number[] = [];
        const halfEdgeEdges: number[] = [];
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const f = solid.getPolygonsList().get(i)!;
            faceIds.push(f.getId());
            faceLoopCounts.push(f.getBoundariesList().size());
            for (j = 0; j < f.getBoundariesList().size(); j++) {
                const l = f.getBoundariesList().get(j)!;
                loops.push(l);
                loopHalfEdgeCounts.push(l.getHalfEdgesList().size());
                for (k = 0; k < l.getHalfEdgesList().size(); k++) {
                    const he = l.getHalfEdgesList().get(k)!;
                    // As `PolyhedralBoundedSolidStructuralCopy.mapVertex` and
                    // `mapEdge`: nodes missing from the lists of the solid
                    // are added after the listed ones, in order of encounter
                    let v: number | undefined = vertexIndex.get(he.getStartingVertex());
                    if (v === undefined) {
                        v = vertices.length;
                        vertexIndex.set(he.getStartingVertex(), v);
                        vertices.push(he.getStartingVertex());
                    }
                    let e = -1;
                    if (he.getParentEdge() !== null) {
                        let index: number | undefined = edgeIndex.get(he.getParentEdge()!);
                        if (index === undefined) {
                            index = edges.length;
                            edgeIndex.set(he.getParentEdge()!, index);
                            edges.push(he.getParentEdge()!);
                        }
                        e = index;
                    }
                    halfEdgeIndex.set(he, halfEdges.length);
                    halfEdges.push(he);
                    halfEdgeVertices.push(v);
                    halfEdgeEdges.push(e);
                }
            }
        }

        const indexOf = (he: _PolyhedralBoundedSolidHalfEdge | null): number =>
            he === null ? -1 : (halfEdgeIndex.get(he) ?? -1);
        const vertexIds = new Int32Array(vertices.length);
        const vertexPositions = new Float64Array(3 * vertices.length);
        const vertexEmanatingHalfEdges = new Int32Array(vertices.length);
        for (i = 0; i < vertices.length; i++) {
            const v = vertices[i]!;
            vertexIds[i] = v.getId();
            vertexPositions[3 * i] = v.getPosition().x();
            vertexPositions[3 * i + 1] = v.getPosition().y();
            vertexPositions[3 * i + 2] = v.getPosition().z();
            vertexEmanatingHalfEdges[i] = indexOf(v.getEmanatingHalfEdge());
        }
        const edgeIds = new Int32Array(edges.length);
        const edgeLeftHalves = new Int32Array(edges.length);
        const edgeRightHalves = new Int32Array(edges.length);
        for (i = 0; i < edges.length; i++) {
            const e = edges[i]!;
            edgeIds[i] = e.getId();
            edgeLeftHalves[i] = indexOf(e.getLeftHalf());
            edgeRightHalves[i] = indexOf(e.getRightHalf());
        }
        const loopStartHalfEdges = new Int32Array(loops.length);
        for (i = 0; i < loops.length; i++) {
            loopStartHalfEdges[i] = indexOf(loops[i]!.getBoundaryStartHalfEdge());
        }
        const halfEdgeIds = new Int32Array(halfEdges.length);
        for (i = 0; i < halfEdges.length; i++) {
            halfEdgeIds[i] = halfEdges[i]!.getId();
        }

        return {
            format: PolyhedralBoundedSolidTransfer.FORMAT,
            version: PolyhedralBoundedSolidTransfer.VERSION,
            maxVertexId: solid.getMaxVertexId(),
            maxFaceId: solid.getMaxFaceId(),
            valid: solid.isValid(),
            listedVertices,
            vertexIds,
            vertexPositions,
            vertexEmanatingHalfEdges,
            listedEdges,
            edgeIds,
            edgeLeftHalves,
            edgeRightHalves,
            faceIds: Int32Array.from(faceIds),
            faceLoopCounts: Int32Array.from(faceLoopCounts),
            loopHalfEdgeCounts: Int32Array.from(loopHalfEdgeCounts),
            loopStartHalfEdges,
            halfEdgeIds,
            halfEdgeVertices: Int32Array.from(halfEdgeVertices),
            halfEdgeEdges: Int32Array.from(halfEdgeEdges),
        };
    }

    /**
    @param descriptor what `encode` wrote, possibly in another realm
    @return a new solid with the encoded topology and geometry
    @throws Error if the descriptor is not of this format and version, or
    its tables do not agree with each other
    */
    public static decode(descriptor: PolyhedralBoundedSolidDescriptor): PolyhedralBoundedSolid {
        PolyhedralBoundedSolidTransfer.check(descriptor);
        const target = new PolyhedralBoundedSolid();
        const vertices: _PolyhedralBoundedSolidVertex[] = [];
        const edges: _PolyhedralBoundedSolidEdge[] = [];
        const halfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];
        const loops: _PolyhedralBoundedSolidLoop[] = [];
        const positions: Float64Array = descriptor.vertexPositions;
        let i: number;
        let j: number;
        let k: number;

        // The listed nodes first, as the structural copy creates them before
        // walking the faces; a node constructor appends it to its list
        const vertexAt = (index: number): _PolyhedralBoundedSolidVertex => {
            while (vertices.length <= index) {
                const n: number = vertices.length;
                vertices.push(
                    new _PolyhedralBoundedSolidVertex(
                        target,
                        new Vector3Dd(positions[3 * n]!, positions[3 * n + 1]!, positions[3 * n + 2]!),
                        descriptor.vertexIds[n]!,
                    ),
                );
            }
            return vertices[index]!;
        };
        const edgeAt = (index: number): _PolyhedralBoundedSolidEdge => {
            while (edges.length <= index) {
                const c = new _PolyhedralBoundedSolidEdge(target);
                c.setId(descriptor.edgeIds[edges.length]!);
                edges.push(c);
            }
            return edges[index]!;
        };
        if (descriptor.listedVertices > 0) {
            vertexAt(descriptor.listedVertices - 1);
        }
        if (descriptor.listedEdges > 0) {
            edgeAt(descriptor.listedEdges - 1);
        }

        let loopIndex = 0;
        let halfEdgeIndex = 0;
        for (i = 0; i < descriptor.faceIds.length; i++) {
            const cf = new _PolyhedralBoundedSolidFace(target, descriptor.faceIds[i]!);
            for (j = 0; j < descriptor.faceLoopCounts[i]!; j++) {
                const cl = new _PolyhedralBoundedSolidLoop(cf);
                loops.push(cl);
                for (k = 0; k < descriptor.loopHalfEdgeCounts[loopIndex]!; k++) {
                    const ch = new _PolyhedralBoundedSolidHalfEdge(
                        vertexAt(descriptor.halfEdgeVertices[halfEdgeIndex]!),
                        cl,
                        target,
                    );
                    ch.setId(descriptor.halfEdgeIds[halfEdgeIndex]!);
                    const e: number = descriptor.halfEdgeEdges[halfEdgeIndex]!;
                    ch.setParentEdge(e < 0 ? null : edgeAt(e));
                    cl.getHalfEdgesList().add(ch);
                    halfEdges.push(ch);
                    halfEdgeIndex++;
                }
                const start: number = descriptor.loopStartHalfEdges[loopIndex]!;
                cl.setBoundaryStartHalfEdge(start < 0 ? null : halfEdges[start]!);
                loopIndex++;
            }
        }
        const halfEdgeAt = (index: number): _PolyhedralBoundedSolidHalfEdge | null =>
            index < 0 ? null : halfEdges[index]!;
        for (i = 0; i < edges.length; i++) {
            edges[i]!.setRightHalf(halfEdgeAt(descriptor.edgeRightHalves[i]!));
            edges[i]!.setLeftHalf(halfEdgeAt(descriptor.edgeLeftHalves[i]!));
        }
        for (i = 0; i < vertices.length; i++) {
            vertices[i]!.setEmanatingHalfEdge(halfEdgeAt(descriptor.vertexEmanatingHalfEdges[i]!));
        }
        target.setMaxVertexId(descriptor.maxVertexId);
        target.setMaxFaceId(descriptor.maxFaceId);
        target.setValidationState(descriptor.valid);
        return target;
    }

    /**
    @return true if both descriptors encode the same solid: the same nodes,
    references, identifiers and position bits (so a solid encoded again tells
    whether it changed since it was sent)
    */
    public static sameDescriptor(a: PolyhedralBoundedSolidDescriptor, b: PolyhedralBoundedSolidDescriptor): boolean {
        const keys: string[] = Object.keys(a);
        if (keys.length !== Object.keys(b).length) {
            return false;
        }
        for (const key of keys) {
            const x = a[key];
            const y = b[key];
            if (x instanceof Float64Array || x instanceof Int32Array) {
                if (!PolyhedralBoundedSolidTransfer.sameBits(x, y)) {
                    return false;
                }
            } else if (x !== y) {
                return false;
            }
        }
        return true;
    }

    private static sameBits(x: Float64Array | Int32Array, y: unknown): boolean {
        if (!(y instanceof Float64Array || y instanceof Int32Array) || x.constructor !== y.constructor) {
            return false;
        }
        if (x.length !== y.length) {
            return false;
        }
        // Compared as integers: positions keep their bits (-0, NaN payloads)
        const a = new Int32Array(x.buffer, x.byteOffset, x.byteLength / 4);
        const b = new Int32Array(y.buffer, y.byteOffset, y.byteLength / 4);
        for (let i = 0; i < a.length; i++) {
            if (a[i] !== b[i]) {
                return false;
            }
        }
        return true;
    }

    private static check(descriptor: PolyhedralBoundedSolidDescriptor): void {
        if (
            descriptor === null ||
            typeof descriptor !== "object" ||
            descriptor.format !== PolyhedralBoundedSolidTransfer.FORMAT ||
            descriptor.version !== PolyhedralBoundedSolidTransfer.VERSION
        ) {
            throw new Error(
                "Not a " +
                    PolyhedralBoundedSolidTransfer.FORMAT +
                    " descriptor of version " +
                    PolyhedralBoundedSolidTransfer.VERSION,
            );
        }
        const vertices: number = descriptor.vertexIds.length;
        const edges: number = descriptor.edgeIds.length;
        const halfEdges: number = descriptor.halfEdgeIds.length;
        let loops = 0;
        let counted = 0;
        for (let i = 0; i < descriptor.faceLoopCounts.length; i++) {
            loops += descriptor.faceLoopCounts[i]!;
        }
        for (let i = 0; i < descriptor.loopHalfEdgeCounts.length; i++) {
            counted += descriptor.loopHalfEdgeCounts[i]!;
        }
        const inRange = (table: Int32Array, size: number): boolean => table.every((v) => v >= -1 && v < size);
        if (
            descriptor.faceLoopCounts.length !== descriptor.faceIds.length ||
            descriptor.loopHalfEdgeCounts.length !== loops ||
            descriptor.loopStartHalfEdges.length !== loops ||
            counted !== halfEdges ||
            descriptor.halfEdgeVertices.length !== halfEdges ||
            descriptor.halfEdgeEdges.length !== halfEdges ||
            descriptor.vertexPositions.length !== 3 * vertices ||
            descriptor.vertexEmanatingHalfEdges.length !== vertices ||
            descriptor.edgeLeftHalves.length !== edges ||
            descriptor.edgeRightHalves.length !== edges ||
            descriptor.listedVertices > vertices ||
            descriptor.listedEdges > edges ||
            !descriptor.halfEdgeVertices.every((v) => v >= 0 && v < vertices) ||
            !inRange(descriptor.halfEdgeEdges, edges) ||
            !inRange(descriptor.loopStartHalfEdges, halfEdges) ||
            !inRange(descriptor.edgeLeftHalves, halfEdges) ||
            !inRange(descriptor.edgeRightHalves, halfEdges) ||
            !inRange(descriptor.vertexEmanatingHalfEdges, halfEdges)
        ) {
            throw new Error("Inconsistent " + PolyhedralBoundedSolidTransfer.FORMAT + " descriptor");
        }
    }
}
