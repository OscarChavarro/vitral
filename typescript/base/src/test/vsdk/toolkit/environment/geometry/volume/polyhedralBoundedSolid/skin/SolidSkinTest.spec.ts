import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Random } from "java/util/Random.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerConstructions } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.js";
import { SolidSkin } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkin.js";
import type { SolidSkinFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinFace.js";
import { SolidSkinGridPatchBuilder } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinGridPatchBuilder.js";
import { SolidSkinLargestPatchBuilder } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinLargestPatchBuilder.js";
import { SolidSkinPatch } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatch.js";
import type { SolidSkinPatchBuilder } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinPatchBuilder.js";
import { SolidSkinValidator } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSkinValidator.js";
import { SolidSurfaceClaim } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/skin/SolidSurfaceClaim.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { expectNear } from "../../../../../GTestAssertions.js";

const TOLERANCE = 1.0e-5;
const FUZZ_COUNT = 150;

function polygon(height: number, ...outline: number[]): ArrayList<Vector3Dd> {
    const points = new ArrayList<Vector3Dd>();
    for (let i = 0; i < outline.length; i += 2) {
        points.add(new Vector3Dd(outline[i]!, outline[i + 1]!, height));
    }
    return points;
}

/** A prism of points `x, y, x, y...` */
function prism(bottom: number, top: number, ...outline: number[]): PolyhedralBoundedSolid {
    return PolyhedralBoundedSolidEulerConstructions.createExtrudedLamina(polygon(bottom, ...outline), top - bottom);
}

function box(x0: number, y0: number, z0: number, x1: number, y1: number, z1: number): PolyhedralBoundedSolid {
    return prism(z0, z1, x0, y0, x1, y0, x1, y1, x0, y1);
}

function subtract(first: PolyhedralBoundedSolid, second: PolyhedralBoundedSolid): PolyhedralBoundedSolid {
    return PolyhedralBoundedSolidModeler.setOp(first, second, PolyhedralBoundedSolidModeler.SUBTRACT);
}

function top(slot: number, order: number, ...outline: number[]): SolidSurfaceClaim {
    return new SolidSurfaceClaim(polygon(1.0, ...outline), slot, order);
}

/** One slot for all the sides of a solid: what is not claimed by another */
function withAllFaces(
    solid: PolyhedralBoundedSolid,
    slot: number,
    ...others: SolidSurfaceClaim[]
): ArrayList<SolidSurfaceClaim> {
    const claims = new ArrayList<SolidSurfaceClaim>(others);
    const whole = new SolidSkin(solid, new ArrayList<SolidSurfaceClaim>(), TOLERANCE);
    for (const face of whole.getFaces()) {
        const outline = new ArrayList<Vector3Dd>();
        for (const point of face.getContours().get(0)) {
            outline.add(face.getPlane().unproject(point));
        }
        claims.add(new SolidSurfaceClaim(outline, slot, 100));
    }
    return claims;
}

function topFace(skin: SolidSkin): SolidSkinFace {
    return skin
        .getFaces()
        .toArray()
        .find((face) => face.getPlane().getNormal().z() > 0.9)!;
}

function areaOf(skin: SolidSkin, slot: number): number {
    return skin
        .getFaces()
        .toArray()
        .flatMap((face) => face.getRegions().toArray())
        .filter((region) => region.getSlot() === slot)
        .reduce((sum, region) => sum + region.getArea(), 0.0);
}

function patchesOf(skin: SolidSkin, builder: SolidSkinPatchBuilder, slot: number): SolidSkinPatch[] {
    return builder
        .build(skin)
        .toArray()
        .filter((patch) => patch.getSlot() === slot);
}

function check(skin: SolidSkin): void {
    expect(
        SolidSkinValidator.validate(skin, new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin), true).toArray(),
    ).toEqual([]);
    expect(
        SolidSkinValidator.validate(skin, new SolidSkinGridPatchBuilder(1.0, 2.0, 0.25).build(skin), true).toArray(),
    ).toEqual([]);
    expect(SolidSkinValidator.validate(skin, new SolidSkinLargestPatchBuilder().build(skin), false).toArray()).toEqual(
        [],
    );
}

describe("SolidSkinTest", () => {
    it("given_claimsOverAFace_when_skinned_then_theLowestOrderWinsAndLargeOnesAreCut", () => {
        const solid = box(0, 0, 0, 4, 2, 1);

        const skin = new SolidSkin(
            solid,
            withAllFaces(solid, 0, top(1, 2, -5, -5, 2, -5, 2, 9, -5, 9), top(2, 1, 1, 0.5, 3, 0.5, 3, 1.5, 1, 1.5)),
            TOLERANCE,
        );

        expectNear(3.0, areaOf(skin, 1), 1.0e-9);
        expectNear(2.0, areaOf(skin, 2), 1.0e-9);
        expectNear(3.0 + 8.0 + 12.0, areaOf(skin, 0), 1.0e-9);
        check(skin);
    });

    it("given_aFaceWithItsHoleFirst_when_skinned_then_itStillLooksToItsSide", () => {
        const solid = subtract(box(0, 0, 0, 4, 4, 1), box(1, 1, 0.5, 3, 3, 2));
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const loops = solid.getPolygonsList().get(i)!.getBoundariesList();
            if (loops.size() === 2) {
                const first = loops.get(0)!;
                loops.remove(0);
                loops.add(first);
            }
        }

        const skin = new SolidSkin(
            solid,
            new ArrayList<SolidSurfaceClaim>([top(1, 1, 0, 0, 4, 0, 4, 4, 0, 4)]),
            TOLERANCE,
        );

        expectNear(12.0, areaOf(skin, 1), 1.0e-9);
    });

    it("given_aClaimThatLooksToTheOtherSide_when_skinned_then_takesNothing", () => {
        const solid = box(0, 0, 0, 4, 2, 1);

        const skin = new SolidSkin(solid, withAllFaces(solid, 0, top(1, 1, 0, 0, 0, 2, 4, 2, 4, 0)), TOLERANCE);

        expect(areaOf(skin, 1)).toBe(0.0);
    });

    it("given_aPlaceWithoutClaim_when_validated_then_isReportedWithItsPlace", () => {
        const solid = box(0, 0, 0, 4, 2, 1);
        const claims = new ArrayList<SolidSurfaceClaim>(
            withAllFaces(solid, 0)
                .toArray()
                .filter((claim) => !(claim.getNormal().z() > 0.9)),
        );
        claims.add(top(1, 0, 0, 0, 3, 0, 3, 2, 0, 2));

        const skin = new SolidSkin(solid, claims, TOLERANCE);

        expectNear(2.0, areaOf(skin, SolidSkin.UNCLAIMED), 1.0e-9);
        const problems = SolidSkinValidator.validate(
            skin,
            new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0).build(skin),
            true,
        );
        expect(problems.size()).toBe(1);
        expect(problems.get(0)).toContain("nothing claims 2.0");
        expect(problems.get(0)).toContain("1.0)");
    });

    it("given_aClaimWithAHole_when_skinned_then_theHoleIsOfAnother", () => {
        const solid = box(0, 0, 0, 4, 4, 1);
        const ring = top(1, 1, 0, 0, 4, 0, 4, 4, 0, 4);
        ring.addHole(polygon(1.0, 1, 1, 3, 1, 3, 3, 1, 3));

        const skin = new SolidSkin(solid, withAllFaces(solid, 0, ring), TOLERANCE);

        expectNear(12.0, areaOf(skin, 1), 1.0e-9);
        // A ring has 4 convex parts, and no fewer
        expect(patchesOf(skin, new SolidSkinLargestPatchBuilder(), 1)).toHaveLength(4);
        check(skin);
    });

    it("given_twoRegionsSideBySide_when_divided_then_theCornersOfOneAreInTheOther", () => {
        // The corner of the small one is in the middle of the side of the large one
        const solid = box(0, 0, 0, 4, 2, 1);
        const skin = new SolidSkin(
            solid,
            withAllFaces(solid, 0, top(1, 1, 0, 0, 2, 0, 2, 2, 0, 2), top(2, 2, 2, 0, 4, 0, 4, 0.5, 2, 0.5)),
            TOLERANCE,
        );

        const patches = patchesOf(skin, new SolidSkinGridPatchBuilder(0.0, 0.0, 0.0), 1);

        expect(patches).toHaveLength(2);
        expect(
            patches.every((patch) =>
                patch
                    .getCorners()
                    .toArray()
                    .some((corner) => corner.distance(new Vector3Dd(2, 0.5, 1)) < TOLERANCE),
            ),
        ).toBe(true);
    });

    it("given_sizesAndProportions_when_divided_then_noPatchGoesOver", () => {
        const solid = box(0, 0, 0, 7, 0.3, 1);
        const skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);

        for (const patch of new SolidSkinGridPatchBuilder(1.5, 4.0, 0.1).build(skin)) {
            const side1 = patch.getCorners().get(0).distance(patch.getCorners().get(1));
            const side2 = patch.getCorners().get(1).distance(patch.getCorners().get(2));
            expect(Math.max(side1, side2)).toBeLessThanOrEqual(1.5 + 1.0e-9);
            expect(Math.max(side1, side2) / Math.min(side1, side2)).toBeLessThanOrEqual(4.0 + 1.0e-5);
        }
    });

    it("given_wrongPatches_when_validated_then_eachProblemIsReported", () => {
        // 1. Arrange: a top of 2 x 2 rectangles
        const solid = box(0, 0, 0, 2, 2, 1);
        const skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);
        const valid = new SolidSkinGridPatchBuilder(1.0, 0.0, 0.0).build(skin);
        const patch = valid.toArray().find((each) => each.getNormal().z() > 0.9)!;
        const moves = [new Vector3Dd(0, 0, 0.1), new Vector3Dd(0.5, 0, 0), new Vector3Dd(-9, 0, 0)];
        const problems = ["out of the plane", "the same place", "goes out of its region"];

        for (let i = 0; i < moves.length; i++) {
            // Action
            const corners = new ArrayList<Vector3Dd>();
            for (const corner of patch.getCorners()) {
                corners.add(corner.add(moves[i]!));
            }
            const wrong = new ArrayList<SolidSkinPatch>(valid);
            wrong.set(
                valid.indexOf(patch),
                new SolidSkinPatch(0, patch.getFace(), patch.getRegion(), patch.getNormal(), corners),
            );

            // Assert
            expect(SolidSkinValidator.validate(skin, wrong, true).toArray().join("\n")).toContain(problems[i]!);
        }
        valid.removeElement(patch);
        const missing = SolidSkinValidator.validate(skin, valid, true);
        expect(missing.size()).toBe(1);
        expect(missing.get(0)).toContain("m2");
    });

    it("given_twoLinesVeryNear_when_divided_then_theProportionDoesNotFillTheRegion", () => {
        const solid = box(0, 0, 0, 4, 4, 1);
        const skin = new SolidSkin(
            solid,
            withAllFaces(
                solid,
                0,
                top(1, 1, 0, 0, 2, 0, 2, 4, 0, 4),
                top(2, 2, 2, 1, 3, 1, 3, 2, 2, 2),
                top(3, 3, 2, 2.001, 3, 2.001, 3, 3, 2, 3),
            ),
            TOLERANCE,
        );

        // 2 m in parts of 0.25 m, and its height of 4 m has 4 lines inside
        expect(patchesOf(skin, new SolidSkinGridPatchBuilder(0.0, 4.0, 0.25), 1).length).toBeLessThan(8 * 20);
    });

    it("given_slotsOfOneGroup_when_grouped_then_theirRegionsAreJoined", () => {
        const solid = box(0, 0, 0, 4, 2, 1);
        const skin = new SolidSkin(
            solid,
            withAllFaces(solid, 0, top(1, 1, 0, 0, 2, 0, 2, 2, 0, 2), top(2, 2, 2, 0, 4, 0, 4, 2, 2, 2)),
            TOLERANCE,
        );

        const grouped = skin.grouped([0, 1, 1]);

        expect(topFace(skin).getRegions().size()).toBe(2);
        expect(topFace(grouped).getRegions().size()).toBe(1);
        expect(patchesOf(grouped, new SolidSkinLargestPatchBuilder(), 1)).toHaveLength(1);
        check(grouped);
    });

    it("given_aTurnedSolid_when_divided_then_itsRectanglesAreTurnedToo", () => {
        const solid = prism(0, 1, 0, 0, 4, 3, 1, 7, -3, 4);
        const skin = new SolidSkin(solid, withAllFaces(solid, 0), TOLERANCE);

        expect(
            new SolidSkinGridPatchBuilder(1.0, 4.0, 0.1)
                .build(skin)
                .toArray()
                .every((patch) => patch.getCorners().size() === 4),
        ).toBe(true);
        check(skin);
    });

    it("given_randomSolidsAndClaims_when_divided_then_theSkinIsValid", () => {
        const random = new Random(20270101);
        let holes = 0;
        for (let i = 0; i < FUZZ_COUNT; i++) {
            // 1. Arrange: cuts that do not touch make holes, and others make steps
            let solid = box(0, 0, 0, 10, 10, 1);
            const isSlanted = i % 3 === 0;
            for (let j = 0; j < 4; j++) {
                const x = 0.25 + 0.5 * random.nextInt(18);
                const y = 2.5 * j + 0.5 * random.nextInt(2) + 0.25;
                const width = 0.5 + 0.5 * random.nextInt(4);
                const slant = isSlanted ? 0.3 * random.nextInt(3) : 0.0;
                solid = subtract(
                    solid,
                    prism(-1, 2, x, y, x + width, y, x + width + slant, y + 1.5, x + slant, y + 1.5),
                );
            }
            const claims = withAllFaces(solid, 0);
            const count = 1 + random.nextInt(5);
            for (let j = 1; j <= count; j++) {
                const x = 0.25 * random.nextInt(36);
                const y = 0.25 * random.nextInt(36);
                const slant = isSlanted ? random.nextDouble() : 0.0;
                const width = 0.5 + random.nextInt(8);
                const depth = 0.5 + random.nextInt(8);
                claims.add(top(j, j, x, y, x + width, y + slant, x + width, y + depth + slant, x, y + depth));
            }

            // Action
            const skin = new SolidSkin(solid, claims, TOLERANCE);

            // Assert
            holes += topFace(skin).getContours().size() - 1;
            check(skin);
        }
        expect(holes).toBeGreaterThan(FUZZ_COUNT);
    }, 60000);
});
