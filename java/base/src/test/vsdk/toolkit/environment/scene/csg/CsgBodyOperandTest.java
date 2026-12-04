package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgBodyOperandTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgBodyOperandTest
{
    @Test
    void StructuralTraversalFollowsThePlacedGeometryOptIn()
    {
        // 1. Arrange
        SimpleBody plain = new SimpleBody();
        CsgBody composed = new CsgBody(CsgOperation.UNION, CsgBodyEvaluator.ROTH);
        CsgBodyOperand composedView = new CsgBodyOperand(composed);
        plain.setGeometry(new Sphere(1));
        CsgBodyOperand plainView = new CsgBodyOperand(plain);

        // Action
        boolean plainSafe = plain.isStructuralTraversalSafe();
        boolean plainViewSafe = plainView.isStructuralTraversalSafe();
        boolean composedViewSafe = composedView.isStructuralTraversalSafe();

        // Assert
        expectTrue(plainSafe);
        expectTrue(plainViewSafe);
        expectFalse(composedViewSafe);
    }
}
