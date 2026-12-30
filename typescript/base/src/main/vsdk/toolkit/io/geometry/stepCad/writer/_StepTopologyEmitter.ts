import { IllegalStateException } from "../../../../../../java/lang/IllegalStateException.js";
import { NullPointerException } from "../../../../../../java/lang/NullPointerException.js";
import { Vector3Dd } from "../../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import type { _PolyhedralBoundedSolidEdge } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.js";
import type { _PolyhedralBoundedSolidFace } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import type { _PolyhedralBoundedSolidHalfEdge } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.js";
import type { _PolyhedralBoundedSolidLoop } from "../../../../environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.js";
import type { StepLengthUnit } from "../StepLengthUnit.js";
import { _StepEntityBuffer } from "./_StepEntityBuffer.js";
import type { _StepGeometryEmitter } from "./_StepGeometryEmitter.js";

const refList = _StepEntityBuffer.refList;
const escape = _StepEntityBuffer.escape;

/**
Maps the Mantyla half-edge data structure of [MANT1988].10.2.1 onto the
ISO 10303-21 boundary representation entities:

  - _PolyhedralBoundedSolidVertex   -> CARTESIAN_POINT + VERTEX_POINT
  - _PolyhedralBoundedSolidEdge     -> EDGE_CURVE (LINE + VECTOR + DIRECTION)
  - _PolyhedralBoundedSolidHalfEdge -> ORIENTED_EDGE
  - _PolyhedralBoundedSolidLoop     -> EDGE_LOOP
  - _PolyhedralBoundedSolidFace     -> ADVANCED_FACE on PLANE, with one
                                       FACE_OUTER_BOUND and zero or more
                                       FACE_BOUND for inner rings
  - PolyhedralBoundedSolid          -> CLOSED_SHELL -> MANIFOLD_SOLID_BREP

Orientation invariants:
  - Canonical EDGE_CURVE direction goes from the starting vertex of the
    edge's right half-edge to the starting vertex of its left half-edge.
  - ORIENTED_EDGE on the right half-edge gets .T.; on the left half-edge,
    .F.
  - ADVANCED_FACE is emitted with same_sense .T. because the face plane
    normal is computed from the same loop using Newell's method, hence
    plane and face normals agree by construction.

This is an internal collaborator of `StepWriter`. Java's
`HashMap<Integer, Integer>` maps are `Map<number, number>`; a missing key
read into an `int` is Java's unboxing `NullPointerException`.
*/
export class _StepTopologyEmitter {
    /// BORROW: buffer of the writer; must outlive this emitter
    private readonly bufferRef: _StepEntityBuffer;
    /// BORROW: emitter of the writer; must outlive this one
    private readonly geometryRef: _StepGeometryEmitter;
    private readonly scale: number;

    private readonly vertexPointByVertexId: Map<number, number>;
    private readonly cartesianPointByVertexId: Map<number, number>;
    private readonly edgeCurveByEdgeId: Map<number, number>;

    /// BORROW: `bufferRef`: kept in attribute `bufferRef`
    /// BORROW: `geometryRef`: kept in attribute `geometryRef`
    public constructor(bufferRef: _StepEntityBuffer, geometryRef: _StepGeometryEmitter, lengthUnit: StepLengthUnit) {
        this.bufferRef = bufferRef;
        this.geometryRef = geometryRef;
        this.scale = lengthUnit.getMetreScale();
        this.vertexPointByVertexId = new Map();
        this.cartesianPointByVertexId = new Map();
        this.edgeCurveByEdgeId = new Map();
    }

    private static unbox(value: number | undefined): number {
        if (value === undefined) {
            throw new NullPointerException();
        }
        return value;
    }

    /**
    Emits the full B-Rep topology of the solid and returns the
    MANIFOLD_SOLID_BREP entity id.
    */
    /// BORROW: `solidRef`: valid during the call
    public emit(solidRef: PolyhedralBoundedSolid, productName: string): number {
        this.emitVertices(solidRef);
        this.emitEdges(solidRef);
        const faceIds = this.emitFaces(solidRef);
        const closedShellId = this.emitClosedShell(faceIds);
        return this.emitManifoldSolidBrep(productName, closedShellId);
    }

    //=================================================================

    /// BORROW: `solidRef`: valid during the call
    private emitVertices(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        for (i = 0; i < solidRef.getVerticesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const vRef = solidRef.getVerticesList().get(i)!;
            const cpId = this.geometryRef.emitCartesianPoint(
                vRef.getPosition().x() * this.scale,
                vRef.getPosition().y() * this.scale,
                vRef.getPosition().z() * this.scale,
            );
            const vpId = this.geometryRef.emitVertexPoint(cpId);
            this.cartesianPointByVertexId.set(vRef.getId(), cpId);
            this.vertexPointByVertexId.set(vRef.getId(), vpId);
        }
    }

    /// BORROW: `solidRef`: valid during the call
    private emitEdges(solidRef: PolyhedralBoundedSolid): void {
        let i: number;
        for (i = 0; i < solidRef.getEdgesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const edgeRef = solidRef.getEdgesList().get(i)!;
            this.edgeCurveByEdgeId.set(edgeRef.getId(), this.emitEdgeCurve(edgeRef));
        }
    }

    /// BORROW: `edgeRef`: valid during the call
    private emitEdgeCurve(edgeRef: _PolyhedralBoundedSolidEdge): number {
        /// ARENA: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this function
        const rightHeRef = edgeRef.getRightHalf();
        /// ARENA: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this function
        const leftHeRef = edgeRef.getLeftHalf();
        if (rightHeRef === null || leftHeRef === null) {
            throw new IllegalStateException(
                "Edge " + edgeRef.getId() + " has a missing half-edge; " + "solid topology is not manifold.",
            );
        }

        /// ARENA: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const startVertexRef = rightHeRef.getStartingVertex();
        /// ARENA: result of `_PolyhedralBoundedSolidHalfEdge.getStartingVertex`; valid in this function
        const endVertexRef = leftHeRef.getStartingVertex();
        const start = startVertexRef.getPosition();
        const end = endVertexRef.getPosition();
        const delta = end.subtract(start);
        const length = delta.length();
        if (length <= 0.0) {
            throw new IllegalStateException(
                "Edge " +
                    edgeRef.getId() +
                    " has zero length between vertices " +
                    startVertexRef.getId() +
                    " and " +
                    endVertexRef.getId() +
                    ".",
            );
        }
        const direction = delta.multiply(1.0 / length);

        const directionId = this.geometryRef.emitDirection(direction.x(), direction.y(), direction.z());
        const vectorId = this.geometryRef.emitVector(directionId, length * this.scale);
        const lineId = this.geometryRef.emitLine(
            _StepTopologyEmitter.unbox(this.cartesianPointByVertexId.get(startVertexRef.getId())),
            vectorId,
        );

        const vpStart = _StepTopologyEmitter.unbox(this.vertexPointByVertexId.get(startVertexRef.getId()));
        const vpEnd = _StepTopologyEmitter.unbox(this.vertexPointByVertexId.get(endVertexRef.getId()));

        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "EDGE_CURVE('',#" + vpStart + ",#" + vpEnd + ",#" + lineId + ",.T.)");
        return id;
    }

    /// BORROW: `solidRef`: valid during the call
    private emitFaces(solidRef: PolyhedralBoundedSolid): number[] {
        const faceIds: number[] = [];
        let i: number;
        for (i = 0; i < solidRef.getPolygonsList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const faceRef = solidRef.getPolygonsList().get(i)!;
            faceIds.push(this.emitAdvancedFace(faceRef));
        }
        return faceIds;
    }

    /// BORROW: `faceRef`: valid during the call
    private emitAdvancedFace(faceRef: _PolyhedralBoundedSolidFace): number {
        /// OWN: released at the end of this function
        const plane = faceRef.getContainingPlane();
        if (plane === null) {
            throw new IllegalStateException(
                "Face " + faceRef.getId() + " has no containing plane; " + "geometry is degenerate.",
            );
        }
        const normal = plane.getNormal().normalized();
        const origin = _StepTopologyEmitter.chooseFaceAnchor(faceRef);
        const refX = _StepTopologyEmitter.chooseReferenceX(normal);

        const originCpId = this.geometryRef.emitCartesianPoint(
            origin.x() * this.scale,
            origin.y() * this.scale,
            origin.z() * this.scale,
        );
        const normalDirId = this.geometryRef.emitDirection(normal.x(), normal.y(), normal.z());
        const refXDirId = this.geometryRef.emitDirection(refX.x(), refX.y(), refX.z());
        const axisId = this.geometryRef.emitAxis2Placement3D(originCpId, normalDirId, refXDirId);
        const planeId = this.geometryRef.emitPlane(axisId);

        const boundIds: number[] = [];
        let i: number;
        for (i = 0; i < faceRef.getBoundariesList().size(); i++) {
            /// BORROW: result of `CircularArrayList.get`; valid in this function
            const loopRef = faceRef.getBoundariesList().get(i)!;
            const edgeLoopId = this.emitEdgeLoop(loopRef);
            const boundId = this.bufferRef.nextId();
            if (i === 0) {
                this.bufferRef.appendEntity(boundId, "FACE_OUTER_BOUND('',#" + edgeLoopId + ",.T.)");
            } else {
                this.bufferRef.appendEntity(boundId, "FACE_BOUND('',#" + edgeLoopId + ",.T.)");
            }
            boundIds.push(boundId);
        }

        const afId = this.bufferRef.nextId();
        this.bufferRef.appendEntity(afId, "ADVANCED_FACE('',(" + refList(boundIds) + "),#" + planeId + ",.T.)");
        return afId;
    }

    /// BORROW: `loopRef`: valid during the call
    private emitEdgeLoop(loopRef: _PolyhedralBoundedSolidLoop): number {
        if (loopRef.getBoundaryStartHalfEdge() === null) {
            throw new IllegalStateException(
                "Loop without starting half-edge in face " + loopRef.getParentFace().getId(),
            );
        }
        const orientedEdgeIds: number[] = [];
        /// ARENA: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this function
        const startRef = loopRef.getBoundaryStartHalfEdge()!;
        /// ARENA: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this function
        let heRef: _PolyhedralBoundedSolidHalfEdge | null = startRef;
        do {
            orientedEdgeIds.push(this.emitOrientedEdge(heRef));
            heRef = heRef.next();
            if (heRef === null) {
                throw new IllegalStateException("Open loop detected in face " + loopRef.getParentFace().getId());
            }
        } while (heRef !== startRef);

        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "EDGE_LOOP('',(" + refList(orientedEdgeIds) + "))");
        return id;
    }

    /// BORROW: `heRef`: valid during the call
    private emitOrientedEdge(heRef: _PolyhedralBoundedSolidHalfEdge): number {
        if (heRef.getParentEdge() === null) {
            throw new IllegalStateException("Half-edge " + heRef.getId() + " has no parent edge.");
        }
        const ecId = this.edgeCurveByEdgeId.get(heRef.getParentEdge()!.getId());
        if (ecId === undefined) {
            throw new IllegalStateException(
                "Edge " + heRef.getParentEdge()!.getId() + " was not emitted as EDGE_CURVE.",
            );
        }
        const orientation = heRef === heRef.getParentEdge()!.getRightHalf() ? ".T." : ".F.";
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "ORIENTED_EDGE('',*,*,#" + ecId + "," + orientation + ")");
        return id;
    }

    private emitClosedShell(faceIds: number[]): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "CLOSED_SHELL('',(" + refList(faceIds) + "))");
        return id;
    }

    private emitManifoldSolidBrep(productName: string, closedShellId: number): number {
        const id = this.bufferRef.nextId();
        this.bufferRef.appendEntity(id, "MANIFOLD_SOLID_BREP('" + escape(productName) + "',#" + closedShellId + ")");
        return id;
    }

    //=================================================================

    /// BORROW: `faceRef`: valid during the call
    private static chooseFaceAnchor(faceRef: _PolyhedralBoundedSolidFace): Vector3Dd {
        /// BORROW: result of `CircularArrayList.get`; valid in this function
        const outerRef = faceRef.getBoundariesList().get(0)!;
        return outerRef.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
    }

    private static chooseReferenceX(normal: Vector3Dd): Vector3Dd {
        let candidate: Vector3Dd;
        if (Math.abs(normal.x()) <= Math.abs(normal.y()) && Math.abs(normal.x()) <= Math.abs(normal.z())) {
            candidate = new Vector3Dd(1.0, 0.0, 0.0);
        } else if (Math.abs(normal.y()) <= Math.abs(normal.z())) {
            candidate = new Vector3Dd(0.0, 1.0, 0.0);
        } else {
            candidate = new Vector3Dd(0.0, 0.0, 1.0);
        }
        const projection = normal.multiply(candidate.dotProduct(normal));
        const refX = candidate.subtract(projection);
        const len = refX.length();
        if (len <= 0.0) {
            return new Vector3Dd(1.0, 0.0, 0.0);
        }
        return refX.multiply(1.0 / len);
    }
}
