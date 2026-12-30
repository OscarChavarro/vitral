package vsdk.toolkit.environment.scene.csg;

import java.util.ArrayList;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.RayQueryWorkspace;
import vsdk.toolkit.environment.geometry.element.Ray;
import vsdk.toolkit.environment.geometry.element.RayCrossingQuery;
import vsdk.toolkit.environment.geometry.element.RayHit;
import vsdk.toolkit.environment.geometry.element.RaySolidQueryStatus;
import vsdk.toolkit.environment.geometry.volume.Sphere;
import vsdk.toolkit.environment.material.SimpleMaterial;
import vsdk.toolkit.environment.scene.SimpleBody;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
Results of the CSG ray queries which are copied, and the small queries of the
bodies and views, with a sphere of radius 1 minus the same sphere moved by 1.5.
*/
class CsgResultCopiesTest
{
    private SimpleBody right;
    private CsgBodyOperand leftOperand;
    private CsgBodyOperand rightOperand;
    private CsgTree difference;
    private Ray alongX;

    @BeforeEach
    void createDifference()
    {
        final SimpleBody left = new SimpleBody();
        right = new SimpleBody();
        left.setGeometry(new Sphere(1));
        right.setGeometry(new Sphere(1));
        right.setPosition(new Vector3Dd(1.5, 0, 0));
        leftOperand = new CsgBodyOperand(left);
        rightOperand = new CsgBodyOperand(right);
        difference = new CsgTree(CsgOperation.DIFFERENCE);
        difference.addOperand(leftOperand);
        difference.addOperand(rightOperand);
        alongX = Ray.fromAffine(new Vector3Dd(-3, 0, 0), new Vector3Dd(1, 0, 0));
    }

    private void assertDifference(CsgRayClassification result)
    {
        assertThat(result.getSolid().getBoundaries().size()).isEqualTo(2);
        assertThat(result.getSolid().getBoundaries().get(0).getT()).isEqualTo(2);
        assertThat(result.getSolid().getBoundaries().get(1).getT()).isEqualTo(3.5);
        assertThat(result.getLeaves().size()).isEqualTo(2);
        assertThat(result.getLeaves().get(1).getPath().getOperand(0)).isSameAs(rightOperand);
        assertThat(result.getOwnerGroupCount()).isEqualTo(2);
        assertThat(result.getOwner(0, 0).getLeafIndex()).isEqualTo(0);
        assertThat(result.getOwner(1, 0).getLeafIndex()).isEqualTo(1);
        assertThat(result.getVersions().isCurrent()).isTrue();
    }

    private static void assertEvents(CsgRaySurfaceEvents events)
    {
        assertThat(events.size()).isEqualTo(2);
        assertThat(events.getT(0)).isEqualTo(2);
        assertThat(events.getT(1)).isEqualTo(3.5);
        assertThat(events.getLeaves().size()).isEqualTo(2);
        assertThat(events.get(1).getLeafIndex()).isEqualTo(1);
        assertThat(events.getVersions().isCurrent()).isTrue();
    }

    @Test
    void given_aClassification_when_copied_then_theCopyDoesNotDependOnIt()
    {
        // 1. Arrange
        final CsgRayClassification original = new CsgRayClassification();
        final CsgRayClassification assigned = new CsgRayClassification();
        assertThat(CsgRothRayClassifier.classify(difference, alongX, new RayCrossingQuery(0, 20), original))
            .isEqualTo(RaySolidQueryStatus.Supported);

        // Action
        final CsgRayClassification copy = new CsgRayClassification(original);
        assigned.assign(original);
        assigned.assign(assigned);
        original.clear();

        // Assert
        assertDifference(copy);
        assertDifference(assigned);
        assertThat(original.getLeaves().size()).isEqualTo(0);

        // Action
        right.setPosition(new Vector3Dd(1.4, 0, 0));

        // Assert
        assertThat(copy.getVersions().isCurrent()).isFalse();
        assertThat(assigned.getVersions().isCurrent()).isFalse();
    }

    @Test
    void given_theSurfaceEvents_when_copied_then_theCopyDoesNotDependOnThem()
    {
        // 1. Arrange
        final CsgRaySurfaceEvents original = new CsgRaySurfaceEvents();
        final CsgRaySurfaceEvents assigned = new CsgRaySurfaceEvents();
        assertThat(CsgCrossingMembershipFilter.select(difference, alongX, new RayCrossingQuery(0, 20), 1e-9,
            original)).isEqualTo(RaySolidQueryStatus.Supported);

        // Action
        final CsgRaySurfaceEvents copy = new CsgRaySurfaceEvents(original);
        assigned.assign(original);
        assigned.assign(assigned);
        original.clear();

        // Assert
        assertEvents(copy);
        assertEvents(assigned);
        assertThat(original.size()).isEqualTo(0);
    }

    // The leaves are a, b and c in the order of the traversal of a - (b + c)
    @Test
    void given_theStateOfTheLeaves_when_evaluated_then_isTheOneOfTheExpression()
    {
        // 1. Arrange
        final CsgTree holes = new CsgTree(CsgOperation.UNION);
        final CsgTree root = new CsgTree(CsgOperation.DIFFERENCE);
        assertThat(holes.addOperand(leftOperand)).isTrue();
        assertThat(holes.addOperand(rightOperand)).isTrue();
        assertThat(root.addOperand(leftOperand)).isTrue();
        assertThat(root.addOperand(holes)).isTrue();

        for ( int state = 0; state < 8; state++ ) {
            final boolean inA = (state & 1) != 0;
            final boolean inB = (state & 2) != 0;
            final boolean inC = (state & 4) != 0;
            final ArrayList<Boolean> states = new ArrayList<>();
            states.add(inA);
            states.add(inB);
            states.add(inC);

            // Action
            final boolean isInside = CsgRothRayClassifier.isInside(root, states);

            // Assert
            assertThat(isInside).isEqualTo(inA && !(inB || inC));
        }
    }

    @Test
    void given_views_when_theirPlacementIsAsked_then_onlyThePlacedOneMoves()
    {
        // 1. Arrange
        final CsgPlacedExpression placed = new CsgPlacedExpression(difference);
        placed.setAffinePlacement(new Matrix4x4d().translation(3, 0, 0), new Matrix4x4d().translation(-3, 0, 0));

        // Action
        final Matrix4x4d ofTheTree = difference.getAffinePlacement();
        final Matrix4x4d ofTheView = placed.getAffinePlacement();

        // Assert
        assertThat(ofTheTree.get(0, 3)).isEqualTo(0);
        assertThat(ofTheView.get(0, 3)).isEqualTo(3);
        assertThat(placed.getGeometry()).isNull();
        assertThat(difference.getGeometry()).isNull();
    }

    @Test
    void given_aBody_when_itsToleranceIsInvalid_then_itKeepsTheOneItHad()
    {
        // 1. Arrange
        final CsgBody body = new CsgBody(CsgOperation.UNION, CsgBodyEvaluator.CROSSING_MEMBERSHIP);

        // Action
        final boolean isSet = body.setMembershipTolerance(0.25);
        final boolean isNegativeSet = body.setMembershipTolerance(-1);
        final boolean isNanSet = body.setMembershipTolerance(Double.NaN);

        // Assert
        assertThat(isSet).isTrue();
        assertThat(isNegativeSet).isFalse();
        assertThat(isNanSet).isFalse();
        assertThat(body.getMembershipTolerance()).isEqualTo(0.25);
        assertThat(body.getEvaluator()).isEqualTo(CsgBodyEvaluator.CROSSING_MEMBERSHIP);
    }

    // The appearance 0 is the one of the body, and there is one for each leaf
    @Test
    void given_aBodyWithTwoLeaves_when_itsAppearancesAreAsked_then_theOthersAreItsOwn()
    {
        // 1. Arrange
        final CsgBody body = new CsgBody(CsgOperation.UNION, CsgBodyEvaluator.ROTH);
        final SimpleBody leaf = new SimpleBody();
        final SimpleBody other = new SimpleBody();
        final RayHit hit = new RayHit(RayHit.DETAIL_POINT, false);
        body.setMaterial(new SimpleMaterial());
        leaf.setGeometry(new Sphere(1));
        leaf.setMaterial(new SimpleMaterial());
        other.setGeometry(new Sphere(1));
        other.setPosition(new Vector3Dd(5, 0, 0));
        other.setMaterial(null);
        assertThat(body.addLeaf(0, leaf)).isTrue();
        assertThat(body.addLeaf(0, other)).isTrue();

        // Action
        final boolean isHit = body.doIntersectionFirstHit(alongX, hit, new RayQueryWorkspace());

        // Assert
        assertThat(body.getNumberOfAppearances()).isEqualTo(3);
        assertThat(body.getAppearance(0).getMaterial()).isSameAs(body.getMaterial());
        assertThat(body.getAppearance(1).getMaterial()).isSameAs(leaf.getMaterial());
        assertThat(body.getAppearance(2).getMaterial()).isSameAs(body.getMaterial());
        assertThat(body.getAppearance(3).getMaterial()).isSameAs(body.getMaterial());
        assertThat(isHit).isTrue();
        assertThat(hit.getHitDistance()).isCloseTo(2, within(1e-12));
        assertThat(body.getAppearance(hit.getMaterialIndex()).getMaterial()).isSameAs(leaf.getMaterial());
    }
}
