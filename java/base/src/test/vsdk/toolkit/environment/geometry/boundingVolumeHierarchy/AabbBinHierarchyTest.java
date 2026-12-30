package vsdk.toolkit.environment.geometry.boundingVolumeHierarchy;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.geometry.element.Ray;

import static org.assertj.core.api.Assertions.assertThat;
import static vsdk.toolkit.GTestAssertions.expectDoubleEq;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchyTest.cpp`;
each test method has the name of its cpp test.
*/
class AabbBinHierarchyTest
{
    private static void addUnitBox(ArrayList<AxisAlignedBoundingBox> boxes,
        ArrayList<Integer> ids, double x, int id)
    {
        boxes.add(new AxisAlignedBoundingBox(new Vector3Dd(x, -0.5, -0.5), new Vector3Dd(x + 1, 0.5, 0.5)));
        ids.add(id);
    }

    @Test
    void BinsFollowCentroidOrderAlongTheWidestAxis()
    {
        // 1. Arrange
        ArrayList<AxisAlignedBoundingBox> boxes = new ArrayList<>();
        ArrayList<Integer> ids = new ArrayList<>();
        // Twenty boxes on the x axis given in reverse order, ids 100..119.
        for ( int i = 0; i < 20; i++ ) addUnitBox(boxes, ids, 3.0 * (19 - i), 100 + i);
        AabbBinHierarchy hierarchy = new AabbBinHierarchy();

        // Action
        hierarchy.build(boxes, ids);

        // Assert
        assertThat(hierarchy.getBinCount()).isEqualTo(4);
        assertThat(hierarchy.getMemberCount()).isEqualTo(20);
        expectDoubleEq(0.0, hierarchy.getBinBounds(0).getMin().x());
        expectDoubleEq(13.0, hierarchy.getBinBounds(0).getMax().x());
        expectDoubleEq(57.0 + 1.0, hierarchy.getBinBounds(3).getMax().x());
    }

    @Test
    void QueriesListEveryCrossedPrimitiveAndNoOther()
    {
        // 1. Arrange
        ArrayList<AxisAlignedBoundingBox> boxes = new ArrayList<>();
        ArrayList<Integer> ids = new ArrayList<>();
        for ( int i = 0; i < 20; i++ ) addUnitBox(boxes, ids, 3.0 * i, i);
        AabbBinHierarchy hierarchy = new AabbBinHierarchy();
        int[] out = new int[32];
        // A vertical ray through the box at x in [9, 10] crosses only id 3.
        Ray vertical = new Ray(new Vector3Dd(9.5, 5, 0), new Vector3Dd(0, -1, 0));
        // A ray along the row crosses all of them, in bin and member order.
        Ray along = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));

        // Action
        hierarchy.build(boxes, ids);
        int firstCandidateCount = hierarchy.gatherCandidates(vertical,
            new RaySlabReciprocals(vertical.getDirection()), out, 32);

        // Assert
        assertThat(firstCandidateCount).isEqualTo(1);
        assertThat(out[0]).isEqualTo(3);

        // Action
        int secondCandidateCount = hierarchy.gatherCandidates(along,
            new RaySlabReciprocals(along.getDirection()), out, 32);

        // Assert
        assertThat(secondCandidateCount).isEqualTo(20);
        for ( int i = 0; i < 20; i++ ) assertThat(out[i]).isEqualTo(i);

        // Action
        int thirdCandidateCount = hierarchy.gatherCandidates(along,
            new RaySlabReciprocals(along.getDirection()), out, 5);
        Ray away = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(-1, 0, 0));
        int fourthCandidateCount = hierarchy.gatherCandidates(away,
            new RaySlabReciprocals(away.getDirection()), out, 32);
        AabbBinHierarchy empty = new AabbBinHierarchy();
        empty.build(new ArrayList<AxisAlignedBoundingBox>(), new ArrayList<Integer>());
        int fifthCandidateCount =
            empty.gatherCandidates(along, new RaySlabReciprocals(along.getDirection()), out, 32);

        // Assert
        assertThat(thirdCandidateCount).isEqualTo(-1);
        assertThat(fourthCandidateCount).isEqualTo(0);
        assertThat(empty.getBinCount()).isEqualTo(0);
        assertThat(fifthCandidateCount).isEqualTo(0);
    }
}
