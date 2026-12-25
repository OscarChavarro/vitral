import { IllegalStateException } from "../../../../../../java/lang/IllegalStateException.js";
import { NullPointerException } from "../../../../../../java/lang/NullPointerException.js";
import { Vector3Dd } from "../../../../common/linealAlgebra/Vector3Dd.js";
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
    private readonly buffer: _StepEntityBuffer;
    private readonly geometry: _StepGeometryEmitter;
    private readonly scale: number;

    private readonly vertexPointByVertexId: Map<number, number>;
    private readonly cartesianPointByVertexId: Map<number, number>;
    private readonly edgeCurveByEdgeId: Map<number, number>;

    public constructor(buffer: _StepEntityBuffer, geometry: _StepGeometryEmitter, lengthUnit: StepLengthUnit) {
        this.buffer = buffer;
        this.geometry = geometry;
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
    public emit(solid: PolyhedralBoundedSolid, productName: string): number {
        this.emitVertices(solid);
        this.emitEdges(solid);
        const faceIds = this.emitFaces(solid);
        const closedShellId = this.emitClosedShell(faceIds);
        return this.emitManifoldSolidBrep(productName, closedShellId);
    }

    //=================================================================

    private emitVertices(solid: PolyhedralBoundedSolid): void {
        let i: number;
        for (i = 0; i < solid.getVerticesList().size(); i++) {
            const v = solid.getVerticesList().get(i)!;
            const cpId = this.geometry.emitCartesianPoint(
                v.getPosition().x() * this.scale,
                v.getPosition().y() * this.scale,
                v.getPosition().z() * this.scale,
            );
            const vpId = this.geometry.emitVertexPoint(cpId);
            this.cartesianPointByVertexId.set(v.getId(), cpId);
            this.vertexPointByVertexId.set(v.getId(), vpId);
        }
    }

    private emitEdges(solid: PolyhedralBoundedSolid): void {
        let i: number;
        for (i = 0; i < solid.getEdgesList().size(); i++) {
            const edge = solid.getEdgesList().get(i)!;
            this.edgeCurveByEdgeId.set(edge.getId(), this.emitEdgeCurve(edge));
        }
    }

    private emitEdgeCurve(edge: _PolyhedralBoundedSolidEdge): number {
        const rightHe = edge.getRightHalf();
        const leftHe = edge.getLeftHalf();
        if (rightHe === null || leftHe === null) {
            throw new IllegalStateException(
                "Edge " + edge.getId() + " has a missing half-edge; " + "solid topology is not manifold.",
            );
        }

        const startVertex = rightHe.getStartingVertex();
        const endVertex = leftHe.getStartingVertex();
        const start = startVertex.getPosition();
        const end = endVertex.getPosition();
        const delta = end.subtract(start);
        const length = delta.length();
        if (length <= 0.0) {
            throw new IllegalStateException(
                "Edge " +
                    edge.getId() +
                    " has zero length between vertices " +
                    startVertex.getId() +
                    " and " +
                    endVertex.getId() +
                    ".",
            );
        }
        const direction = delta.multiply(1.0 / length);

        const directionId = this.geometry.emitDirection(direction.x(), direction.y(), direction.z());
        const vectorId = this.geometry.emitVector(directionId, length * this.scale);
        const lineId = this.geometry.emitLine(
            _StepTopologyEmitter.unbox(this.cartesianPointByVertexId.get(startVertex.getId())),
            vectorId,
        );

        const vpStart = _StepTopologyEmitter.unbox(this.vertexPointByVertexId.get(startVertex.getId()));
        const vpEnd = _StepTopologyEmitter.unbox(this.vertexPointByVertexId.get(endVertex.getId()));

        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "EDGE_CURVE('',#" + vpStart + ",#" + vpEnd + ",#" + lineId + ",.T.)");
        return id;
    }

    private emitFaces(solid: PolyhedralBoundedSolid): number[] {
        const faceIds: number[] = [];
        let i: number;
        for (i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i)!;
            faceIds.push(this.emitAdvancedFace(face));
        }
        return faceIds;
    }

    private emitAdvancedFace(face: _PolyhedralBoundedSolidFace): number {
        const plane = face.getContainingPlane();
        if (plane === null) {
            throw new IllegalStateException(
                "Face " + face.getId() + " has no containing plane; " + "geometry is degenerate.",
            );
        }
        const normal = plane.getNormal().normalized();
        const origin = _StepTopologyEmitter.chooseFaceAnchor(face);
        const refX = _StepTopologyEmitter.chooseReferenceX(normal);

        const originCpId = this.geometry.emitCartesianPoint(
            origin.x() * this.scale,
            origin.y() * this.scale,
            origin.z() * this.scale,
        );
        const normalDirId = this.geometry.emitDirection(normal.x(), normal.y(), normal.z());
        const refXDirId = this.geometry.emitDirection(refX.x(), refX.y(), refX.z());
        const axisId = this.geometry.emitAxis2Placement3D(originCpId, normalDirId, refXDirId);
        const planeId = this.geometry.emitPlane(axisId);

        const boundIds: number[] = [];
        let i: number;
        for (i = 0; i < face.getBoundariesList().size(); i++) {
            const loop = face.getBoundariesList().get(i)!;
            const edgeLoopId = this.emitEdgeLoop(loop);
            const boundId = this.buffer.nextId();
            if (i === 0) {
                this.buffer.appendEntity(boundId, "FACE_OUTER_BOUND('',#" + edgeLoopId + ",.T.)");
            } else {
                this.buffer.appendEntity(boundId, "FACE_BOUND('',#" + edgeLoopId + ",.T.)");
            }
            boundIds.push(boundId);
        }

        const afId = this.buffer.nextId();
        this.buffer.appendEntity(afId, "ADVANCED_FACE('',(" + refList(boundIds) + "),#" + planeId + ",.T.)");
        return afId;
    }

    private emitEdgeLoop(loop: _PolyhedralBoundedSolidLoop): number {
        if (loop.getBoundaryStartHalfEdge() === null) {
            throw new IllegalStateException("Loop without starting half-edge in face " + loop.getParentFace().getId());
        }
        const orientedEdgeIds: number[] = [];
        const start = loop.getBoundaryStartHalfEdge()!;
        let he: _PolyhedralBoundedSolidHalfEdge | null = start;
        do {
            orientedEdgeIds.push(this.emitOrientedEdge(he));
            he = he.next();
            if (he === null) {
                throw new IllegalStateException("Open loop detected in face " + loop.getParentFace().getId());
            }
        } while (he !== start);

        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "EDGE_LOOP('',(" + refList(orientedEdgeIds) + "))");
        return id;
    }

    private emitOrientedEdge(he: _PolyhedralBoundedSolidHalfEdge): number {
        if (he.getParentEdge() === null) {
            throw new IllegalStateException("Half-edge " + he.getId() + " has no parent edge.");
        }
        const ecId = this.edgeCurveByEdgeId.get(he.getParentEdge()!.getId());
        if (ecId === undefined) {
            throw new IllegalStateException("Edge " + he.getParentEdge()!.getId() + " was not emitted as EDGE_CURVE.");
        }
        const orientation = he === he.getParentEdge()!.getRightHalf() ? ".T." : ".F.";
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "ORIENTED_EDGE('',*,*,#" + ecId + "," + orientation + ")");
        return id;
    }

    private emitClosedShell(faceIds: number[]): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "CLOSED_SHELL('',(" + refList(faceIds) + "))");
        return id;
    }

    private emitManifoldSolidBrep(productName: string, closedShellId: number): number {
        const id = this.buffer.nextId();
        this.buffer.appendEntity(id, "MANIFOLD_SOLID_BREP('" + escape(productName) + "',#" + closedShellId + ")");
        return id;
    }

    //=================================================================

    private static chooseFaceAnchor(face: _PolyhedralBoundedSolidFace): Vector3Dd {
        const outer = face.getBoundariesList().get(0)!;
        return outer.getBoundaryStartHalfEdge()!.getStartingVertex().getPosition();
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
