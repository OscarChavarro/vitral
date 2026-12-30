package vsdk.toolkit.environment.geometry.element;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.volume.Box;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.SimpleBody;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/element/GeometryBoundsTest.cpp`;
each test method has the name of its cpp test.
*/
class GeometryBoundsTest
{
    @Test
    void TransformsAllCornersAndReportsInvalidPlacement()
    {
        // 1. Arrange
        GeometryBounds local = new GeometryBounds();
        final boolean finiteSet = local.setFinite(new Vector3Dd(1,2,3), new Vector3Dd(3,4,5));
        Matrix4x4d placement = Matrix4x4d.identityMatrix().withVal(0,0,-1)
            .withVal(0,1,2).withVal(0,3,10);

        // Action
        final GeometryBounds world = local.transformed(placement);

        // Assert
        expectTrue(finiteSet);
        expectEq(GeometryBounds.Kind.Finite, world.getKind());
        expectDoubleEq(11, world.getMinimum().x());
        expectDoubleEq(17, world.getMaximum().x());
        expectDoubleEq(2, world.getMinimum().y());
        expectDoubleEq(4, world.getMaximum().y());
        expectDoubleEq(3, world.getMinimum().z());
        expectDoubleEq(5, world.getMaximum().z());

        // Action
        final GeometryBounds firstTransformed = local.transformed(placement.withVal(3,0,1));
        final GeometryBounds secondTransformed =
            local.transformed(placement.withVal(0,0,Double.POSITIVE_INFINITY));
        GeometryBounds empty = new GeometryBounds();
        empty.setEmpty();
        final GeometryBounds thirdTransformed = empty.transformed(placement);
        GeometryBounds unbounded = new GeometryBounds();
        unbounded.setUnbounded();
        final GeometryBounds fourthTransformed = unbounded.transformed(placement);

        // Assert
        expectEq(GeometryBounds.Kind.Indeterminate, firstTransformed.getKind());
        expectEq(GeometryBounds.Kind.Indeterminate, secondTransformed.getKind());
        expectEq(GeometryBounds.Kind.Empty, thirdTransformed.getKind());
        expectEq(GeometryBounds.Kind.Unbounded, fourthTransformed.getKind());
    }

    @Test
    void BodyUsesItsPlacementAndGeometry()
    {
        // 1. Arrange
        SimpleBody body = new SimpleBody();
        body.setGeometry(new Sphere(2));
        body.setPosition(new Vector3Dd(5,0,0));
        body.setScale(new Vector3Dd(-2,1,1));
        GeometryBounds bounds = new GeometryBounds();

        // Action
        body.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectDoubleEq(1, bounds.getMinimum().x());
        expectDoubleEq(9, bounds.getMaximum().x());
        expectDoubleEq(-2, bounds.getMinimum().y());
        expectDoubleEq(2, bounds.getMaximum().y());

        // Action
        SimpleBody empty = new SimpleBody();
        empty.getWorldBounds(bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Empty, bounds.getKind());
    }

    @Test
    void EnclosingPreservesUnknownAndUnboundedStates()
    {
        // 1. Arrange
        GeometryBounds first = new GeometryBounds();
        GeometryBounds second = new GeometryBounds();
        GeometryBounds empty = new GeometryBounds();
        GeometryBounds unknown = new GeometryBounds();
        GeometryBounds indeterminate = new GeometryBounds();
        GeometryBounds unbounded = new GeometryBounds();
        final boolean firstFiniteSet = first.setFinite(new Vector3Dd(-2,1,3), new Vector3Dd(1,4,5));
        final boolean secondFiniteSet = second.setFinite(new Vector3Dd(0,-3,4), new Vector3Dd(5,2,7));
        empty.setEmpty();
        indeterminate.setIndeterminate();
        unbounded.setUnbounded();

        // Action
        final GeometryBounds combined = first.enclosing(second);

        // Assert
        expectTrue(firstFiniteSet);
        expectTrue(secondFiniteSet);
        expectEq(GeometryBounds.Kind.Finite, combined.getKind());
        expectDoubleEq(-2, combined.getMinimum().x());
        expectDoubleEq(-3, combined.getMinimum().y());
        expectDoubleEq(7, combined.getMaximum().z());

        // Action
        final GeometryBounds emptyEnclosing = empty.enclosing(first);
        final GeometryBounds firstEnclosing = first.enclosing(unbounded);
        final GeometryBounds unboundedEnclosing = unbounded.enclosing(unknown);
        final GeometryBounds unknownEnclosing = unknown.enclosing(indeterminate);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, emptyEnclosing.getKind());
        expectEq(GeometryBounds.Kind.Unbounded, firstEnclosing.getKind());
        expectEq(GeometryBounds.Kind.Unsupported, unboundedEnclosing.getKind());
        expectEq(GeometryBounds.Kind.Indeterminate, unknownEnclosing.getKind());
    }

    @Test
    void ExplicitStatesAndSphereBounds()
    {
        // 1. Arrange
        Sphere sphere = new Sphere(2);

        // Action
        GeometryBounds bounds = new GeometryBounds();

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unsupported);

        // Action
        sphere.getBounds(bounds);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);
        expectDoubleEq(-2, bounds.getMinimum().x());
        expectDoubleEq(2, bounds.getMaximum().z());

        // Action
        Box box = new Box(1,1,1);
        box.getBounds(bounds);

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Finite);

        // Action
        bounds.setEmpty();

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Empty);

        // Action
        bounds.setUnbounded();

        // Assert
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Unbounded);

        // Action
        boolean firstFiniteSet = bounds.setFinite(new Vector3Dd(2,0,0), new Vector3Dd(1,1,1));

        // Assert
        assertThat(firstFiniteSet).isFalse();
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);

        // Action
        boolean secondFiniteSet =
            bounds.setFinite(new Vector3Dd(), new Vector3Dd(Double.POSITIVE_INFINITY,1,1));

        // Assert
        assertThat(secondFiniteSet).isFalse();
        assertThat(bounds.getKind()).isEqualTo(GeometryBounds.Kind.Indeterminate);
    }
}
