import { describe, expect, it } from "vitest";
import { Box } from "vsdk/toolkit/environment/geometry/volume/Box.js";
import { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidEulerOperators } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.js";
import { PolyhedralBoundedSolidNumericPolicy } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { _PolyhedralBoundedSolidFace } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.js";
import { _PolyhedralBoundedSolidFaceValidator } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.js";

/** Face 1 of a lamina with the given contour */
function createLamina(...xyz: number[]): _PolyhedralBoundedSolidFace {
    const solid = new PolyhedralBoundedSolid();
    const n = xyz.length / 3;
    PolyhedralBoundedSolidEulerOperators.mvfs(solid, new Vector3Dd(xyz[0]!, xyz[1]!, xyz[2]!), 1, 1);
    for (let i = 1; i < n; i++) {
        PolyhedralBoundedSolidEulerOperators.smev(
            solid,
            1,
            i,
            i + 1,
            new Vector3Dd(xyz[3 * i]!, xyz[3 * i + 1]!, xyz[3 * i + 2]!),
        );
    }
    PolyhedralBoundedSolidEulerOperators.mef(solid, 1, 1, n, n - 1, 1, 2, 2);
    return solid.findFace(1)!;
}

describe("_PolyhedralBoundedSolidFaceValidatorTest", () => {
    it("given_theFacesOfABox_when_validated_then_areRight", () => {
        // 1. Arrange
        const solid = new Box(1, 2, 3).exportToPolyhedralBoundedSolid();

        // Action
        let area = 0;
        let degenerate = false;
        for (let i = 0; i < solid.getPolygonsList().size(); i++) {
            const face = solid.getPolygonsList().get(i);
            area += _PolyhedralBoundedSolidFaceValidator.faceArea(face!);
            degenerate = degenerate || _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face!);
        }

        // Assert
        expect(Math.abs(area - 22)).toBeLessThanOrEqual(1e-9);
        expect(degenerate).toBe(false);
    });

    it("given_aWarpedFace_when_validated_then_isDegenerate", () => {
        // 1. Arrange
        const face = createLamina(0, 0, 0, 1, 0, 0, 1, 1, 0.5, 0, 1, 0);

        // Action
        const degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

        // Assert
        expect(degenerate).toBe(true);
    });

    it("given_aFaceWithoutArea_when_validated_then_isDegenerate", () => {
        // 1. Arrange
        const face = createLamina(0, 0, 0, 1, 0, 0, 2, 0, 0);

        // Action
        const degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

        // Assert
        expect(degenerate).toBe(true);
    });

    /**
    Square with a notch which goes from the top side to the given height over
    the bottom side
    */
    it.each([
        [0.5, false],
        [0.01, false],
        [0.0000001, true],
    ])(
        "given_aNotchNearTheOppositeSide_when_validated_then_isDegenerateIfTheyTouch %s",
        (gap: number, expected: boolean) => {
            // 1. Arrange
            const face = createLamina(0, 0, 0, 1, 0, 0, 1, 1, 0, 0.7, 1, 0, 0.5, gap, 0, 0.3, 1, 0, 0, 1, 0);

            // Action
            const degenerate = _PolyhedralBoundedSolidFaceValidator.isSurfaceDegenerate(face);

            // Assert
            expect(degenerate).toBe(expected);
        },
    );

    /**
    A square of side 2 with the points (1,0) and (2,1) twice: the edges
    without length are far from each other, and touch only their neighbours
    */
    it("given_edgesWithoutLength_when_validated_then_onlyTheirDistanceToTheOthersMatters", () => {
        // 1. Arrange
        const face = createLamina(0, 0, 0, 1, 0, 0, 1, 0, 0, 2, 0, 0, 2, 1, 0, 2, 1, 0, 2, 2, 0, 0, 2, 0);

        // Action
        const isClose = _PolyhedralBoundedSolidFaceValidator.hasCloseNonAdjacentEdges(
            face,
            PolyhedralBoundedSolidNumericPolicy.forFace(face),
        );

        // Assert
        expect(isClose).toBe(false);
        expect(Math.abs(_PolyhedralBoundedSolidFaceValidator.faceArea(face) - 4)).toBeLessThanOrEqual(1e-9);
    });
});
