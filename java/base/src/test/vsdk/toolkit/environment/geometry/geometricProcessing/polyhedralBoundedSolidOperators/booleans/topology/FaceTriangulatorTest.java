package vsdk.toolkit.environment.geometry.geometricProcessing.polyhedralBoundedSolidOperators;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolid;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.PolyhedralBoundedSolidValidationEngine;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidFace;
import vsdk.toolkit.environment.geometry.volume.polyhedralBoundedSolid.nodes._PolyhedralBoundedSolidVertex;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.offset;

/**
Division in triangles of the faces of a result whose vertices are not on one
plane. It used to cut the first corner with some area, also a reflex one,
which left a triangle upside down over the next one.
 */
class FaceTriangulatorTest
{
    /** Raises the corners of the upper side so that it is not a plane. */
    private static PolyhedralBoundedSolid withBentTop(CellSolid cells)
    {
        PolyhedralBoundedSolid solid = cells.toSolid(new Matrix4x4d());
        int i;

        for ( i = 0; i < solid.getVerticesList().size(); i++ ) {
            _PolyhedralBoundedSolidVertex v = solid.getVerticesList().get(i);
            Vector3Dd p = v.getPosition();
            if ( p.z() > 0.5 ) {
                v.setPosition(new Vector3Dd(p.x(), p.y(),
                    p.z() + 0.01 * p.x() * p.y()));
            }
        }
        return solid;
    }

    private static _PolyhedralBoundedSolidFace topOf(
        PolyhedralBoundedSolid solid)
    {
        int i;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( face.getContainingPlane().getNormal().z() > 0.5 ) {
                return face;
            }
        }
        throw new IllegalStateException("the solid has no upper side");
    }

    /** Area of the triangles on top, seen from above; none may look down. */
    private static double areaOfTriangles(PolyhedralBoundedSolid solid)
    {
        double area = 0.0;
        int i;

        for ( i = 0; i < solid.getPolygonsList().size(); i++ ) {
            _PolyhedralBoundedSolidFace face = solid.getPolygonsList().get(i);
            if ( face.getBoundariesList().get(0).getHalfEdgesList().size() != 3 ) {
                continue;
            }
            Vector3Dd p = face.getBoundariesList().get(0).getHalfEdgesList().get(0)
                .getStartingVertex().getPosition();
            Vector3Dd q = face.getBoundariesList().get(0).getHalfEdgesList().get(1)
                .getStartingVertex().getPosition();
            Vector3Dd r = face.getBoundariesList().get(0).getHalfEdgesList().get(2)
                .getStartingVertex().getPosition();
            double twice = q.subtract(p).crossProduct(r.subtract(p)).z();
            assertThat(twice).isGreaterThan(0.0);
            area += twice / 2.0;
        }
        return area;
    }

    @Test
    void given_bentFaceWithAReflexCorner_when_triangulated_then_noTriangleIsUpsideDown()
    {
        // 1. Arrange
        PolyhedralBoundedSolid solid = withBentTop(
            CellSolid.ofBoxes(0, 0, 0, 2, 1, 1, 0, 1, 0, 1, 2, 1));

        // Action
        int added = _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid,
            topOf(solid));

        // Assert
        assertThat(added).isEqualTo(3);
        assertThat(areaOfTriangles(solid)).isCloseTo(3.0, offset(1.0e-12));
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            solid)).isTrue();
    }

    @Test
    void given_bentFaceWithAHole_when_triangulated_then_theHoleStaysOpen()
    {
        // 1. Arrange
        CellSolid frame = CellSolid.ofBoxes(0, 0, 0, 3, 3, 1);
        frame.set(1, 1, 0, 2, 2, 1, false);
        PolyhedralBoundedSolid solid = withBentTop(frame);

        // Action
        int added = _PolyhedralBoundedSolidFaceTriangulator.triangulate(solid,
            topOf(solid));

        // Assert
        assertThat(added).isEqualTo(7);
        assertThat(areaOfTriangles(solid)).isCloseTo(8.0, offset(1.0e-12));
        assertThat(PolyhedralBoundedSolidValidationEngine.validateStrict(
            solid)).isTrue();
    }

    @Test
    void given_bentFaceWithTwoHoles_when_triangulated_then_bothStayOpen()
    {
        // 1. Arrange
        CellSolid grid = CellSolid.ofBoxes(0, 0, 0, 4, 4, 1);
        grid.set(1, 1, 0, 2, 2, 1, false);
        grid.set(2, 2, 0, 3, 3, 1, false);
        grid.set(1, 2, 0, 2, 3, 1, false);
        CellSolid twoHoles = CellSolid.ofBoxes(0, 0, 0, 4, 4, 1);
        twoHoles.set(1, 0, 0, 2, 1, 1, false);
        twoHoles.set(1, 2, 0, 2, 3, 1, false);

        // Action
        PolyhedralBoundedSolid oneWideHole = withBentTop(grid);
        _PolyhedralBoundedSolidFaceTriangulator.triangulate(oneWideHole,
            topOf(oneWideHole));
        PolyhedralBoundedSolid notchAndHole = withBentTop(twoHoles);
        _PolyhedralBoundedSolidFaceTriangulator.triangulate(notchAndHole,
            topOf(notchAndHole));

        // Assert
        assertThat(areaOfTriangles(oneWideHole)).isCloseTo(13.0,
            offset(1.0e-12));
        assertThat(areaOfTriangles(notchAndHole)).isCloseTo(14.0,
            offset(1.0e-12));
    }
}
