package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.GeometryBounds;
import vsdk.toolkit.environment.geometry.element.GeometryContainment;
import vsdk.toolkit.environment.geometry.surface.TriangleMesh;
import vsdk.toolkit.environment.geometry.volume.Cone;
import vsdk.toolkit.environment.geometry.volume.PlanarHalfSpace;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.scene.AffinePlacementStatus;
import vsdk.toolkit.environment.scene.SimpleBody;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectGe;
import static vsdk.toolkit.GTestAssertions.expectLe;
import static vsdk.toolkit.GTestAssertions.expectLt;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/ConservativeBoundsTest.cpp`;
each test method has the name of its cpp test.
*/
class ConservativeBoundsTest
{
    // Exact comparison of a binary64 bound with a sum of products, standing in
    // for the cpp `long double` accumulation: the sum is kept as an unevaluated
    // pair (hi, lo) built with error-free transformations. The product error
    // uses Dekker's TwoProduct with Veltkamp splitting (no fused multiply-add,
    // as the Java port rules require; exact for the finite operands used here).
    private static double twoProductError(double a, double b, double product) {
        final double split = 134217729.0; // 2^27 + 1
        final double ca = split*a, ah = ca - (ca - a), al = a - ah;
        final double cb = split*b, bh = cb - (cb - b), bl = b - bh;
        return ((ah*bh - product) + ah*bl + al*bh) + al*bl;
    }

    private static double[] exactAffineRow(Matrix4x4d placement, int row, double[] p) {
        double hi = placement.get(row,3), lo = 0;
        for (int column = 0; column < 3; ++column) {
            final double product = placement.get(row,column) * p[column];
            final double productError = twoProductError(placement.get(row,column), p[column], product);
            final double sum = hi + product;
            final double bp = sum - hi;
            final double sumError = (hi - (sum - bp)) + (product - bp);
            hi = sum; lo += sumError + productError;
            final double renormalized = hi + lo;
            lo = lo - (renormalized - hi);
            hi = renormalized;
        }
        return new double[] {hi, lo};
    }

    private static boolean boundBelow(double bound, double[] value)
    { return bound < value[0] || (bound == value[0] && value[1] >= 0); }

    private static boolean boundAbove(double bound, double[] value)
    { return bound > value[0] || (bound == value[0] && value[1] <= 0); }

    @Test
    void PlacedBoundsEncloseExactCornersAndStayExactWhenRepresentable()
    {
        // 1. Arrange
        GeometryBounds local = new GeometryBounds();
        final boolean localFiniteSet =
            local.setFinite(new Vector3Dd(-0.1,-0.3,0.7), new Vector3Dd(0.2,0.9,1.3));
        final Matrix4x4d placement = new Matrix4x4d().translation(0.1,-0.7,0.3).multiply(
            Matrix4x4d.identityMatrix().withVal(0,1,0.3).withVal(1,2,-0.7).withVal(2,0,0.1));
        final GeometryBounds placed = local.transformed(placement);
        final double[] lo = {placed.getMinimum().x(), placed.getMinimum().y(), placed.getMinimum().z()};
        final double[] hi = {placed.getMaximum().x(), placed.getMaximum().y(), placed.getMaximum().z()};
        GeometryBounds unit = new GeometryBounds();
        final boolean unitFiniteSet = unit.setFinite(new Vector3Dd(-1,-1,-1), new Vector3Dd(1,1,1));

        // Action
        final GeometryBounds shifted = unit.transformed(new Matrix4x4d().translation(10,0,0).multiply(new Matrix4x4d().scale(2,3,1)));

        // Assert
        expectTrue(localFiniteSet);
        expectEq(GeometryBounds.Kind.Finite, placed.getKind());
        for (int corner = 0; corner < 8; ++corner) {
            final double[] p = {(corner & 1)!=0 ? 0.2 : -0.1, (corner & 2)!=0 ? 0.9 : -0.3, (corner & 4)!=0 ? 1.3 : 0.7};
            for (int row = 0; row < 3; ++row) {
                final double[] value = exactAffineRow(placement, row, p);
                expectTrue(boundBelow(lo[row], value));
                expectTrue(boundAbove(hi[row], value));
            }
        }
        expectTrue(unitFiniteSet);
        expectEq(8, shifted.getMinimum().x());
        expectEq(12, shifted.getMaximum().x());
        expectEq(-3, shifted.getMinimum().y());
        expectEq(3, shifted.getMaximum().y());
    }

    @Test
    void IntersectionInflationAndBallExclusionStayConservative()
    {
        // 1. Arrange
        GeometryBounds a = new GeometryBounds();
        GeometryBounds b = new GeometryBounds();
        GeometryBounds unknown = new GeometryBounds();
        GeometryBounds unbounded = new GeometryBounds();
        GeometryBounds empty = new GeometryBounds();
        final boolean aFiniteSet = a.setFinite(new Vector3Dd(0,0,0), new Vector3Dd(2,2,2));
        final boolean bFiniteSet = b.setFinite(new Vector3Dd(1,1,1), new Vector3Dd(3,3,3));
        unbounded.setUnbounded();
        empty.setEmpty();
        final GeometryBounds both = a.intersecting(b);
        GeometryBounds far = new GeometryBounds();

        // Action
        final GeometryBounds firstIntersecting = a.intersecting(unknown);
        final GeometryBounds secondIntersecting = unbounded.intersecting(a);
        final GeometryBounds thirdIntersecting = unknown.intersecting(unknown);
        final boolean farFiniteSet = far.setFinite(new Vector3Dd(5,5,5), new Vector3Dd(6,6,6));
        final GeometryBounds fourthIntersecting = a.intersecting(far);
        final GeometryBounds grown = a.inflated(0.1);
        final boolean isFirstBallExcluded = a.excludesBall(new Vector3Dd(2.2,1,1), 0.1);
        final boolean isSecondBallExcluded = a.excludesBall(new Vector3Dd(2.05,1,1), 0.1);
        final boolean isThirdBallExcluded = a.excludesBall(new Vector3Dd(1,1,1), 0.1);
        final boolean isFourthBallExcluded = a.excludesBall(new Vector3Dd(2.08,2.08,1), 0.1);
        final boolean isFifthBallExcluded = empty.excludesBall(new Vector3Dd(), 1);
        final boolean isSixthBallExcluded = unbounded.excludesBall(new Vector3Dd(100,0,0), 0.1);
        final boolean isSeventhBallExcluded = unknown.excludesBall(new Vector3Dd(100,0,0), 0.1);

        // Assert
        expectTrue(aFiniteSet);
        expectTrue(bFiniteSet);
        expectEq(1, both.getMinimum().x());
        expectEq(2, both.getMaximum().x());
        expectEq(GeometryBounds.Kind.Finite, firstIntersecting.getKind());
        expectEq(GeometryBounds.Kind.Finite, secondIntersecting.getKind());
        expectEq(GeometryBounds.Kind.Unsupported, thirdIntersecting.getKind());
        expectTrue(farFiniteSet);
        expectEq(GeometryBounds.Kind.Empty, fourthIntersecting.getKind());
        expectLe(grown.getMinimum().x(), -0.1);
        expectGe(grown.getMaximum().x(), 2.1);
        expectTrue(isFirstBallExcluded);
        expectFalse(isSecondBallExcluded);
        expectFalse(isThirdBallExcluded);
        // Corner distance sqrt(2)*0.08 = 0.113 exceeds 0.1; per-axis checks would not.
        expectTrue(isFourthBallExcluded);
        expectTrue(isFifthBallExcluded);
        expectFalse(isSixthBallExcluded);
        expectFalse(isSeventhBallExcluded);
    }

    @Test
    void CsgBoundsFollowBooleanOperationsAndPlacement()
    {
        // 1. Arrange
        SimpleBody left = new SimpleBody();
        SimpleBody right = new SimpleBody();
        SimpleBody plane = new SimpleBody();
        SimpleBody mesh = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5,0,0));
        plane.setGeometry(new PlanarHalfSpace(1,0,0,0));
        mesh.setGeometry(new TriangleMesh());
        CsgBodyOperand a = new CsgBodyOperand(left);
        CsgBodyOperand b = new CsgBodyOperand(right);
        CsgBodyOperand c = new CsgBodyOperand(plane);
        CsgBodyOperand m = new CsgBodyOperand(mesh);
        GeometryBounds bounds = new GeometryBounds();
        CsgTree join = new CsgTree(CsgOperation.UNION);
        CsgTree meet = new CsgTree(CsgOperation.INTERSECTION);
        CsgTree cut = new CsgTree(CsgOperation.DIFFERENCE);
        final boolean joinAAdded = join.addOperand(a);
        final boolean joinBAdded = join.addOperand(b);
        final boolean meetAAdded = meet.addOperand(a);
        final boolean meetBAdded = meet.addOperand(b);
        final boolean meetCAdded = meet.addOperand(c);
        final boolean cutBAdded = cut.addOperand(b);
        final boolean cutCAdded = cut.addOperand(c);

        // Action
        CsgSolidBounds.query(join, bounds);

        // Assert
        expectTrue(joinAAdded);
        expectTrue(joinBAdded);
        expectTrue(meetAAdded);
        expectTrue(meetBAdded);
        expectTrue(meetCAdded);
        expectTrue(cutBAdded);
        expectTrue(cutCAdded);
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().x(), -1);
        expectGe(bounds.getMaximum().x(), 2.5);

        // Action
        CsgSolidBounds.query(meet, bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Finite, bounds.getKind());
        expectLe(bounds.getMinimum().x(), 0.5);
        expectGe(bounds.getMaximum().x(), 1);
        expectLt(bounds.getMaximum().x(), 1.01);

        // Action
        CsgSolidBounds.query(cut, bounds);
        CsgPlacedExpression placed = new CsgPlacedExpression(join);
        final Matrix4x4d forward = new Matrix4x4d().translation(0,10,0).multiply(new Matrix4x4d().scale(1,2,1));
        final AffinePlacementStatus placementStatus =
            placed.setAffinePlacement(forward, forward.inverse());
        CsgTree root = new CsgTree(CsgOperation.UNION);
        final boolean placedAdded = root.addOperand(placed);

        // Assert
        expectLe(bounds.getMinimum().x(), 0.5);
        expectGe(bounds.getMaximum().x(), 2.5);
        expectEq(AffinePlacementStatus.Valid, placementStatus);
        expectTrue(placedAdded);

        // Action
        CsgSolidBounds.query(root, bounds);
        // A surface has no solid bounds; a union with it stays unknown.
        CsgTree withSurface = new CsgTree(CsgOperation.UNION);
        final boolean withSurfaceAAdded = withSurface.addOperand(a);
        final boolean mAdded = withSurface.addOperand(m);

        // Assert
        expectLe(bounds.getMinimum().y(), 8);
        expectGe(bounds.getMaximum().y(), 12);
        expectTrue(withSurfaceAAdded);
        expectTrue(mAdded);

        // Action
        CsgSolidBounds.query(withSurface, bounds);

        // Assert
        expectEq(GeometryBounds.Kind.Unsupported, bounds.getKind());
    }

    @Test
    void LeafCullingDecidesOnlyProvenDisjointSolids()
    {
        // 1. Arrange
        SimpleBody cone = new SimpleBody();
        SimpleBody mesh = new SimpleBody();
        cone.setGeometry(new Cone(1,1,1));
        mesh.setGeometry(new TriangleMesh());
        CsgBodyOperand c = new CsgBodyOperand(cone);
        CsgBodyOperand m = new CsgBodyOperand(mesh);
        CsgTree solid = new CsgTree(CsgOperation.UNION);
        CsgTree surface = new CsgTree(CsgOperation.UNION);
        final boolean cAdded = solid.addOperand(c);
        final boolean mAdded = surface.addOperand(m);

        // Action
        final GeometryContainment firstContainment =
            CsgPointClassification.classify(solid, new Vector3Dd(10,0,0), 0.1);
        final GeometryContainment secondContainment =
            CsgPointClassification.classify(solid, new Vector3Dd(0,0,0.5), 0.1);
        final GeometryContainment thirdContainment =
            CsgPointClassification.classify(surface, new Vector3Dd(10,0,0), 0.1);

        // Assert
        expectTrue(cAdded);
        expectTrue(mAdded);
        // The cone has no certified containment, but its certified bounds prove
        // that a distant ball is outside.
        expectEq(GeometryContainment.Outside, firstContainment);
        expectEq(GeometryContainment.Unsupported, secondContainment);
        // An open surface never acquires an exterior from its bounds.
        expectEq(GeometryContainment.Unsupported, thirdContainment);
    }
}
