package vsdk.toolkit.io.geometry.stl;

import java.util.ArrayList;
import java.util.List;

import vsdk.toolkit.common.linealAlgebra.Vector3Dd;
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
        final Vector3Dd original;
        final double x;
        final double y;

        ProjectedVertex(Vector3Dd original, double x, double y)
        {
            this.original = original;
            this.x = x;
            this.y = y;
        }
    }

    private static final class FaceBasis {
        final Vector3Dd origin;
        final Vector3Dd u;
        final Vector3Dd v;
        final Vector3Dd normal;

        FaceBasis(Vector3Dd origin, Vector3Dd u, Vector3Dd v, Vector3Dd normal)
        {
            this.origin = origin;
            this.u = u;
            this.v = v;
            this.normal = normal;
        }
    }

    private _StlFaceTriangulator()
    {
    }

    static List<_StlFacetEmitter.Facet> triangulateSolid(PolyhedralBoundedSolid solid)
    {
        ArrayList<_StlFacetEmitter.Facet> facets = new ArrayList<>();
        int i;
        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            facets.addAll(triangulateFace(solid.getPolygonsList().get(i)));
        }
        return facets;
    }

    private static List<_StlFacetEmitter.Facet> triangulateFace(
        _PolyhedralBoundedSolidFace face)
    {
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext =
            PolyhedralBoundedSolidNumericPolicy.forFace(face);
        InfinitePlane plane = face.getContainingPlane();
        if ( plane == null ) {
            throw new IllegalStateException(
                "STL export rejected: face " + face.getId()
                + " has no containing plane");
        }

        FaceBasis basis = buildBasis(face, plane);
        ArrayList<ProjectedVertex> flattenedVertices = new ArrayList<>();
        ArrayList<Vector3Dd> originalVertices = new ArrayList<>();
        Polygon2D polygon = buildProjectedPolygon(face, basis, numericContext,
            flattenedVertices, originalVertices);

        ArrayList<MonotoneDecompositionTriangulator.Triangle> triangles =
            new ArrayList<>();
        MonotoneDecompositionTriangulator triangulator =
            new MonotoneDecompositionTriangulator();
        int triangleCount = triangulator.triangulate(polygon, triangles);
        if ( triangleCount <= 0 || triangles.isEmpty() ) {
            throw new IllegalStateException(
                "STL export rejected: face " + face.getId()
                + " triangulation produced no triangles");
        }

        ArrayList<_StlFacetEmitter.Facet> facets = new ArrayList<>(triangles.size());
        int i;
        for ( i = 0; i < triangles.size(); i++ ) {
            MonotoneDecompositionTriangulator.Triangle triangle = triangles.get(i);
            facets.add(buildFacet(face, triangle, originalVertices, basis.normal,
                numericContext, i));
        }
        return facets;
    }

    private static FaceBasis buildBasis(_PolyhedralBoundedSolidFace face,
                                        InfinitePlane plane)
    {
        Vector3Dd normal = plane.getNormal().normalized();
        Vector3Dd origin = chooseFaceAnchor(face);
        Vector3Dd referenceAxis = chooseReferenceAxis(normal);
        Vector3Dd u = referenceAxis.crossProduct(normal).normalized();
        Vector3Dd v = normal.crossProduct(u).normalized();
        return new FaceBasis(origin, u, v, normal);
    }

    private static Polygon2D buildProjectedPolygon(
        _PolyhedralBoundedSolidFace face,
        FaceBasis basis,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        List<ProjectedVertex> flattenedVertices,
        List<Vector3Dd> originalVertices)
    {
        Polygon2D polygon = new Polygon2D();
        polygon.getLoops().clear();

        int i;
        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop == null || loop.getBoundaryStartHalfEdge() == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + face.getId() + " loop " + i
                    + " has no traversable half-edge");
            }

            ArrayList<ProjectedVertex> loopVertices = collectLoopVertices(face, i,
                loop, basis);
            if ( loopVertices.size() < 3 ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + face.getId() + " loop " + i
                    + " has fewer than 3 vertices");
            }

            double area = signedArea(loopVertices);
            if ( Math.abs(area) <=
                 PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(
                     numericContext) ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + face.getId() + " loop " + i
                    + " has near-zero projected area");
            }

            polygon.nextLoop();
            int j;
            for ( j = 0; j < loopVertices.size(); j++ ) {
                ProjectedVertex vertex = loopVertices.get(j);
                polygon.addVertex(vertex.x, vertex.y);
                flattenedVertices.add(vertex);
                originalVertices.add(vertex.original);
            }
        }

        if ( !polygon.getLoops().isEmpty() && polygon.getLoops().get(0).getVertices().isEmpty() ) {
            polygon.eraseLastLoop();
        }
        return polygon;
    }

    private static ArrayList<ProjectedVertex> collectLoopVertices(
        _PolyhedralBoundedSolidFace face,
        int loopIndex,
        _PolyhedralBoundedSolidLoop loop,
        FaceBasis basis)
    {
        ArrayList<ProjectedVertex> vertices = new ArrayList<>();
        _PolyhedralBoundedSolidHalfEdge start = loop.getBoundaryStartHalfEdge();
        _PolyhedralBoundedSolidHalfEdge current = start;
        do {
            if ( current == null || current.getStartingVertex() == null ||
                 current.getStartingVertex().getPosition() == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + face.getId() + " loop "
                    + loopIndex + " is not traversable");
            }
            Vector3Dd point = current.getStartingVertex().getPosition();
            Vector3Dd delta = point.subtract(basis.origin);
            vertices.add(new ProjectedVertex(point,
                delta.dotProduct(basis.u), delta.dotProduct(basis.v)));
            current = current.next();
            if ( current == null ) {
                throw new IllegalStateException(
                    "STL export rejected: face " + face.getId() + " loop "
                    + loopIndex + " is not closed");
            }
        } while ( current != start );
        return vertices;
    }

    private static _StlFacetEmitter.Facet buildFacet(
        _PolyhedralBoundedSolidFace face,
        MonotoneDecompositionTriangulator.Triangle triangle,
        List<Vector3Dd> originalVertices,
        Vector3Dd faceNormal,
        PolyhedralBoundedSolidNumericPolicy.ToleranceContext numericContext,
        int triangleIndex)
    {
        validateTriangleIndices(face, triangle, originalVertices.size());

        Vector3Dd a = originalVertices.get(triangle.getPoint0());
        Vector3Dd b = originalVertices.get(triangle.getPoint1());
        Vector3Dd c = originalVertices.get(triangle.getPoint2());

        if ( !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, b, numericContext) ||
             !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(b, c, numericContext) ||
             !PolyhedralBoundedSolidNumericPolicy.pointsSeparated(a, c, numericContext) ) {
            throw new IllegalStateException(
                "STL export rejected: face " + face.getId() + " triangulation produced "
                + "a repeated-vertex triangle at index " + triangleIndex);
        }

        Vector3Dd normal = b.subtract(a).crossProduct(c.subtract(a));
        double normalLength = normal.length();
        if ( normalLength <=
             PolyhedralBoundedSolidNumericPolicy.areaTolerance2D(
                 numericContext) ) {
            throw new IllegalStateException(
                "STL export rejected: face " + face.getId() + " triangulation produced "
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

    private static void validateTriangleIndices(
        _PolyhedralBoundedSolidFace face,
        MonotoneDecompositionTriangulator.Triangle triangle,
        int vertexCount)
    {
        if ( triangle.getPoint0() < 0 || triangle.getPoint0() >= vertexCount ||
             triangle.getPoint1() < 0 || triangle.getPoint1() >= vertexCount ||
             triangle.getPoint2() < 0 || triangle.getPoint2() >= vertexCount ) {
            throw new IllegalStateException(
                "STL export rejected: face " + face.getId()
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
            areaTwice += current.x * next.y - next.x * current.y;
        }
        return areaTwice * 0.5;
    }

    private static Vector3Dd chooseFaceAnchor(_PolyhedralBoundedSolidFace face)
    {
        int i;
        for ( i = 0; i < face.getBoundariesList().size(); i++ ) {
            _PolyhedralBoundedSolidLoop loop = face.getBoundariesList().get(i);
            if ( loop != null && loop.getBoundaryStartHalfEdge() != null &&
                 loop.getBoundaryStartHalfEdge().getStartingVertex() != null ) {
                return loop.getBoundaryStartHalfEdge().getStartingVertex().getPosition();
            }
        }
        throw new IllegalStateException(
            "STL export rejected: face " + face.getId() + " has no anchor vertex");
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
