package vsdk.toolkit.io.geometry.stepCad.writer;

import static vsdk.toolkit.io.geometry.stepCad.writer._StepEntityBuffer.escape;
import static vsdk.toolkit.io.geometry.stepCad.writer._StepEntityBuffer.refList;

import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;
import vsdk.toolkit.io.geometry.stepCad.StepLengthUnit;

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

This is an internal collaborator of `StepWriter`.
*/
public class _StepTopologyEmitter {

    private final _StepEntityBuffer buffer;
    private final _StepGeometryEmitter geometry;
    private final double scale;

    private final Map<Integer, Integer> vertexPointByVertexId;
    private final Map<Integer, Integer> cartesianPointByVertexId;
    private final Map<Integer, Integer> edgeCurveByEdgeId;

    public _StepTopologyEmitter(_StepEntityBuffer buffer,
                                _StepGeometryEmitter geometry,
                                StepLengthUnit lengthUnit)
    {
        this.buffer = buffer;
        this.geometry = geometry;
        this.scale = lengthUnit.getMetreScale();
        this.vertexPointByVertexId = new HashMap<>();
        this.cartesianPointByVertexId = new HashMap<>();
        this.edgeCurveByEdgeId = new HashMap<>();
    }

    /**
    Emits the full B-Rep topology of the solid and returns the
    MANIFOLD_SOLID_BREP entity id.
    */
    /// BORROW: `solidRef`: valid during the call.
    public int emit(PolyhedralBoundedSolid solidRef, String productName)
    {
        emitVertices(solidRef);
        emitEdges(solidRef);
        List<Integer> faceIds = emitFaces(solidRef);
        int closedShellId = emitClosedShell(faceIds);
        return emitManifoldSolidBrep(productName, closedShellId);
    }

    //=================================================================

    /// BORROW: `solidRef`: valid during the call.
    private void emitVertices(PolyhedralBoundedSolid solidRef)
    {
        int i;
        for ( i = 0; i < solidRef.getVerticesList().size(); i++ ) {
            /// ARENA: vertex of the solid's `verticesList`; released with the solid.
            _PolyhedralBoundedSolidVertex vRef = solidRef.getVerticesList().get(i);
            int cpId = geometry.emitCartesianPoint(
                vRef.getPosition().x() * scale,
                vRef.getPosition().y() * scale,
                vRef.getPosition().z() * scale);
            int vpId = geometry.emitVertexPoint(cpId);
            cartesianPointByVertexId.put(vRef.getId(), cpId);
            vertexPointByVertexId.put(vRef.getId(), vpId);
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private void emitEdges(PolyhedralBoundedSolid solidRef)
    {
        int i;
        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            /// ARENA: edge of the solid's `edgesList`; released with the solid.
            _PolyhedralBoundedSolidEdge edgeRef = solidRef.getEdgesList().get(i);
            edgeCurveByEdgeId.put(edgeRef.getId(), emitEdgeCurve(edgeRef));
        }
    }

    /// ARENA: `edgeRef`: edge of the solid's `edgesList`; released with the solid.
    private int emitEdgeCurve(_PolyhedralBoundedSolidEdge edgeRef)
    {
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge rightHeRef = edgeRef.getRightHalf();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge leftHeRef = edgeRef.getLeftHalf();
        if ( rightHeRef == null || leftHeRef == null ) {
            throw new IllegalStateException(
                "Edge " + edgeRef.getId() + " has a missing half-edge; "
                + "solid topology is not manifold.");
        }

        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex startVertexRef = rightHeRef.getStartingVertex();
        /// ARENA: vertex of the solid's `verticesList`; released with the solid.
        _PolyhedralBoundedSolidVertex endVertexRef = leftHeRef.getStartingVertex();
        Vector3Dd start = startVertexRef.getPosition();
        Vector3Dd end = endVertexRef.getPosition();
        Vector3Dd delta = end.subtract(start);
        double length = delta.length();
        if ( length <= 0.0 ) {
            throw new IllegalStateException(
                "Edge " + edgeRef.getId() + " has zero length between vertices "
                + startVertexRef.getId() + " and " + endVertexRef.getId() + ".");
        }
        Vector3Dd direction = delta.multiply(1.0 / length);

        int directionId = geometry.emitDirection(
            direction.x(), direction.y(), direction.z());
        int vectorId = geometry.emitVector(directionId, length * scale);
        int lineId = geometry.emitLine(
            cartesianPointByVertexId.get(startVertexRef.getId()), vectorId);

        int vpStart = vertexPointByVertexId.get(startVertexRef.getId());
        int vpEnd = vertexPointByVertexId.get(endVertexRef.getId());

        int id = buffer.nextId();
        buffer.appendEntity(id,
            "EDGE_CURVE('',#" + vpStart + ",#" + vpEnd
            + ",#" + lineId + ",.T.)");
        return id;
    }

    /// BORROW: `solidRef`: valid during the call.
    private List<Integer> emitFaces(PolyhedralBoundedSolid solidRef)
    {
        List<Integer> faceIds = new ArrayList<>(solidRef.getPolygonsList().size());
        int i;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// ARENA: face of the solid's `polygonsList`; released with the solid.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            faceIds.add(emitAdvancedFace(faceRef));
        }
        return faceIds;
    }

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private int emitAdvancedFace(_PolyhedralBoundedSolidFace faceRef)
    {
        /// OWN: used only in this method; released at its end.
        InfinitePlane plane = faceRef.getContainingPlane();
        if ( plane == null ) {
            throw new IllegalStateException(
                "Face " + faceRef.getId() + " has no containing plane; "
                + "geometry is degenerate.");
        }
        Vector3Dd normal = plane.getNormal().normalized();
        Vector3Dd origin = chooseFaceAnchor(faceRef);
        Vector3Dd refX = chooseReferenceX(normal);

        int originCpId = geometry.emitCartesianPoint(
            origin.x() * scale, origin.y() * scale, origin.z() * scale);
        int normalDirId = geometry.emitDirection(
            normal.x(), normal.y(), normal.z());
        int refXDirId = geometry.emitDirection(
            refX.x(), refX.y(), refX.z());
        int axisId = geometry.emitAxis2Placement3D(
            originCpId, normalDirId, refXDirId);
        int planeId = geometry.emitPlane(axisId);

        List<Integer> boundIds = new ArrayList<>(faceRef.getBoundariesList().size());
        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            int edgeLoopId = emitEdgeLoop(loopRef);
            int boundId = buffer.nextId();
            if ( i == 0 ) {
                buffer.appendEntity(boundId,
                    "FACE_OUTER_BOUND('',#" + edgeLoopId + ",.T.)");
            }
            else {
                buffer.appendEntity(boundId,
                    "FACE_BOUND('',#" + edgeLoopId + ",.T.)");
            }
            boundIds.add(boundId);
        }

        int afId = buffer.nextId();
        buffer.appendEntity(afId,
            "ADVANCED_FACE('',(" + refList(boundIds) + "),#"
            + planeId + ",.T.)");
        return afId;
    }

    /// ARENA: `loopRef`: loop of the `boundariesList` of its face; released with the solid.
    private int emitEdgeLoop(_PolyhedralBoundedSolidLoop loopRef)
    {
        if ( loopRef.getBoundaryStartHalfEdge() == null ) {
            throw new IllegalStateException(
                "Loop without starting half-edge in face "
                + loopRef.getParentFace().getId());
        }
        List<Integer> orientedEdgeIds = new ArrayList<>();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
        /// ARENA: half-edge of the `halfEdgesList` of its loop; released with the solid.
        _PolyhedralBoundedSolidHalfEdge heRef = startRef;
        do {
            orientedEdgeIds.add(emitOrientedEdge(heRef));
            heRef = heRef.next();
            if ( heRef == null ) {
                throw new IllegalStateException(
                    "Open loop detected in face " + loopRef.getParentFace().getId());
            }
        } while ( heRef != startRef );

        int id = buffer.nextId();
        buffer.appendEntity(id,
            "EDGE_LOOP('',(" + refList(orientedEdgeIds) + "))");
        return id;
    }

    /// ARENA: `heRef`: half-edge of the `halfEdgesList` of its loop; released with the solid.
    private int emitOrientedEdge(_PolyhedralBoundedSolidHalfEdge heRef)
    {
        if ( heRef.getParentEdge() == null ) {
            throw new IllegalStateException(
                "Half-edge " + heRef.getId() + " has no parent edge.");
        }
        Integer ecId = edgeCurveByEdgeId.get(heRef.getParentEdge().getId());
        if ( ecId == null ) {
            throw new IllegalStateException(
                "Edge " + heRef.getParentEdge().getId() + " was not emitted as EDGE_CURVE.");
        }
        String orientation = (heRef == heRef.getParentEdge().getRightHalf()) ? ".T." : ".F.";
        int id = buffer.nextId();
        buffer.appendEntity(id,
            "ORIENTED_EDGE('',*,*,#" + ecId + "," + orientation + ")");
        return id;
    }

    private int emitClosedShell(List<Integer> faceIds)
    {
        int id = buffer.nextId();
        buffer.appendEntity(id,
            "CLOSED_SHELL('',(" + refList(faceIds) + "))");
        return id;
    }

    private int emitManifoldSolidBrep(String productName, int closedShellId)
    {
        int id = buffer.nextId();
        buffer.appendEntity(id,
            "MANIFOLD_SOLID_BREP('" + escape(productName) + "',#"
            + closedShellId + ")");
        return id;
    }

    //=================================================================

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private static Vector3Dd chooseFaceAnchor(_PolyhedralBoundedSolidFace faceRef)
    {
        /// ARENA: loop of the `boundariesList` of its face; released with the solid.
        _PolyhedralBoundedSolidLoop outerRef = faceRef.getBoundariesList().get(0);
        return outerRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
    }

    private static Vector3Dd chooseReferenceX(Vector3Dd normal)
    {
        Vector3Dd candidate;
        if ( Math.abs(normal.x()) <= Math.abs(normal.y()) &&
             Math.abs(normal.x()) <= Math.abs(normal.z()) ) {
            candidate = new Vector3Dd(1.0, 0.0, 0.0);
        }
        else if ( Math.abs(normal.y()) <= Math.abs(normal.z()) ) {
            candidate = new Vector3Dd(0.0, 1.0, 0.0);
        }
        else {
            candidate = new Vector3Dd(0.0, 0.0, 1.0);
        }
        Vector3Dd projection = normal.multiply(candidate.dotProduct(normal));
        Vector3Dd refX = candidate.subtract(projection);
        double len = refX.length();
        if ( len <= 0.0 ) {
            return new Vector3Dd(1.0, 0.0, 0.0);
        }
        return refX.multiply(1.0 / len);
    }
}
