package vsdk.toolkit.io.geometry.stl;

import java.util.ArrayList;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidGeometricValidator;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

final class _StlSolidValidator
{
    private _StlSolidValidator()
    {
    }

    /// BORROW: `solidRef`: valid during the call.
    static void validate(PolyhedralBoundedSolid solidRef)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forSolid(solidRef);

        validateNoDegenerateEdges(solidRef, numericContext);

        StringBuilder msg = new StringBuilder();
        if ( !PolyhedralBoundedSolidGeometricValidator
            .validateAllFacesPlanarityAndPlanes(solidRef, numericContext, msg) ) {
            throw new IllegalStateException(
                "STL export rejected: non-planar face geometry detected:\n"
                + msg);
        }

        msg.setLength(0);
        if ( !PolyhedralBoundedSolidGeometricValidator
            .validateLoopsStrict(solidRef, numericContext, msg) ) {
            throw new IllegalStateException(
                "STL export rejected: invalid face loop geometry detected:\n"
                + msg);
        }

        msg.setLength(0);
        if ( !PolyhedralBoundedSolidGeometricValidator
            .validateNoCoincidentVertices(solidRef, numericContext, msg) ) {
            throw new IllegalStateException(
                "STL export rejected: degenerate vertices detected:\n" + msg);
        }

        validateFacesHaveTriangulableLoops(solidRef, numericContext);

        if ( !PolyhedralBoundedSolidValidationEngine.validateIntermediate(solidRef, false) ) {
            throw new IllegalStateException(
                "STL export rejected: solid failed validateIntermediate; "
                + "export requires a manifold planar intermediate solid");
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void validateNoDegenerateEdges(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;
        for ( i = 0; i < solidRef.getEdgesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidEdge edgeRef = solidRef.getEdgesList().get(i);
            if ( edgeRef == null || edgeRef.getRightHalf() == null || edgeRef.getLeftHalf() == null ) {
                continue;
            }
            /// BORROW: result of `_PolyhedralBoundedSolidEdge.getRightHalf`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge rightHeRef = edgeRef.getRightHalf();
            /// BORROW: result of `_PolyhedralBoundedSolidEdge.getLeftHalf`; valid in this method.
            _PolyhedralBoundedSolidHalfEdge leftHeRef = edgeRef.getLeftHalf();
            double length = Vector3Dd.distance(
                rightHeRef.getStartingVertex().getPosition(), leftHeRef.getStartingVertex().getPosition());
            if ( length <= numericContext.bigEpsilon() ) {
                throw new IllegalStateException(
                    "STL export rejected: edge " + edgeRef.getId()
                    + " is degenerate between vertices "
                    + rightHeRef.getStartingVertex().getId() + " and "
                    + leftHeRef.getStartingVertex().getId() + " (length " + length + ")");
            }
        }
    }

    /// BORROW: `solidRef`: valid during the call.
    private static void validateFacesHaveTriangulableLoops(
        PolyhedralBoundedSolid solidRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        int i;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidFace faceRef = solidRef.getPolygonsList().get(i);
            validateFaceLoops(faceRef, numericContext);
        }
    }

    /// BORROW: `faceRef`: valid during the call.
    private static void validateFaceLoops(
        _PolyhedralBoundedSolidFace faceRef,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext)
    {
        if ( faceRef.getContainingPlane() == null ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " has no containing plane");
        }
        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// ARENA: loop of the `boundariesList` of its face; released with the solid.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has no traversable boundary");
            }
            ArrayList<Vector3Dd> points = collectLoopPoints(faceRef, loopRef, i);
            if ( points.size() < 3 ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has fewer than 3 vertices");
            }
            double areaTolerance = PolyhedralBoundedSolidNumericPolicy
                .areaTolerance2D(PolyhedralBoundedSolidNumericPolicy.forFace(faceRef));
            double projectedArea = projectedLoopAreaMagnitude(points, faceRef);
            if ( projectedArea <= areaTolerance ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has near-zero area"
                    + buildLoopDiagnostics(faceRef, loopRef, i, projectedArea,
                        areaTolerance));
            }
        }
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call.
    private static ArrayList<Vector3Dd> collectLoopPoints(
        _PolyhedralBoundedSolidFace faceRef,
        _PolyhedralBoundedSolidLoop loopRef,
        int loopIndex)
    {
        ArrayList<Vector3Dd> points = new ArrayList<>();
        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge currentRef = startRef;
        do {
            if ( currentRef == null || currentRef.getStartingVertex() == null ||
                 currentRef.getStartingVertex().getPosition() == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + loopIndex
                    + " is not traversable");
            }
            points.add(currentRef.getStartingVertex().getPosition());
            currentRef = currentRef.next();
            if ( currentRef == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + loopIndex
                    + " is not closed");
            }
        } while ( currentRef != startRef );
        return points;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static double projectedLoopAreaMagnitude(ArrayList<Vector3Dd> points,
                                                     _PolyhedralBoundedSolidFace faceRef)
    {
        Vector3Dd anchor = points.get(0);
        Vector3Dd normal = faceRef.getContainingPlane().getNormal().normalized();
        Vector3Dd axis = chooseReferenceAxis(normal);
        Vector3Dd u = axis.crossProduct(normal).normalized();
        Vector3Dd v = normal.crossProduct(u).normalized();

        double areaTwice = 0.0;
        int i;
        for ( i = 0; i < points.size(); i++ ) {
            Vector3Dd current = points.get(i).subtract(anchor);
            Vector3Dd next = points.get((i + 1) % points.size()).subtract(anchor);
            double x0 = current.dotProduct(u);
            double y0 = current.dotProduct(v);
            double x1 = next.dotProduct(u);
            double y1 = next.dotProduct(v);
            areaTwice += x0 * y1 - x1 * y0;
        }
        return Math.abs(areaTwice * 0.5);
    }

    private static Vector3Dd chooseReferenceAxis(Vector3Dd normal)
    {
        double ax = Math.abs(normal.x());
        double ay = Math.abs(normal.y());
        double az = Math.abs(normal.z());
        if ( ax <= ay && ax <= az ) {
            return new Vector3Dd(1.0, 0.0, 0.0);
        }
        if ( ay <= az ) {
            return new Vector3Dd(0.0, 1.0, 0.0);
        }
        return new Vector3Dd(0.0, 0.0, 1.0);
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call.
    private static String buildLoopDiagnostics(
        _PolyhedralBoundedSolidFace faceRef,
        _PolyhedralBoundedSolidLoop loopRef,
        int loopIndex,
        double projectedArea,
        double areaTolerance)
    {
        StringBuilder msg = new StringBuilder();
        msg.append("\n  projectedArea=").append(projectedArea);
        msg.append(" areaTolerance=").append(areaTolerance);
        msg.append(" faceScale=")
            .append(PolyhedralBoundedSolidNumericPolicy.forFace(faceRef).modelScale());
        msg.append(" solidScale=")
            .append(PolyhedralBoundedSolidNumericPolicy.forSolid(faceRef.getParentSolid())
                .modelScale());
        if ( faceRef.getContainingPlane() != null ) {
            Vector3Dd normal = faceRef.getContainingPlane().getNormal();
            msg.append(" normal=(")
                .append(normal.x()).append(", ")
                .append(normal.y()).append(", ")
                .append(normal.z()).append(")");
        }
        msg.append("\n  loop ").append(loopIndex).append(" vertices:");

        /// BORROW: result of `_PolyhedralBoundedSolidLoop.getBoundaryStartHalfEdge`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge startRef = loopRef.getBoundaryStartHalfEdge();
        /// BORROW: `startRef`, result of `_PolyhedralBoundedSolidHalfEdge.next`; valid in this
        /// method.
        _PolyhedralBoundedSolidHalfEdge currentRef = startRef;
        do {
            msg.append("\n    v").append(currentRef.getStartingVertex().getId()).append("=(")
                .append(currentRef.getStartingVertex().getPosition().x()).append(", ")
                .append(currentRef.getStartingVertex().getPosition().y()).append(", ")
                .append(currentRef.getStartingVertex().getPosition().z()).append(")");
            currentRef = currentRef.next();
        } while ( currentRef != null && currentRef != startRef );
        return msg.toString();
    }
}
