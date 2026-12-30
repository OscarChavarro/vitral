package vsdk.toolkit.io.geometry.stl;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.geometricProcessing.polygonTriangulation.monotoneDecomposition.MonotoneDecompositionTriangulator;
import vsdk.toolkit.environment.geometry.surface.InfinitePlane;
import vsdk.toolkit.environment.geometry.surface.polygon.Polygon2D;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidNumericPolicy;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidHalfEdge;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidLoop;

final class _StlFaceTriangulator
{
    private static final class ProjectedVertex {
        private final Vector3Dd original;
        private final double x;
        private final double y;

        ProjectedVertex(Vector3Dd original, double x, double y)
        {
            this.original = original;
            this.x = x;
            this.y = y;
        }

        Vector3Dd getOriginal()
        {
            return original;
        }

        double getX()
        {
            return x;
        }

        double getY()
        {
            return y;
        }
    }

    private static final class FaceBasis {
        private final Vector3Dd origin;
        private final Vector3Dd u;
        private final Vector3Dd v;
        private final Vector3Dd normal;

        FaceBasis(Vector3Dd origin, Vector3Dd u, Vector3Dd v, Vector3Dd normal)
        {
            this.origin = origin;
            this.u = u;
            this.v = v;
            this.normal = normal;
        }

        Vector3Dd getOrigin()
        {
            return origin;
        }

        Vector3Dd getU()
        {
            return u;
        }

        Vector3Dd getV()
        {
            return v;
        }

        Vector3Dd getNormal()
        {
            return normal;
        }
    }

    private _StlFaceTriangulator()
    {
    }

    /// BORROW: `solidRef`: valid during the call.
    static List<_StlFacetEmitter.Facet> triangulateSolid(PolyhedralBoundedSolid solidRef)
    {
        ArrayList<_StlFacetEmitter.Facet> facets = new ArrayList<>();
        int i;
        for ( i = 0; i < solidRef.getPolygonsList().size(); i++ ) {
            facets.addAll(triangulateFace(solidRef.getPolygonsList().get(i)));
        }
        return facets;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static List<_StlFacetEmitter.Facet> triangulateFace(
        _PolyhedralBoundedSolidFace faceRef)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forFace(faceRef);
        /// OWN: new plane of `getContainingPlane`; used only in this method, once it is copied.
        InfinitePlane plane = faceRef.getContainingPlane();
        if ( plane == null ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId()
                + " has no containing plane");
        }

        FaceBasis basis = buildBasis(faceRef, plane);
        ArrayList<ProjectedVertex> flattenedVertices = new ArrayList<>();
        ArrayList<Vector3Dd> originalVertices = new ArrayList<>();
        Polygon2D polygon = buildProjectedPolygon(faceRef, basis, numericContext,
            flattenedVertices, originalVertices);

        ArrayList<MonotoneDecompositionTriangulator.Triangle> triangles =
            new ArrayList<>();
        MonotoneDecompositionTriangulator triangulator =
            new MonotoneDecompositionTriangulator();
        int triangleCount = triangulator.triangulate(polygon, triangles);
        if ( triangleCount <= 0 || triangles.isEmpty() ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId()
                + " triangulation produced no triangles");
        }

        ArrayList<_StlFacetEmitter.Facet> facets = new ArrayList<>(triangles.size());
        int i;
        for ( i = 0; i < triangles.size(); i++ ) {
            MonotoneDecompositionTriangulator.Triangle triangle = triangles.get(i);
            facets.add(buildFacet(faceRef, triangle, originalVertices, basis.getNormal(),
                numericContext, i));
        }
        return facets;
    }

    /// BORROW: `faceRef`, `planeRef`: valid during the call.
    private static FaceBasis buildBasis(_PolyhedralBoundedSolidFace faceRef,
                                        InfinitePlane planeRef)
    {
        Vector3Dd normal = planeRef.getNormal().normalized();
        Vector3Dd origin = chooseFaceAnchor(faceRef);
        Vector3Dd referenceAxis = chooseReferenceAxis(normal);
        Vector3Dd u = referenceAxis.crossProduct(normal).normalized();
        Vector3Dd v = normal.crossProduct(u).normalized();
        return new FaceBasis(origin, u, v, normal);
    }

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private static Polygon2D buildProjectedPolygon(
        _PolyhedralBoundedSolidFace faceRef,
        FaceBasis basis,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        List<ProjectedVertex> flattenedVertices,
        List<Vector3Dd> originalVertices)
    {
        /// OWN: returned to the caller.
        Polygon2D polygon = new Polygon2D();
        polygon.getLoops().clear();

        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            if ( loopRef == null || loopRef.getBoundaryStartHalfEdge() == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has no traversable half-edge");
            }

            ArrayList<ProjectedVertex> loopVertices = collectLoopVertices(faceRef, i,
                loopRef, basis);
            if ( loopVertices.size() < 3 ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has fewer than 3 vertices");
            }

            double area = signedArea(loopVertices);
            if ( Math.abs(area) <=
                 PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(
                     numericContext) ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop " + i
                    + " has near-zero projected area");
            }

            polygon.nextLoop();
            int j;
            for ( j = 0; j < loopVertices.size(); j++ ) {
                ProjectedVertex vertex = loopVertices.get(j);
                polygon.addVertex(vertex.getX(), vertex.getY());
                flattenedVertices.add(vertex);
                originalVertices.add(vertex.getOriginal());
            }
        }

        if ( !polygon.getLoops().isEmpty() && polygon.getLoops().get(0).getVertices().isEmpty() ) {
            polygon.eraseLastLoop();
        }
        return polygon;
    }

    /// BORROW: `faceRef`, `loopRef`: valid during the call.
    private static ArrayList<ProjectedVertex> collectLoopVertices(
        _PolyhedralBoundedSolidFace faceRef,
        int loopIndex,
        _PolyhedralBoundedSolidLoop loopRef,
        FaceBasis basis)
    {
        ArrayList<ProjectedVertex> vertices = new ArrayList<>();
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
                    "STL export rejected: face " + faceRef.getId() + " loop "
                    + loopIndex + " is not traversable");
            }
            Vector3Dd point = currentRef.getStartingVertex().getPosition();
            Vector3Dd delta = point.subtract(basis.getOrigin());
            vertices.add(new ProjectedVertex(point,
                delta.dotProduct(basis.getU()), delta.dotProduct(basis.getV())));
            currentRef = currentRef.next();
            if ( currentRef == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + faceRef.getId() + " loop "
                    + loopIndex + " is not closed");
            }
        } while ( currentRef != startRef );
        return vertices;
    }

    /// ARENA: `faceRef`: face of the solid's `polygonsList`; released with the solid.
    private static _StlFacetEmitter.Facet buildFacet(
        _PolyhedralBoundedSolidFace faceRef,
        MonotoneDecompositionTriangulator.Triangle triangle,
        List<Vector3Dd> originalVertices,
        Vector3Dd faceNormal,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        int triangleIndex)
    {
        validateTriangleIndices(faceRef, triangle, originalVertices.size());

        Vector3Dd a = originalVertices.get(triangle.getPoint0());
        Vector3Dd b = originalVertices.get(triangle.getPoint1());
        Vector3Dd c = originalVertices.get(triangle.getPoint2());

        if ( !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, b, numericContext) ||
             !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(b, c, numericContext) ||
             !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, c, numericContext) ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " triangulation produced "
                + "a repeated-vertex triangle at index " + triangleIndex);
        }

        Vector3Dd normal = b.subtract(a).crossProduct(c.subtract(a));
        double normalLength = normal.length();
        if ( normalLength <=
             PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(
                 numericContext) ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId() + " triangulation produced "
                + "a zero-area triangle at index " + triangleIndex);
        }
        normal = normal.multiply(1.0 / normalLength);

        if ( normal.dotProduct(faceNormal) < 0.0 ) {
            Vector3Dd temp = b;
            b = c;
            c = temp;
            normal = b.subtract(a).crossProduct(c.subtract(a)).normalized();
            if ( normal.dotProduct(faceNormal) < 0.0 ) {
                normal = faceNormal;
            }
        }

        return new _StlFacetEmitter.Facet(normal, a, b, c);
    }

    /// BORROW: `faceRef`: valid during the call.
    private static void validateTriangleIndices(
        _PolyhedralBoundedSolidFace faceRef,
        MonotoneDecompositionTriangulator.Triangle triangle,
        int vertexCount)
    {
        if ( triangle.getPoint0() < 0 || triangle.getPoint0() >= vertexCount ||
             triangle.getPoint1() < 0 || triangle.getPoint1() >= vertexCount ||
             triangle.getPoint2() < 0 || triangle.getPoint2() >= vertexCount ) {
            throw new IllegalStateException(
                "STL export rejected: face " + faceRef.getId()
                + " triangulation returned an out-of-range index");
        }
    }

    private static double signedArea(List<ProjectedVertex> vertices)
    {
        double areaTwice = 0.0;
        int i;
        for ( i = 0; i < vertices.size(); i++ ) {
            ProjectedVertex current = vertices.get(i);
            ProjectedVertex next = vertices.get((i + 1) % vertices.size());
            areaTwice += current.getX() * next.getY() - next.getX() * current.getY();
        }
        return areaTwice * 0.5;
    }

    /// BORROW: `faceRef`: valid during the call.
    private static Vector3Dd chooseFaceAnchor(_PolyhedralBoundedSolidFace faceRef)
    {
        int i;
        for ( i = 0; i < faceRef.getBoundariesList().size(); i++ ) {
            /// BORROW: result of `CircularArrayList.get`; valid in this method.
            _PolyhedralBoundedSolidLoop loopRef = faceRef.getBoundariesList().get(i);
            if ( loopRef != null && loopRef.getBoundaryStartHalfEdge() != null &&
                 loopRef.getBoundaryStartHalfEdge().getStartingVertex() != null ) {
                return loopRef.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
            }
        }
        throw new IllegalStateException(
            "STL export rejected: face " + faceRef.getId() + " has no anchor vertex");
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
}
