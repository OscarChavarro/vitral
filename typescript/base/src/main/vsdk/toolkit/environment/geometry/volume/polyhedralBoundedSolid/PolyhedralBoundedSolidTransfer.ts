import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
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
    @param solidRef solid to encode (not modified)
    @return its descriptor
    */
    /// BORROW: `solidRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static encode(solidRef: PolyhedralBoundedSolid): PolyhedralBoundedSolidDescriptor {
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

        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vRef = solidRef.getVerticesList().get(i)!;
            vertexIndex.set(vRef, vertices.length);
            vertices.push(vRef);
        }
        const listedVertices: number = vertices.length;
        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const eRef = solidRef.getEdgesList().get(i)!;
            edgeIndex.set(eRef, edges.length);
            edges.push(eRef);
        }
        const listedEdges: number = edges.length;
        const halfEdgeVertices: number[] = [];
        const halfEdgeEdges: number[] = [];
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const fRef = solidRef.getPolygonsList().get(i)!;
            faceIds.push(fRef.getId());
            faceLoopCounts.push(fRef.getBoundariesList().size());
            for (j = 0; j < fRef.getBoundariesList().size(); j++) {
                /// BORROW: result of `CircularArrayList.get`; valid in this function
                const lRef = fRef.getBoundariesList().get(j)!;
                loops.push(lRef);
                loopHalfEdgeCounts.push(lRef.getHalfEdgesList().size());
                for (k = 0; k < lRef.getHalfEdgesList().size(); k++) {
                    /// BORROW: result of `CircularArrayList.get`; valid in this function
                    const heRef = lRef.getHalfEdgesList().get(k)!;
                    // As `PolyhedralBoundedSolidStructuralCopy.mapVertex` and
                    // `mapEdge`: nodes missing from the lists of the solid
                    // are added after the listed ones, in order of encounter
                    let v: number | undefined = vertexIndex.get(heRef.getStartingVertex());
                    if (v === undefined) {
                        v = vertices.length;
                        vertexIndex.set(heRef.getStartingVertex(), v);
                        vertices.push(heRef.getStartingVertex());
                    }
                    let e = -1;
                    if (heRef.getParentEdge() !== null) {
                        let index: number | undefined = edgeIndex.get(heRef.getParentEdge()!);
                        if (index === undefined) {
                            index = edges.length;
                            edgeIndex.set(heRef.getParentEdge()!, index);
                            edges.push(heRef.getParentEdge()!);
                        }
                        e = index;
                    }
                    halfEdgeIndex.set(heRef, halfEdges.length);
                    halfEdges.push(heRef);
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
            /// BORROW: element of `vertices`; valid in this function
            const vRef = vertices[i]!;
            vertexIds[i] = vRef.getId();
            vertexPositions[3 * i] = vRef.getPosition().x();
            vertexPositions[3 * i + 1] = vRef.getPosition().y();
            vertexPositions[3 * i + 2] = vRef.getPosition().z();
            vertexEmanatingHalfEdges[i] = indexOf(vRef.getEmanatingHalfEdge());
        }
        const edgeIds = new Int32Array(edges.length);
        const edgeLeftHalves = new Int32Array(edges.length);
        const edgeRightHalves = new Int32Array(edges.length);
        for (i = 0; i < edges.length; i++) {
            /// BORROW: element of `edges`; valid in this function
            const eRef = edges[i]!;
            edgeIds[i] = eRef.getId();
            edgeLeftHalves[i] = indexOf(eRef.getLeftHalf());
            edgeRightHalves[i] = indexOf(eRef.getRightHalf());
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
            maxVertexId: solidRef.getMaxVertexId(),
            maxFaceId: solidRef.getMaxFaceId(),
            valid: solidRef.isValid(),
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
    @param descriptorRef what `encode` wrote, possibly in another realm
    @return a new solid with the encoded topology and geometry
    @throws Error if the descriptor is not of this format and version, or
    its tables do not agree with each other
    */
    /// BORROW: `descriptorRef`: valid during the call
    /// OWN (return): new object; the caller owns it
    public static decode(descriptorRef: PolyhedralBoundedSolidDescriptor): PolyhedralBoundedSolid {
        PolyhedralBoundedSolidTransfer.check(descriptorRef);
        /// OWN: returned to the caller
        const target = new PolyhedralBoundedSolid();
        const vertices: _PolyhedralBoundedSolidVertex[] = [];
        const edges: _PolyhedralBoundedSolidEdge[] = [];
        const halfEdges: _PolyhedralBoundedSolidHalfEdge[] = [];
        const loops: _PolyhedralBoundedSolidLoop[] = [];
        const positions: Float64Array = descriptorRef.vertexPositions;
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
                        descriptorRef.vertexIds[n]!,
                    ),
                );
            }
            return vertices[index]!;
        };
        const edgeAt = (index: number): _PolyhedralBoundedSolidEdge => {
            while (edges.length <= index) {
                /// OWN: handed to list `edges`
                const c = new _PolyhedralBoundedSolidEdge(target);
                c.setId(descriptorRef.edgeIds[edges.length]!);
                edges.push(c);
            }
            return edges[index]!;
        };
        if (descriptorRef.listedVertices > 0) {
            vertexAt(descriptorRef.listedVertices - 1);
        }
        if (descriptorRef.listedEdges > 0) {
            edgeAt(descriptorRef.listedEdges - 1);
        }

        let loopIndex = 0;
        let halfEdgeIndex = 0;
        for (i = 0; i < descriptorRef.faceIds.length; i++) {
            /// OWN: released at the end of this function
            const cf = new _PolyhedralBoundedSolidFace(target, descriptorRef.faceIds[i]!);
            for (j = 0; j < descriptorRef.faceLoopCounts[i]!; j++) {
                /// OWN: handed to list `loops`
                const cl = new _PolyhedralBoundedSolidLoop(cf);
                loops.push(cl);
                for (k = 0; k < descriptorRef.loopHalfEdgeCounts[loopIndex]!; k++) {
                    /// OWN: handed to list `halfEdges`
                    const ch = new _PolyhedralBoundedSolidHalfEdge(
                        vertexAt(descriptorRef.halfEdgeVertices[halfEdgeIndex]!),
                        cl,
                        target,
                    );
                    ch.setId(descriptorRef.halfEdgeIds[halfEdgeIndex]!);
                    const e: number = descriptorRef.halfEdgeEdges[halfEdgeIndex]!;
                    ch.setParentEdge(e < 0 ? null : edgeAt(e));
                    cl.getHalfEdgesList().add(ch);
                    halfEdges.push(ch);
                    halfEdgeIndex++;
                }
                const start: number = descriptorRef.loopStartHalfEdges[loopIndex]!;
                cl.setBoundaryStartHalfEdge(start < 0 ? null : halfEdges[start]!);
                loopIndex++;
            }
        }
        const halfEdgeAt = (index: number): _PolyhedralBoundedSolidHalfEdge | null =>
            index < 0 ? null : halfEdges[index]!;
        for (i = 0; i < edges.length; i++) {
            edges[i]!.setRightHalf(halfEdgeAt(descriptorRef.edgeRightHalves[i]!));
            edges[i]!.setLeftHalf(halfEdgeAt(descriptorRef.edgeLeftHalves[i]!));
        }
        for (i = 0; i < vertices.length; i++) {
            vertices[i]!.setEmanatingHalfEdge(halfEdgeAt(descriptorRef.vertexEmanatingHalfEdges[i]!));
        }
        target.setMaxVertexId(descriptorRef.maxVertexId);
        target.setMaxFaceId(descriptorRef.maxFaceId);
        target.setValidationState(descriptorRef.valid);
        return target;
    }

    /**
    @return true if both descriptors encode the same solid: the same nodes,
    references, identifiers and position bits (so a solid encoded again tells
    whether it changed since it was sent)
    */
    /// BORROW: `aRef`, `bRef`: valid during the call
    public static sameDescriptor(
        aRef: PolyhedralBoundedSolidDescriptor,
        bRef: PolyhedralBoundedSolidDescriptor,
    ): boolean {
        const keys: string[] = Object.keys(aRef);
        if (keys.length !== Object.keys(bRef).length) {
            return false;
        }
        for (const key of keys) {
            const x = aRef[key];
            const y = bRef[key];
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

    /// BORROW: `descriptorRef`: valid during the call
    private static check(descriptorRef: PolyhedralBoundedSolidDescriptor): void {
        if (
            descriptorRef === null ||
            typeof descriptorRef !== "object" ||
            descriptorRef.format !== PolyhedralBoundedSolidTransfer.FORMAT ||
            descriptorRef.version !== PolyhedralBoundedSolidTransfer.VERSION
        ) {
            throw new Error(
                "Not a " +
                    PolyhedralBoundedSolidTransfer.FORMAT +
                    " descriptor of version " +
                    PolyhedralBoundedSolidTransfer.VERSION,
            );
        }
        const vertices: number = descriptorRef.vertexIds.length;
        const edges: number = descriptorRef.edgeIds.length;
        const halfEdges: number = descriptorRef.halfEdgeIds.length;
        let loops = 0;
        let counted = 0;
        for (let i = 0; i < descriptorRef.faceLoopCounts.length; i++) {
            loops += descriptorRef.faceLoopCounts[i]!;
        }
        for (let i = 0; i < descriptorRef.loopHalfEdgeCounts.length; i++) {
            counted += descriptorRef.loopHalfEdgeCounts[i]!;
        }
        const inRange = (table: Int32Array, size: number): boolean => table.every((v) => v >= -1 && v < size);
        if (
            descriptorRef.faceLoopCounts.length !== descriptorRef.faceIds.length ||
            descriptorRef.loopHalfEdgeCounts.length !== loops ||
            descriptorRef.loopStartHalfEdges.length !== loops ||
            counted !== halfEdges ||
            descriptorRef.halfEdgeVertices.length !== halfEdges ||
            descriptorRef.halfEdgeEdges.length !== halfEdges ||
            descriptorRef.vertexPositions.length !== 3 * vertices ||
            descriptorRef.vertexEmanatingHalfEdges.length !== vertices ||
            descriptorRef.edgeLeftHalves.length !== edges ||
            descriptorRef.edgeRightHalves.length !== edges ||
            descriptorRef.listedVertices > vertices ||
            descriptorRef.listedEdges > edges ||
            !descriptorRef.halfEdgeVertices.every((v) => v >= 0 && v < vertices) ||
            !inRange(descriptorRef.halfEdgeEdges, edges) ||
            !inRange(descriptorRef.loopStartHalfEdges, halfEdges) ||
            !inRange(descriptorRef.edgeLeftHalves, halfEdges) ||
            !inRange(descriptorRef.edgeRightHalves, halfEdges) ||
            !inRange(descriptorRef.vertexEmanatingHalfEdges, halfEdges)
        ) {
            throw new Error("Inconsistent " + PolyhedralBoundedSolidTransfer.FORMAT + " descriptor");
        }
    }
}
