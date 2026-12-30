package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgExactQuadricTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgExactQuadricTest
{
    @Test
    void IndependentRationalHomogeneousTransforms()
    {
        // Action
        // The statements of csg_quadric_reference.inc, read at test time.
        final java.util.List<CsgReferenceInclude.QuadricCase> cases = CsgReferenceInclude.quadricCases();

        // Assert
        expectEq(50, cases.size());

        for (CsgReferenceInclude.QuadricCase c : cases) {
            // 1. Arrange
            Matrix4x4d forward = Matrix4x4d.identityMatrix();
            for (int k=0;k<c.values.length;++k) forward = forward.withVal(c.rows[k],c.columns[k],c.values[k]);
            double[] result = new double[10];

            // Action
            final boolean worldSucceeded = CsgExactQuadric.world(c.local,forward,result);

            // Assert
            expectTrue(worldSucceeded);
            for (int i=0;i<10;++i) expectDoubleEq(c.expected[i],result[i]);
        }
    }

    @Test
    void RejectsUnrepresentableIntermediateAtomically()
    {
        // 1. Arrange
        final double[] local = {1,1,1,Double.MIN_VALUE,0,0,0,0,0,-1};
        double[] result = {11,12,13,14,15,16,17,18,19,20};

        // Action
        final boolean worldSucceeded = CsgExactQuadric.world(local,Matrix4x4d.identityMatrix(),result);

        // Assert
        expectFalse(worldSucceeded);
        for (int i=0;i<10;++i) expectDoubleEq(11+i, result[i]);
    }
}
