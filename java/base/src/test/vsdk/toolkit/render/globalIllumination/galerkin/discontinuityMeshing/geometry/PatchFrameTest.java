package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.geometry;

import org.junit.jupiter.api.Test;
import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.PlanarFace;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectNear;

/**
The frame of a patch: an orthonormal frame whose plane is the one of the patch.
*/
class PatchFrameTest {
    private static final double TOLERANCE = 1.0e-12;

    @Test
    void defaultFrameIsTheOneOfTheWorld() {
        // Arrange
        final PatchFrame frame = new PatchFrame();

        // Act
        final Vector2Dd p = frame.toPlane(new Vector3Dd(3, 4, 5));
        final Vector3Dd q = frame.toSpace(new Vector2Dd(3, 4));

        // Assert
        expectDoubleEq(3.0, p.x());
        expectDoubleEq(4.0, p.y());
        expectDoubleEq(3.0, q.x());
        expectDoubleEq(4.0, q.y());
        expectDoubleEq(0.0, q.z());
    }

    @Test
    void frameOfAFaceIsOrthonormalAndKeepsLengths() {
        // Arrange: a tilted triangle
        final Vector3Dd[] positions = {new Vector3Dd(1, 2, 3), new Vector3Dd(4, 1, 5), new Vector3Dd(2, 6, 4)};
        final PlanarFace face = new PlanarFace(3, positions);

        // Act
        final PatchFrame frame = new PatchFrame(face);

        // Assert
        expectNear(1.0, frame.getXAxis().length(), TOLERANCE);
        expectNear(1.0, frame.getYAxis().length(), TOLERANCE);
        expectNear(0.0, frame.getXAxis().dotProduct(frame.getYAxis()), TOLERANCE);
        expectNear(1.0, frame.getXAxis().crossProduct(frame.getYAxis()).dotProduct(face.getNormal()), TOLERANCE);
        expectNear(1.0, frame.getNormal().dotProduct(face.getNormal()), TOLERANCE);
        expectNear(0.0, face.getNormal().dotProduct(frame.getOrigin()) + face.getPlaneConstant(), 1.0e-9);
        for ( int i = 0; i < 3; i++ ) {
            final Vector2Dd p = frame.toPlane(positions[i]);
            final Vector2Dd q = frame.toPlane(positions[(i + 1) % 3]);
            expectNear(0.0, frame.toSpace(p).distance(positions[i]), 1.0e-9);
            expectNear(positions[i].distance(positions[(i + 1) % 3]), q.subtract(p).length(), 1.0e-9);
        }
    }
}
