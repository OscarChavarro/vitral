import { describe, expect, it } from "vitest";
import { StringBuilder } from "java/lang/StringBuilder.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { NonManifoldBooleanResultException } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { OrientedBox, PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

const rotation = PolyhedralBoundedSolidVolumeOracle.rotation;

const translation = PolyhedralBoundedSolidVolumeOracle.translation;

/**
Boolean set operations checked against an independent volume oracle, on
box/box configurations that are NOT part of the fixture corpus.

<p>Every row runs one operation (A u B, A n B, A \ B or B \ A) through the
public default entry point (strict validation on) and asserts both the
strict B-Rep postcondition and the exact expected volume. There is one
row per (configuration, operation).</p>

<p>Traceability: [MANT1988] Ch. 15 (set operations), Sec. 15.3 (8-way
boundary classification and "on" reclassification, Eq. 15.3), Sec. 15.6.1
(vertex/face classification: null edges inserted as an internal loop of the
pierced face, Fig. 15.6), Sec. 15.8 (result generation).</p>
 */
describe("BooleanVolumeOracleTest", () => {
    const UNION = PolyhedralBoundedSolidModeler.UNION;
    const INTERSECTION = PolyhedralBoundedSolidModeler.INTERSECTION;
    const A_MINUS_B = PolyhedralBoundedSolidModeler.SUBTRACT;
    const B_MINUS_A = 4;

    // -- Case catalogue ----------------------------------------------------

    /** Generic position: the section polygon only crosses edges. */
    function cornerInCorner(): OrientedBox[] {
        return [
            new OrientedBox(1.4, 1.2, 1.6, translation(0, 0, 0)),
            new OrientedBox(1.1, 1.5, 1.3, translation(0.413, -0.287, 0.351)),
        ];
    }

    /**
    The four peg edges pierce the interior of the block's top face, so the
    section polygon is a ring strictly inside one face ([MANT1988] Fig.
    15.6).
    */
    function pegEndingInsideBlock(): OrientedBox[] {
        return [
            new OrientedBox(2, 2, 2, translation(0, 0, 0)),
            new OrientedBox(0.5, 0.5, 1.5, translation(0.1, 0.2, 1.0)),
        ];
    }

    /** Two interior rings (entry and exit faces), peg rotated. */
    function pegThroughBlock(): OrientedBox[] {
        return [
            new OrientedBox(2, 2, 2, translation(0, 0, 0)),
            new OrientedBox(0.5, 0.5, 3.0, translation(0.1, 0.2, 0.05).multiply(rotation(0.3, 0, 0, 1))),
        ];
    }

    /**
    A triangular ring: a cube corner pokes through the interior of a slab
    face (three edges pierce one face). This is the generic case for rotated
    boxes.
    */
    function cubeCornerThroughSlabFace(): OrientedBox[] {
        const diagonalUp = rotation(0.37, 0, 0, 1).multiply(rotation(Math.acos(1.0 / Math.sqrt(3.0)), 1, -1, 0));
        return [new OrientedBox(4, 4, 1, translation(0.05, 0.03, 1.2)), new OrientedBox(1, 1, 1, diagonalUp)];
    }

    /**
    Top and bottom faces coplanar, both operands axis-aligned: the control
    of the rotated pair below.
    */
    function coplanarAxisAligned(): OrientedBox[] {
        return [new OrientedBox(2, 2, 1, translation(0, 0, 0)), new OrientedBox(1, 1, 1, translation(1.0, 0.1, 0))];
    }

    /**
    Rigid-motion invariance: coplanarAxisAligned() with one rigid rotation
    applied to BOTH operands. A boolean must be invariant under a common
    rigid motion; the pipeline handles both orientations the same way on
    coplanar overlapping faces ([MANT1988] Figs. 15.1 and 15.5).
    */
    function coplanarRigidlyRotated(): OrientedBox[] {
        const rigid = rotation(0.5, 0.3, 1.0, 0.2);
        return [new OrientedBox(2, 2, 1, rigid), new OrientedBox(1, 1, 1, rigid.multiply(translation(1.0, 0.1, 0)))];
    }

    /**
    Coplanar top and bottom faces, B rotated 30 degrees about z, so edges of
    the coplanar faces cross each other properly.
    */
    function coplanarWithCrossingEdges(): OrientedBox[] {
        return [
            new OrientedBox(2, 2, 1, translation(0, 0, 0)),
            new OrientedBox(1, 1, 1, translation(1.0, 0.1, 0).multiply(rotation(Math.PI / 6.0, 0, 0, 1))),
        ];
    }

    /**
    Containment with tangent faces: B is inside A except that its top and
    bottom faces lie on A's. The operands are not disjoint although their
    surfaces only touch.
    */
    function innerBoxWithFacesOnOuterFaces(): OrientedBox[] {
        return [
            new OrientedBox(2, 2, 1, translation(0, 0, 0)),
            new OrientedBox(0.5, 0.5, 1, translation(0.1, 0.1, 0).multiply(rotation(Math.PI / 6.0, 0, 0, 1))),
        ];
    }

    /**
    B is a cube rotated 45 degrees whose vertical diagonal plane
    coincides with A's face x = 1, so two edges of B lie IN that face and
    half of B sticks out: B is not contained in A, although no vertex of
    B in contact says so. A wrong answer here would pass strict
    validation; only the volume tells.
    */
    function diamondStraddlingFace(): OrientedBox[] {
        return [
            new OrientedBox(2, 2, 2, translation(0, 0, 0)),
            new OrientedBox(1, 1, 1, translation(1.0, 0, 0.2).multiply(rotation(Math.PI / 4.0, 0, 0, 1))),
        ];
    }

    /**
    Two unit cubes sharing one full face. The regularized union is a single
    glued 1 x 1 x 2 box.
    */
    function cubesSharingAFace(): OrientedBox[] {
        return [new OrientedBox(1, 1, 1, translation(0, 0, 0)), new OrientedBox(1, 1, 1, translation(1, 0, 0))];
    }

    /**
    Two boxes touching along an edge segment only. [MANT1988] Sec. 15.2
    criterion 3' would admit the two-shell pseudomanifold union; the
    kernel rejects it by design as non-manifold. The other three
    operations are manifold and checked against the oracle.
    */
    function boxesTouchingAlongAnEdge(): OrientedBox[] {
        return [
            new OrientedBox(1, 1, 2, translation(0.5, 0.5, 1.0)),
            new OrientedBox(2, 2, 2, translation(-1.0, 2.0, 2.0)),
        ];
    }

    // ----------------------------------------------------------------------

    function operations(
        name: string,
        pair: OrientedBox[],
        ...ops: number[]
    ): [string, string, OrientedBox, OrientedBox, number][] {
        const rows: [string, string, OrientedBox, OrientedBox, number][] = [];
        for (const op of ops) {
            const opName =
                op === UNION ? "UNION" : op === INTERSECTION ? "INTERSECTION" : op === A_MINUS_B ? "A-B" : "B-A";
            rows.push([name, opName, pair[0]!, pair[1]!, op]);
        }
        return rows;
    }

    function assertBooleanMatchesOracle(a: OrientedBox, b: OrientedBox, op: number): void {
        const first = op === B_MINUS_A ? b : a;
        const second = op === B_MINUS_A ? a : b;
        const kernelOp = op === B_MINUS_A ? A_MINUS_B : op;
        const expected = PolyhedralBoundedSolidVolumeOracle.expectedVolume(first, second, kernelOp);
        const tolerance = 1.0e-6 * Math.max(1.0, a.volume() + b.volume());
        const result = PolyhedralBoundedSolidModeler.setOp(first.toSolid(), second.toSolid(), kernelOp);
        const strictReport = new StringBuilder();
        const strict = PolyhedralBoundedSolidValidationEngine.validateStrict(result, strictReport);
        expect(strict, "strict validation: " + strictReport.toString()).toBe(true);
        expect(
            Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - expected),
            "result volume",
        ).toBeLessThanOrEqual(tolerance);
    }

    // -- Operations checked against the oracle ---------

    function operationsThatMatchTheOracleToday(): [string, string, OrientedBox, OrientedBox, number][] {
        return [
            ...operations("corner-in-corner", cornerInCorner(), UNION, INTERSECTION, A_MINUS_B, B_MINUS_A),
            // Section rings strictly inside a face: all four operations.
            ...operations("peg-ending-inside-block", pegEndingInsideBlock(), UNION, INTERSECTION, A_MINUS_B, B_MINUS_A),
            ...operations("peg-through-block", pegThroughBlock(), UNION, INTERSECTION, A_MINUS_B, B_MINUS_A),
            ...operations(
                "cube-corner-through-slab-face",
                cubeCornerThroughSlabFace(),
                UNION,
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
            ...operations("coplanar-axis-aligned", coplanarAxisAligned(), UNION, INTERSECTION, A_MINUS_B, B_MINUS_A),
            // Coplanar faces, containment and unions in face contact.
            ...operations(
                "coplanar-rigidly-rotated",
                coplanarRigidlyRotated(),
                UNION,
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
            ...operations(
                "coplanar-with-crossing-edges",
                coplanarWithCrossingEdges(),
                UNION,
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
            ...operations(
                "inner-box-with-faces-on-outer-faces",
                innerBoxWithFacesOnOuterFaces(),
                UNION,
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
            ...operations(
                "diamond-straddling-face",
                diamondStraddlingFace(),
                UNION,
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
            ...operations("cubes-sharing-a-face", cubesSharingAFace(), UNION, INTERSECTION, A_MINUS_B, B_MINUS_A),
            ...operations(
                "boxes-touching-along-an-edge",
                boxesTouchingAlongAnEdge(),
                INTERSECTION,
                A_MINUS_B,
                B_MINUS_A,
            ),
        ];
    }

    it.each(operationsThatMatchTheOracleToday())(
        "given_boxPair_when_setOp_then_resultIsStrictValidAndVolumeMatchesOracle: %s %s",
        (_name: string, _opName: string, a: OrientedBox, b: OrientedBox, op: number) => {
            // Action / Assert
            assertBooleanMatchesOracle(a, b, op);
        },
    );

    // -- Non-manifold results are rejected -------------------------

    /**
    The union of two solids that share only an edge (or a vertex) is two
    shells meeting at a non-manifold boundary. setOp must refuse it with the
    typed exception, with or without the strict postcondition, and record
    the rejection path.
    */
    it.each([true, false])(
        "given_boxesTouchingAlongAnEdge_when_union_then_rejectedAsNonManifold: strict=%s",
        (doStrictValidation: boolean) => {
            // 1. Arrange
            const pair = boxesTouchingAlongAnEdge();

            // Action / Assert
            expect(() =>
                PolyhedralBoundedSolidModeler.setOp(
                    pair[0]!.toSolid(),
                    pair[1]!.toSolid(),
                    UNION,
                    false,
                    true,
                    doStrictValidation,
                ),
            ).toThrow(NonManifoldBooleanResultException);

            // Assert
            expect(PolyhedralBoundedSolidModeler.getLastSetOpResultPath()).toBe("rejected-non-manifold-union");
        },
    );

    /**
    setOp does not consume its operands. The book's algorithm does
    ([MANT1988] Sec. 15.8: "the parts of A and B not required in the final
    result will remain in the original solids"); setOp runs on
    structural copies, and the consuming form is setOpDestructive.
    */
    it("given_operands_when_setOp_then_operandsAreStillTheSameValidSolids", () => {
        // 1. Arrange
        const pair = cornerInCorner();
        const a = pair[0]!.toSolid();
        const b = pair[1]!.toSolid();

        // Action
        PolyhedralBoundedSolidModeler.setOp(a, b, UNION);

        // Assert
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(a) - pair[0]!.volume())).toBeLessThanOrEqual(
            1e-9,
        );
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(b) - pair[1]!.volume())).toBeLessThanOrEqual(
            1e-9,
        );
        expect(a.getPolygonsList().size()).toBe(6);
        expect(b.getPolygonsList().size()).toBe(6);
    });
});
