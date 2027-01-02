import { describe, expect, it } from "vitest";
import { _PolyhedralBoundedSolidSplitterSectorClassification } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.js";
import { ArrayList } from "java/util/ArrayList.js";
import { InfinitePlane } from "vsdk/toolkit/environment/geometry/surface/InfinitePlane.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidTestFixtures } from "../../../volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTestFixtures.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { PolyhedralBoundedSolidVolumeOracle } from "../PolyhedralBoundedSolidVolumeOracle.js";
import { Prism } from "vsdk/toolkit/environment/geometry/volume/Prism.js";
import { Tube } from "vsdk/toolkit/environment/geometry/volume/Tube.js";
import { Vector2Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidSectorClassification } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidSectorClassification.js";

/**
Splits of solids with a hole and with several arms: the section has nested
loops, or one side has several pieces ([MANT1988] Ch. 14, section 14.8).
*/
// The pieces are valid, as many as expected, with the volume expected
function expectPieces(pieces: PolyhedralBoundedSolid[], count: number, volume: number): void {
    let total = 0;
    expect(pieces.length).toBe(count);
    for (let i = 0; i < pieces.length; i++) {
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(pieces[i]!)).toBe(true);
        total += PolyhedralBoundedSolidVolumeOracle.solidVolume(pieces[i]!);
    }
    expect(Math.abs(total - volume)).toBeLessThanOrEqual(1e-9);
}

function expectSplit(
    solid: PolyhedralBoundedSolid,
    plane: InfinitePlane,
    countAbove: number,
    fractionAbove: number,
    countBelow: number,
): void {
    // 1. Arrange
    const above = [] as PolyhedralBoundedSolid[];
    const below = [] as PolyhedralBoundedSolid[];
    const volume = PolyhedralBoundedSolidVolumeOracle.solidVolume(solid);

    // Action
    PolyhedralBoundedSolidModeler.split(solid, plane, above, below);

    // Assert
    expectPieces(above, countAbove, volume * fractionAbove);
    expectPieces(below, countBelow, volume * (1 - fractionAbove));
}

// A U: a base of 6 x 1 with two arms of 1 x 2
function createU(): Prism {
    const base = new ArrayList<Vector2Dd>();
    base.add(new Vector2Dd(0, 0));
    base.add(new Vector2Dd(6, 0));
    base.add(new Vector2Dd(6, 3));
    base.add(new Vector2Dd(5, 3));
    base.add(new Vector2Dd(5, 1));
    base.add(new Vector2Dd(1, 1));
    base.add(new Vector2Dd(1, 3));
    base.add(new Vector2Dd(0, 3));
    return new Prism(base, 2);
}

describe("SplitterConcaveSolidsTest", () => {
    it("given_aTube_when_splitAcrossItsAxis_then_eachPartIsATube", () => {
        const tube = new Tube(0.5, 1, 2);
        const solid = tube.exportToPolyhedralBoundedSolid();

        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0.5)), 1, 0.75, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 0, -1), new Vector3Dd(0, 0, 0.5)), 1, 0.25, 1);
    });

    it("given_aTube_when_splitAlongItsAxis_then_theHalvesAreEqual", () => {
        const tube = new Tube(0.5, 1, 2);
        const solid = tube.exportToPolyhedralBoundedSolid();

        expectSplit(
            solid,
            new InfinitePlane(new Vector3Dd(0.3, 0.7, 0).normalized(), new Vector3Dd(0, 0, 0)),
            1,
            0.5,
            1,
        );
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 0, 0)), 1, 0.5, 1);
    });

    it("given_aU_when_itsArmsAreCut_then_theyAreShellsOfOneSolid", () => {
        const prism = createU();
        const solid = prism.exportToPolyhedralBoundedSolid();

        // The area of the U is 10, and each unit of an arm has 1
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 2, 0)), 1, 0.2, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, -1, 0), new Vector3Dd(0, 2, 0)), 1, 0.8, 1);
        // Along the inner side of the base
        expectSplit(solid, new InfinitePlane(new Vector3Dd(0, 1, 0), new Vector3Dd(0, 1, 0)), 1, 0.4, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(1, 0, 0)), 1, 0.7, 1);
        expectSplit(solid, new InfinitePlane(new Vector3Dd(1, 0, 0), new Vector3Dd(3, 0, 0)), 1, 0.5, 1);
    });

    it("given_aSolidOfTwoShells_when_bothAreCut_then_theyStayTogetherOnEachSide", () => {
        const low = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, 0, 0, 0);
        const high = PolyhedralBoundedSolidTestFixtures.createBoxSolid(1, 1, 1, 3, 0, 0.25);
        const both = PolyhedralBoundedSolidModeler.setOp(low, high, PolyhedralBoundedSolidModeler.UNION);

        // Over the plane there are 0.4 of the first box and 0.65 of the second
        expectSplit(both, new InfinitePlane(new Vector3Dd(0, 0, 1), new Vector3Dd(0, 0, 0.1)), 1, 0.525, 1);
    });

    it("given_aSector_when_described_then_theTextHasItsClassificationAndSituation", () => {
        // 1. Arrange
        const tube = new Tube(0.5, 1, 2);
        const solid = tube.exportToPolyhedralBoundedSolid();
        const sector = new _PolyhedralBoundedSolidSplitterSectorClassification();
        sector.setSector(solid.getPolygonsList().get(0)!.getBoundariesList().get(0)!.getBoundaryStartHalfEdge()!);

        // Action / Assert
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.ABOVE);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.COPLANAR_FACE);
        sector.setWide(false);
        expect(sector.toString().includes(" ABOVE<COPLANAR_FACE>}")).toBe(true);
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.BELOW);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.INPLANE_EDGE);
        expect(sector.toString().includes(" BELOW<INPLANE_EDGE>}")).toBe(true);
        sector.setClassification(_PolyhedralBoundedSolidSectorClassification.ON);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.CROSSING_EDGE);
        sector.setWide(true);
        expect(sector.toString().includes(" ON (W) <CROSSING_EDGE>}")).toBe(true);
        sector.setClassification(99);
        sector.setSituation(_PolyhedralBoundedSolidSectorClassification.UNDEFINED);
        sector.setWide(false);
        expect(sector.toString().includes("<INVALID!><UNDEFINED>}")).toBe(true);
    });
});
