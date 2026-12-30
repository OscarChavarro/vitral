import { describe, expect, it } from "vitest";
import { ArrayList } from "java/util/ArrayList.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidMeshConstructions } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";

/**
Elements of a solid that are near each other without touching, and elements
that do touch: what the strict validation must tell apart ([MANT1988] Sec.
15.2, criterion 3).
 */
describe("PolyhedralBoundedSolidStrictContactsTest", () => {
    function solidOf(positions: number[][], faces: number[][]): PolyhedralBoundedSolid {
        const points = new ArrayList<Vector3Dd>();
        const polygons = new ArrayList<number[]>();

        for (const position of positions) {
            points.add(new Vector3Dd(position[0]!, position[1]!, position[2]!));
        }
        for (const face of faces) {
            polygons.add(face);
        }
        return PolyhedralBoundedSolidMeshConstructions.createFromPolygonMesh(points, polygons)!;
    }

    /**
    Wedge of unit length whose thick end has the given height. Seen from
    above, the two edges of that end are one on the other.
    */
    function wedge(height: number): PolyhedralBoundedSolid {
        return solidOf(
            [
                [0, 0, 0],
                [1, 0, 0],
                [1, 1, 0],
                [0, 1, 0],
                [1, -0.2, height],
                [1, 1.2, height],
            ],
            [
                [0, 3, 2, 1],
                [0, 4, 5, 3],
                [1, 2, 5, 4],
                [0, 1, 4],
                [3, 5, 2],
            ],
        );
    }

    it("given_wedgeOfASmallAngle_when_validated_then_itsSidesAreNotTakenForCoplanar", () => {
        // Action and Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(wedge(0.5))).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(wedge(0.005))).toBe(true);
    });

    /** Prism over a square with a notch that ends near the opposite side. */
    function notched(remaining: number): PolyhedralBoundedSolid {
        const profile = [
            [0, 0],
            [1, 0],
            [1, 1],
            [0.6, 1],
            [0.5, remaining],
            [0.4, 1],
            [0, 1],
        ];
        const n = profile.length;
        const positions: number[][] = [];
        const faces: number[][] = [];
        const below: number[] = [];
        const above: number[] = [];
        let i: number;

        for (i = 0; i < n; i++) {
            positions[i] = [profile[i]![0]!, profile[i]![1]!, 0];
            positions[n + i] = [profile[i]![0]!, profile[i]![1]!, 1];
            faces[i] = [i, (i + 1) % n, n + ((i + 1) % n), n + i];
            below[i] = n - 1 - i;
            above[i] = n + i;
        }
        faces[n] = below;
        faces[n + 1] = above;
        return solidOf(positions, faces);
    }

    it("given_notchThatReachesTheOppositeSide_when_validated_then_isRejected", () => {
        // Action and Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(notched(0.2))).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(notched(1.0e-3))).toBe(true);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(notched(0.0))).toBe(false);
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(notched(-0.1))).toBe(false);
    });
});
