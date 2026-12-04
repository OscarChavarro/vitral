package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgSegmentClassificationTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgSegmentClassificationTest
{
    @Test
    void MergesLeafSegmentsByTableThree()
    {
        // 1. Arrange
        // Left solid [1,3], right solid [2,4]; payloads name the events.
        CsgSegmentClassification<Integer> left = new CsgSegmentClassification<Integer>(false, 2);
        CsgSegmentClassification<Integer> right = new CsgSegmentClassification<Integer>(false, 2);

        // Action
        left.append(1, 10);
        left.append(3, 11);
        right.append(2, 20);
        right.append(4, 21);

        // Assert
        expectTrue(left.getEvents().get(0).isEntering());
        expectFalse(left.getEvents().get(1).isEntering());

        // Action
        final CsgSegmentClassification<Integer> u =
            CsgSegmentClassification.merge(left, right, CsgOperation.UNION);

        // Assert
        expectEq(2, u.getEvents().size());
        expectEq(10, u.getEvents().get(0).getPayload());
        expectEq(21, u.getEvents().get(1).getPayload());

        // Action
        final CsgSegmentClassification<Integer> i =
            CsgSegmentClassification.merge(left, right, CsgOperation.INTERSECTION);

        // Assert
        expectEq(2, i.getEvents().size());
        expectEq(20, i.getEvents().get(0).getPayload());
        expectEq(11, i.getEvents().get(1).getPayload());

        // Action
        final CsgSegmentClassification<Integer> d =
            CsgSegmentClassification.merge(left, right, CsgOperation.DIFFERENCE);

        // Assert
        expectEq(2, d.getEvents().size());
        expectEq(10, d.getEvents().get(0).getPayload());
        expectTrue(d.getEvents().get(0).isEntering());
        expectEq(20, d.getEvents().get(1).getPayload());
        expectFalse(d.getEvents().get(1).isEntering());
        expectFalse(d.isInitialInside());
    }

    @Test
    void InitialStateAndTiesTakeTheLeftEvent()
    {
        // 1. Arrange
        // A ray starting inside the left solid, leaving it where the right one ends.
        CsgSegmentClassification<Integer> left = new CsgSegmentClassification<Integer>(true, 1);
        CsgSegmentClassification<Integer> right = new CsgSegmentClassification<Integer>(true, 1);
        left.append(2, 1);
        right.append(2, 2);

        // Action
        final CsgSegmentClassification<Integer> u =
            CsgSegmentClassification.merge(left, right, CsgOperation.UNION);

        // Assert
        expectTrue(u.isInitialInside());
        expectEq(1, u.getEvents().size());
        expectEq(2, u.getEvents().get(0).getPayload());

        // Action
        final CsgSegmentClassification<Integer> i =
            CsgSegmentClassification.merge(left, right, CsgOperation.INTERSECTION);

        // Assert
        expectEq(1, i.getEvents().size());
        expectEq(1, i.getEvents().get(0).getPayload());
    }
}
