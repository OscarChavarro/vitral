package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

/**
PlanarFace is exercised here with no material, solver element or application
class: a face is built from positions only. Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/PlanarFaceTest.cpp`;
its IsTriviallyCopyable test checks a C++ only type property
(std::is_trivially_copyable) and has no Java counterpart.
*/
class PlanarFaceTest
{
    private static PlanarFace triangle()
    {
        final Vector3Dd[] p = {new Vector3Dd(0, 0, 0), new Vector3Dd(2, 0, 0), new Vector3Dd(0, 2, 0)};
        return new PlanarFace(3, p);
    }

    private static PlanarFace square()
    {
        final Vector3Dd[] p = {new Vector3Dd(0, 0, 1), new Vector3Dd(1, 0, 1), new Vector3Dd(1, 1, 1), new Vector3Dd(0, 1, 1)};
        return new PlanarFace(4, p);
    }

    // A trapezoid: an irregular quadrilateral, whose Jacobian is not constant
    private static PlanarFace trapezoid()
    {
        final Vector3Dd[] p = {new Vector3Dd(0, 0, 0), new Vector3Dd(4, 0, 0), new Vector3Dd(3, 2, 0), new Vector3Dd(1, 2, 0)};
        return new PlanarFace(4, p);
    }

    private static void expectPoint(double x, double y, double z, Vector3Dd p, double tolerance)
    {
        assertEquals(x, p.x(), tolerance);
        assertEquals(y, p.y(), tolerance);
        assertEquals(z, p.z(), tolerance);
    }

    // gtest's EXPECT_FLOAT_EQ: equal within 4 units in the last place
    private static void expectFloatEq(double expected, double actual)
    {
        assertEquals(expected, actual, 4.0 * Math.ulp(expected));
    }

    @Test
    void triangleGeometry()
    {
        // Action
        final PlanarFace face = triangle();

        // Assert
        assertTrue(face.isValid());
        assertEquals(3, face.getNumberOfVertices());
        expectFloatEq(2.0, face.getArea());
        expectPoint(0, 0, 1, face.getNormal(), 0.0);
        expectFloatEq(0.0, face.getPlaneConstant());
        assertEquals(2, face.getDominantAxis());
        assertFalse(face.hasJacobian());
        expectPoint(2.0 / 3.0, 2.0 / 3.0, 0, face.getMidPoint(), 1e-6);
    }

    @Test
    void parallelogramHasNoJacobian()
    {
        // Action
        final PlanarFace face = square();

        // Assert
        assertTrue(face.isValid());
        expectFloatEq(1.0, face.getArea());
        assertFalse(face.hasJacobian());
        expectFloatEq(-1.0, face.getPlaneConstant());

        // Action
        final double planeDistance = face.planeDistance(new Vector3Dd(0.3, 0.7, 1.0));

        // Assert
        expectFloatEq(0.0, planeDistance);
    }

    @Test
    void irregularQuadrilateralAreaAndJacobian()
    {
        // Action
        final PlanarFace face = trapezoid();

        // Assert
        assertTrue(face.isValid());
        expectFloatEq(6.0, face.getArea());
        assertTrue(face.hasJacobian());
        expectFloatEq(face.getArea(), face.getJacobianA() + 0.5 * (face.getJacobianB() + face.getJacobianC()));
    }

    @Test
    void parametersInvertTheMapping()
    {
        // 1. Arrange
        final PlanarFace[] faces = {triangle(), square(), trapezoid()};

        for ( final PlanarFace face : faces ) {
            // Action
            final Vector3Dd p = face.pointAt(0.25, 0.375);
            final Vector2Dd uv = new Vector2Dd();
            final boolean pointInside = face.parameters(p, uv);

            // Assert
            assertTrue(pointInside);
            assertEquals(0.25, uv.x(), 1e-5);
            assertEquals(0.375, uv.y(), 1e-5);
        }
    }

    @Test
    void pointsOutsideAreReportedOutside()
    {
        // 1. Arrange
        final Vector2Dd uv = new Vector2Dd();

        // Action
        final boolean firstPointInside = triangle().parameters(new Vector3Dd(1.5, 1.5, 0), uv);
        final boolean secondPointInside = square().parameters(new Vector3Dd(1.5, 0.5, 1), uv);
        final boolean thirdPointInside = trapezoid().parameters(new Vector3Dd(0.2, 1.8, 0), uv);

        // Assert
        assertFalse(firstPointInside);
        assertFalse(secondPointInside);
        assertFalse(thirdPointInside);
    }

    @Test
    void uniformMappingPreservesArea()
    {
        // 1. Arrange
        final PlanarFace face = trapezoid();
        final double h = 4.0 - (double)Math.sqrt(10.0);

        // Action
        // The line of uniform u = 0.5 splits the area in two equal halves: by
        // symmetry of the trapezoid it is the vertical line x = 2
        final Vector3Dd bottom = face.uniformPointAt(0.5, 0.0);
        final Vector3Dd top = face.uniformPointAt(0.5, 1.0);

        // The line of uniform v = 0.5 leaves half of the area (3) under it: the
        // trapezoid of height h under it has area (4 + (4 - h)) h / 2 = 3
        final Vector3Dd middle = face.uniformPointAt(0.5, 0.5);

        final Vector2Dd uv = new Vector2Dd();
        final boolean uniformPointInside =
            face.uniformParameters(face.uniformPointAt(0.3, 0.6), uv);

        // Assert
        assertEquals(2.0, bottom.x(), 1e-5);
        assertEquals(2.0, top.x(), 1e-5);
        assertEquals(h, middle.y(), 1e-5);
        assertTrue(uniformPointInside);
        assertEquals(0.3, uv.x(), 1e-5);
        assertEquals(0.6, uv.y(), 1e-5);
    }

    @Test
    void rayHit()
    {
        // 1. Arrange
        final PlanarFace face = square();
        final Vector3Dd origin = new Vector3Dd(0.5, 0.25, 3.0);

        final double[] normalDotDirection = new double[1];

        // Action
        final PlanarFace.Side firstSideFacing =
            face.sideFacing(new Vector3Dd(0, 0, -1), normalDotDirection);
        final double t = face.planeHitParameter(origin, normalDotDirection[0]);

        final Vector2Dd uv = new Vector2Dd();
        final boolean pointInside = face.parameters(new Vector3Dd(0.5, 0.25, 1.0), uv);

        // Assert
        assertEquals(PlanarFace.Side.FRONT, firstSideFacing);
        expectFloatEq(2.0, t);
        assertTrue(pointInside);
        assertEquals(0.5, uv.x(), 1e-6);
        assertEquals(0.25, uv.y(), 1e-6);

        // Action
        final PlanarFace.Side secondSideFacing =
            face.sideFacing(new Vector3Dd(0, 0, 1), normalDotDirection);
        final PlanarFace.Side thirdSideFacing =
            face.sideFacing(new Vector3Dd(1, 0, 0), normalDotDirection);

        // Assert
        assertEquals(PlanarFace.Side.BACK, secondSideFacing);
        assertEquals(PlanarFace.Side.PARALLEL, thirdSideFacing);
    }

    @Test
    void rayHitInOneCall()
    {
        // 1. Arrange
        final PlanarFace face = square();
        final Vector3Dd origin = new Vector3Dd(0.5, 0.25, 3.0);
        final Vector3Dd down = new Vector3Dd(0, 0, -1);

        final PlanarFace.RayHit hit = new PlanarFace.RayHit();

        // Same answers as the separate calls
        final double[] normalDotDirection = new double[1];

        // Action
        final boolean firstHitFound = face.rayHit(origin, down, true, false, 0.0, 10.0, hit);
        face.sideFacing(down, normalDotDirection);
        final double planeHitParameter = face.planeHitParameter(origin, normalDotDirection[0]);

        // Assert
        assertTrue(firstHitFound);
        assertEquals(PlanarFace.Side.FRONT, hit.getSide());
        expectFloatEq(2.0, hit.getDistance());
        expectFloatEq(0.5, hit.getPointX());
        expectFloatEq(0.25, hit.getPointY());
        expectFloatEq(1.0, hit.getPointZ());
        assertEquals(0.5, hit.getU(), 1e-6);
        assertEquals(0.25, hit.getV(), 1e-6);
        assertEquals(planeHitParameter, hit.getDistance());

        // Action
        final boolean secondHitFound = face.rayHit(origin, down, false, true, 0.0, 10.0, hit);
        final boolean thirdHitFound = face.rayHit(origin, down, true, false, 0.0, 1.5, hit);
        final boolean fourthHitFound = face.rayHit(origin, down, true, false, 2.5, 10.0, hit);
        final boolean fifthHitFound =
            face.rayHit(origin, new Vector3Dd(1, 0, 0), true, true, 0.0, 10.0, hit);
        final boolean sixthHitFound =
            face.rayHit(new Vector3Dd(5.0, 0.25, 3.0), down, true, false, 0.0, 10.0, hit);
        final boolean seventhHitFound =
            face.rayHit(new Vector3Dd(0.5, 0.25, -1.0), new Vector3Dd(0, 0, 1), false, true, 0.0, 10.0, hit);

        // Assert
        assertFalse(secondHitFound);  // Front side not accepted
        assertFalse(thirdHitFound);  // Too far
        assertFalse(fourthHitFound);  // Too close
        assertFalse(fifthHitFound);  // Parallel
        assertFalse(sixthHitFound);  // Outside
        assertTrue(seventhHitFound);
        assertEquals(PlanarFace.Side.BACK, hit.getSide());
    }

    @Test
    void facing()
    {
        // 1. Arrange
        final Vector3Dd[] floor = {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(1, 1, 0), new Vector3Dd(0, 1, 0)};
        final Vector3Dd[] ceiling = {new Vector3Dd(0, 0, 1), new Vector3Dd(0, 1, 1), new Vector3Dd(1, 1, 1), new Vector3Dd(1, 0, 1)};
        final Vector3Dd[] above = {new Vector3Dd(0, 0, 2), new Vector3Dd(1, 0, 2), new Vector3Dd(1, 1, 2), new Vector3Dd(0, 1, 2)};
        final PlanarFace floorFace = new PlanarFace(4, floor);
        final PlanarFace ceilingFace = new PlanarFace(4, ceiling);
        final PlanarFace aboveFace = new PlanarFace(4, above);

        // Action
        final boolean ceilingFaceFacing = floorFace.facing(ceilingFace);
        final boolean aboveFaceFacing = floorFace.facing(aboveFace);
        final boolean floorFaceFacing = floorFace.facing(floorFace);

        // Assert
        assertTrue(ceilingFaceFacing);
        assertFalse(aboveFaceFacing);  // Same orientation: one is behind the other
        assertFalse(floorFaceFacing);  // Coplanar
    }

    @Test
    void invalidFaces()
    {
        // 1. Arrange
        final Vector3Dd[] collinear = {new Vector3Dd(0, 0, 0), new Vector3Dd(1, 0, 0), new Vector3Dd(2, 0, 0)};
        final Vector3Dd[] pentagon = {new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd(), new Vector3Dd()};

        // Action
        final PlanarFace collinearFace = new PlanarFace(3, collinear);
        final PlanarFace pentagonFace = new PlanarFace(5, pentagon);
        final PlanarFace emptyFace = new PlanarFace();

        // Assert
        assertEquals(PlanarFace.BuildStatus.DEGENERATE_NORMAL, collinearFace.getStatus());
        assertEquals(PlanarFace.BuildStatus.UNSUPPORTED_VERTEX_COUNT, pentagonFace.getStatus());
        assertFalse(emptyFace.isValid());
    }
}
