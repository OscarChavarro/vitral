// Port of cpp/base/src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchyTest.cpp
import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { AabbBinHierarchy } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.js";
import { AxisAlignedBoundingBox } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.js";
import { RaySlabReciprocals } from "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.js";
import { Ray } from "vsdk/toolkit/environment/geometry/element/Ray.js";

const addUnitBox = (boxes: ArrayList<AxisAlignedBoundingBox>, ids: ArrayList<number>, x: number, id: number): void => {
    boxes.add(new AxisAlignedBoundingBox(new Vector3Dd(x, -0.5, -0.5), new Vector3Dd(x + 1, 0.5, 0.5)));
    ids.add(id);
};

describe("AabbBinHierarchyTest", () => {
    it("BinsFollowCentroidOrderAlongTheWidestAxis", () => {
        // 1. Arrange
        const boxes = new ArrayList<AxisAlignedBoundingBox>();
        const ids = new ArrayList<number>();
        // Twenty boxes on the x axis given in reverse order, ids 100..119.
        for (let i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * (19 - i), 100 + i);
        const hierarchy = new AabbBinHierarchy();

        // Action
        hierarchy.build(boxes, ids);

        // Assert
        expect(hierarchy.getBinCount()).toBe(4);
        expect(hierarchy.getMemberCount()).toBe(20);
        expect(hierarchy.getBinBounds(0).getMin().x()).toBe(0.0);
        expect(hierarchy.getBinBounds(0).getMax().x()).toBe(13.0);
        expect(hierarchy.getBinBounds(3).getMax().x()).toBe(57.0 + 1.0);
    });

    it("QueriesListEveryCrossedPrimitiveAndNoOther", () => {
        // 1. Arrange
        const boxes = new ArrayList<AxisAlignedBoundingBox>();
        const ids = new ArrayList<number>();
        for (let i = 0; i < 20; i++) addUnitBox(boxes, ids, 3.0 * i, i);
        const hierarchy = new AabbBinHierarchy();
        const out = new Int32Array(32);
        // A vertical ray through the box at x in [9, 10] crosses only id 3.
        const vertical = new Ray(new Vector3Dd(9.5, 5, 0), new Vector3Dd(0, -1, 0));
        // A ray along the row crosses all of them, in bin and member order.
        const along = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(1, 0, 0));
        const away = new Ray(new Vector3Dd(-5, 0, 0), new Vector3Dd(-1, 0, 0));

        // Action
        hierarchy.build(boxes, ids);
        const verticalCandidateCount = hierarchy.gatherCandidates(
            vertical,
            new RaySlabReciprocals(vertical.getDirection()),
            out,
            32,
        );

        // Assert
        expect(verticalCandidateCount).toBe(1);
        expect(out[0]).toBe(3);

        // Action
        const secondCandidateCount = hierarchy.gatherCandidates(
            along,
            new RaySlabReciprocals(along.getDirection()),
            out,
            32,
        );

        // Assert
        expect(secondCandidateCount).toBe(20);
        for (let i = 0; i < 20; i++) expect(out[i]).toBe(i);

        // Action
        const thirdCandidateCount = hierarchy.gatherCandidates(
            along,
            new RaySlabReciprocals(along.getDirection()),
            out,
            5,
        );
        const awayCandidateCount = hierarchy.gatherCandidates(
            away,
            new RaySlabReciprocals(away.getDirection()),
            out,
            32,
        );
        const empty = new AabbBinHierarchy();
        empty.build(new ArrayList<AxisAlignedBoundingBox>(), new ArrayList<number>());

        // Assert
        expect(thirdCandidateCount).toBe(-1);
        expect(awayCandidateCount).toBe(0);
        expect(empty.getBinCount()).toBe(0);

        // Action
        const emptyCandidateCount = empty.gatherCandidates(
            along,
            new RaySlabReciprocals(along.getDirection()),
            out,
            32,
        );

        // Assert
        expect(emptyCandidateCount).toBe(0);
    });
});
