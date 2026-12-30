package vsdk.toolkit.mathCore.linealAlgebra;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/mathCore/linealAlgebra/Matrix2x2Test.cpp`;
each test method has the name of its cpp test, and the `given_` ones only exist
in Java.
*/
class Matrix2x2Test
{
    @Test
    void IdentityAndAccessors()
    {
        // 1. Arrange
        final Matrix2x2 identity = new Matrix2x2();

        // Action
        final Matrix2x2 m = new Matrix2x2(0.5, 0.25, -1.0, 2.0, 3.0, -4.0);

        // Assert
        expectEq(identity.get(0, 0), 1.0);
        expectEq(identity.get(0, 1), 0.0);
        expectEq(identity.get(1, 0), 0.0);
        expectEq(identity.get(1, 1), 1.0);
        expectEq(identity.getTranslation(0), 0.0);
        expectEq(m.get(1, 0), -1.0);
        expectEq(m.getTranslation(1), -4.0);
    }

    @Test
    void TransformPoint()
    {
        // 1. Arrange
        final Matrix2x2 m = new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
        final Matrix2x2 g = new Matrix2x2(0.3, 0.7, 1.1, 1.3, 0.2, 0.9);

        // Action
        final Vector2Dd p = m.transformPoint(new Vector2Dd(1.0, 1.0));
        final Vector2Dd q = g.transformPoint(new Vector2Dd(0.6, 0.1));

        // Assert
        expectEq(p.x(), 1.0);
        expectEq(p.y(), 0.5);
        expectEq(q.x(), 0.3 * 0.6 + 0.7 * 0.1 + 0.2);
        expectEq(q.y(), 1.1 * 0.6 + 1.3 * 0.1 + 0.9);
    }

    @Test
    void MultiplyComposes()
    {
        // 1. Arrange
        final Matrix2x2 a = new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.5, 0.0);
        final Matrix2x2 b = new Matrix2x2(0.5, 0.0, 0.0, 0.5, 0.0, 0.5);
        final Vector2Dd p = new Vector2Dd(0.3, 0.6);

        // Action
        final Vector2Dd composed = a.multiply(b).transformPoint(p);
        final Vector2Dd stepwise = a.transformPoint(b.transformPoint(p));
        final Matrix2x2 product = new Matrix2x2().multiply(a);

        // Assert
        expectEq(composed.x(), stepwise.x());
        expectEq(composed.y(), stepwise.y());
        expectTrue(product.equals(a));
    }

    @Test
    void given_transform_when_compared_then_everyCoefficientCounts()
    {
        // 1. Arrange
        final double[] c = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
        final Matrix2x2 original = new Matrix2x2(c[0], c[1], c[2], c[3], c[4], c[5]);

        // Action
        final Matrix2x2 copy = new Matrix2x2(original);

        // Assert
        assertThat(copy).isEqualTo(original).hasSameHashCodeAs(original).isNotSameAs(original);
        assertThat(original).isEqualTo(original).isNotEqualTo(null).isNotEqualTo("matrix");
        for ( int i = 0; i < c.length; i++ ) {
            final double[] d = c.clone();
            d[i] = -1.0;
            assertThat(new Matrix2x2(d[0], d[1], d[2], d[3], d[4], d[5])).isNotEqualTo(original);
        }
    }

    @Test
    void given_negativeZeros_when_compared_then_equalTransformsHaveEqualHash()
    {
        // 1. Arrange
        final Matrix2x2 positive = new Matrix2x2(1.0, 0.0, 0.0, 1.0, 0.0, 0.0);

        // Action
        final Matrix2x2 negative = new Matrix2x2(1.0, -0.0, -0.0, 1.0, -0.0, -0.0);

        // Assert
        assertThat(negative).isEqualTo(positive).hasSameHashCodeAs(positive);
    }
}
