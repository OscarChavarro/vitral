// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchyTest.cpp
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { BinnedSahHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.js";
import { TriangleAccelerationTestRandom } from "./TriangleAccelerationTestSupport.js";

// Leaf size parameter: leaves never exceed twice the requested size (they
// may keep up to that when a split is not cheaper), and size 1 gives one
// primitive per leaf on boxes that never share a centroid.
describe("BinnedSahHierarchyTest", () => {
    it("MaximumLeafSizeIsHonored", () => {
        // 1. Arrange
        const boxes = new ArrayList<number>();
        const random = new TriangleAccelerationTestRandom(5);
        for (let i = 0; i < 500; i++) {
            const x = random.next() * 10,
                y = random.next() * 10,
                z = random.next() * 10;
            boxes.add(x);
            boxes.add(y);
            boxes.add(z);
            boxes.add(x + 0.1);
            boxes.add(y + 0.1);
            boxes.add(z + 0.1);
        }
        const byDefault = new BinnedSahHierarchy();
        const explicitDefault = new BinnedSahHierarchy();

        for (let leafSize = 1; leafSize <= 8; leafSize *= 2) {
            const hierarchy = new BinnedSahHierarchy();
            let largest = 0;

            // Action
            hierarchy.build(boxes, leafSize);

            // Assert
            for (let i = 0; i < hierarchy.getNodeCount(); i++) {
                if (hierarchy.getCount(i) > largest) largest = hierarchy.getCount(i);
            }
            expect(largest, String(leafSize)).toBeLessThanOrEqual(2 * leafSize);
            if (leafSize === 1) {
                expect(largest).toBe(1);
                expect(hierarchy.getNodeCount()).toBe(2 * 500 - 1);
            }
        }

        // Action
        byDefault.build(boxes);
        explicitDefault.build(boxes, BinnedSahHierarchy.DEFAULT_MAXIMUM_LEAF_SIZE);

        // Assert
        expect(explicitDefault.getNodeCount()).toBe(byDefault.getNodeCount());
    });
});
