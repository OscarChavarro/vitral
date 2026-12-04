// Port of cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgSegmentClassificationTest.cpp
import { describe, it } from "vitest";
import { expectEq, expectFalse, expectTrue } from "../../../GTestAssertions.js";
import { CsgOperation } from "vsdk/toolkit/environment/scene/csg/CsgOperation.js";
import { CsgSegmentClassification } from "vsdk/toolkit/environment/scene/csg/CsgSegmentClassification.js";

describe("CsgSegmentClassificationTest", () => {
    it("MergesLeafSegmentsByTableThree", () => {
        // Action
        // Left solid [1,3], right solid [2,4]; payloads name the events.
        const left = new CsgSegmentClassification<number>(false, 2);
        const right = new CsgSegmentClassification<number>(false, 2);
        left.append(1, 10);
        left.append(3, 11);
        right.append(2, 20);
        right.append(4, 21);

        // Assert
        expectTrue(left.getEvents().get(0)!.isEntering());
        expectFalse(left.getEvents().get(1)!.isEntering());

        // Action
        const u = CsgSegmentClassification.merge<number>(left, right, CsgOperation.UNION);

        // Assert
        expectEq(2, u.getEvents().size());
        expectEq(10, u.getEvents().get(0)!.getPayload());
        expectEq(21, u.getEvents().get(1)!.getPayload());

        // Action
        const i = CsgSegmentClassification.merge<number>(left, right, CsgOperation.INTERSECTION);

        // Assert
        expectEq(2, i.getEvents().size());
        expectEq(20, i.getEvents().get(0)!.getPayload());
        expectEq(11, i.getEvents().get(1)!.getPayload());

        // Action
        const d = CsgSegmentClassification.merge<number>(left, right, CsgOperation.DIFFERENCE);

        // Assert
        expectEq(2, d.getEvents().size());
        expectEq(10, d.getEvents().get(0)!.getPayload());
        expectTrue(d.getEvents().get(0)!.isEntering());
        expectEq(20, d.getEvents().get(1)!.getPayload());
        expectFalse(d.getEvents().get(1)!.isEntering());
        expectFalse(d.isInitialInside());
    });

    it("InitialStateAndTiesTakeTheLeftEvent", () => {
        // 1. Arrange
        // A ray starting inside the left solid, leaving it where the right one ends.
        const left = new CsgSegmentClassification<number>(true, 1);
        const right = new CsgSegmentClassification<number>(true, 1);
        left.append(2, 1);
        right.append(2, 2);

        // Action
        const u = CsgSegmentClassification.merge<number>(left, right, CsgOperation.UNION);

        // Assert
        expectTrue(u.isInitialInside());
        expectEq(1, u.getEvents().size());
        expectEq(2, u.getEvents().get(0)!.getPayload());

        // Action
        const i = CsgSegmentClassification.merge<number>(left, right, CsgOperation.INTERSECTION);

        // Assert
        expectEq(1, i.getEvents().size());
        expectEq(1, i.getEvents().get(0)!.getPayload());
    });
});
