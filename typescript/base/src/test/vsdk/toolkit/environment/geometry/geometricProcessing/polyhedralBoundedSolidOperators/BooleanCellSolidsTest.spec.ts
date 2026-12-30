import { describe, expect, it } from "vitest";
import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { NonManifoldBooleanResultException } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NonManifoldBooleanResultException.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import { PolyhedralBoundedSolidOperationException } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidOperationException.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { PolyhedralBoundedSolidValidationEngine } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.js";
import { yieldToEventLoop } from "./_HarnessEventLoopYield.js";
import { CellSolid } from "./CellSolid.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

const TIMEOUT_MILLISECONDS = 600_000;

const OPERATIONS = [
    PolyhedralBoundedSolidModeler.UNION,
    PolyhedralBoundedSolidModeler.INTERSECTION,
    PolyhedralBoundedSolidModeler.SUBTRACT,
];

/** Small generator, so that the cases are the same in every port. */
class Cases {
    private state: number;

    public constructor(seed: number) {
        this.state = seed;
    }

    public next(limit: number): number {
        this.state = (this.state * 25173 + 13849) & 0xffff;
        return (this.state >> 4) % limit;
    }

    /** One or two boxes, sometimes without a third one. */
    public solid(): CellSolid {
        const solid = new CellSolid();
        const boxes = 1 + this.next(3);
        let i: number;

        for (i = 0; i < boxes; i++) {
            const x = this.next(3);
            const y = this.next(3);
            const z = this.next(3);
            const x1 = x + 1 + this.next(4 - x);
            const y1 = y + 1 + this.next(4 - y);
            const z1 = z + 1 + this.next(4 - z);
            solid.set(x, y, z, x1, y1, z1, i < 2);
        }
        return solid;
    }
}

/**
Set operations on solids made of cells of one grid ({@link CellSolid}).
Every face, edge and vertex of one solid can lie on those of the other one,
alone or at the same time, which are the cases of [MANT1988] Sec. 15.5 and
15.6 with sectors on the surface of the other solid. Each operation must
give the exact volume, or be rejected when its result is not a manifold.
 */
describe("BooleanCellSolidsTest", () => {
    function volumeOrZero(solid: PolyhedralBoundedSolid): number {
        return PolyhedralBoundedSolidModeler.isEmptyResult(solid)
            ? 0.0
            : PolyhedralBoundedSolidVolumeOracle.solidVolume(solid);
    }

    /** The empty text when the operation did what it must. */
    function problem(a: CellSolid, b: CellSolid, op: number, motion: Matrix4x4d): string {
        const expected = a.combine(b, op);

        try {
            const volume = volumeOrZero(PolyhedralBoundedSolidModeler.setOp(a.toSolid(motion), b.toSolid(motion), op));
            return Math.abs(volume - expected.volume()) < 1.0e-9
                ? ""
                : "volume " + volume + " instead of " + expected.volume();
        } catch (e) {
            if (e instanceof NonManifoldBooleanResultException) {
                return expected.isManifold() ? "rejected: " + e.getMessage() : "";
            }
            return "failed: " + String(e);
        }
    }

    function isOperand(a: CellSolid): boolean {
        return a.volume() !== 0 && a.isManifold();
    }

    async function assertNoProblemInRandomCases(seed: number, count: number, motion: Matrix4x4d): Promise<void> {
        // 1. Arrange
        const cases = new Cases(seed);
        const problems: string[] = [];
        let tried = 0;
        let i: number;

        // Action
        for (i = 0; i < count; i++) {
            await yieldToEventLoop();
            const a = cases.solid();
            const b = cases.solid();
            if (!isOperand(a) || !isOperand(b)) {
                continue;
            }
            for (const op of OPERATIONS) {
                const found = problem(a, b, op, motion);
                tried++;
                if (found !== "") {
                    problems.push("case " + i + " operation " + op + ": " + found);
                }
            }
        }

        // Assert
        expect(problems).toEqual([]);
        expect(tried).toBeGreaterThan(2 * count);
    }

    it(
        "given_randomCellSolids_when_operated_then_volumesAreExact",
        async () => {
            await assertNoProblemInRandomCases(1, 400, new Matrix4x4d());
        },
        TIMEOUT_MILLISECONDS,
    );

    it(
        "given_turnedRandomCellSolids_when_operated_then_volumesAreExact",
        async () => {
            await assertNoProblemInRandomCases(
                2,
                400,
                PolyhedralBoundedSolidVolumeOracle.rotation(0.7, 1.0, 2.0, -0.5),
            );
        },
        TIMEOUT_MILLISECONDS,
    );

    /** Pairs that the kernel failed with, before the exact neighborhoods. */
    const contactPairs: [string, CellSolid, CellSolid][] = [
        [
            "small box in a corner of a flat one",
            CellSolid.ofBoxes(0, 0, 0, 1, 1, 1),
            CellSolid.ofBoxes(0, 0, 0, 2, 2, 1),
        ],
        [
            "small box over the middle of a side",
            CellSolid.ofBoxes(1, 1, 0, 2, 2, 1),
            CellSolid.ofBoxes(0, 0, 0, 3, 3, 1),
        ],
        [
            "difference that leaves one of two boxes",
            CellSolid.ofBoxes(2, 1, 1, 3, 2, 2, 0, 2, 2, 1, 3, 3),
            CellSolid.ofBoxes(2, 1, 0, 3, 2, 3),
        ],
        [
            "edge contact inside the union",
            CellSolid.ofBoxes(0, 0, 1, 1, 2, 2),
            CellSolid.ofBoxes(1, 1, 0, 2, 2, 2, 0, 0, 1, 1, 2, 2),
        ],
        [
            "step against a cube",
            CellSolid.ofBoxes(0, 1, 0, 2, 2, 2, 1, 0, 0, 2, 1, 1),
            CellSolid.ofBoxes(0, 0, 1, 1, 1, 2),
        ],
        [
            "two steps that fit",
            CellSolid.ofBoxes(1, 1, 0, 2, 2, 2, 0, 0, 0, 2, 1, 1),
            CellSolid.ofBoxes(0, 1, 1, 2, 2, 2),
        ],
    ];

    it.each(contactPairs)("given_contactPair_when_operatedInBothOrders_then_volumesAreExact [%s]", (_name, a, b) => {
        // 1. Arrange
        const identity = new Matrix4x4d();
        const problems: string[] = [];

        // Action
        for (const op of OPERATIONS) {
            problems.push(problem(a, b, op, identity));
            problems.push(problem(b, a, op, identity));
        }

        // Assert
        expect(problems).toEqual(["", "", "", "", "", ""]);
    });

    /**
    The upper side has a column and a pit that touch at a corner, so its
    boundary passes twice through that vertex. The strict validation used to
    reject such a solid.
    */
    it("given_faceWithAVertexTwiceInItsBoundary_when_operated_then_resultIsStrict", () => {
        // 1. Arrange
        const block = CellSolid.ofBoxes(0, 0, 0, 4, 4, 2);
        const column = CellSolid.ofBoxes(1, 2, 2, 2, 3, 3);
        const pit = CellSolid.ofBoxes(2, 1, 1, 3, 2, 2);
        const identity = new Matrix4x4d();

        // Action
        const withColumn = PolyhedralBoundedSolidModeler.setOp(
            block.toSolid(identity),
            column.toSolid(identity),
            PolyhedralBoundedSolidModeler.UNION,
        );
        const result = PolyhedralBoundedSolidModeler.setOp(
            withColumn,
            pit.toSolid(identity),
            PolyhedralBoundedSolidModeler.SUBTRACT,
        );

        // Assert
        expect(PolyhedralBoundedSolidValidationEngine.validateStrict(result)).toBe(true);
        expect(Math.abs(PolyhedralBoundedSolidVolumeOracle.solidVolume(result) - 32.0)).toBeLessThanOrEqual(1.0e-12);
    });

    it(
        "given_turnedByTinyAngles_when_operated_then_noVolumeIsWrong",
        async () => {
            // 1. Arrange
            const cases = new Cases(3);
            const wrong: string[] = [];
            let answered = 0;
            let failed = 0;
            let i: number;

            // Action
            for (i = 0; i < 400; i++) {
                await yieldToEventLoop();
                const a = cases.solid();
                const b = cases.solid();
                const angle = Math.pow(10.0, -3 - (i % 6));
                if (!isOperand(a) || !isOperand(b)) {
                    continue;
                }
                for (const op of OPERATIONS) {
                    const expected = a.combine(b, op);
                    try {
                        const volume = volumeOrZero(
                            PolyhedralBoundedSolidModeler.setOp(
                                a.toSolid(new Matrix4x4d()),
                                b.toSolid(PolyhedralBoundedSolidVolumeOracle.rotation(angle, 1.0, 1.0, 1.0)),
                                op,
                            ),
                        );
                        answered++;
                        // Area of the solids times the largest displacement
                        if (Math.abs(volume - expected.volume()) > 100.0 * 7.0 * angle + 0.02) {
                            wrong.push(
                                "case " + i + " operation " + op + ": " + volume + " instead of " + expected.volume(),
                            );
                        }
                    } catch (e) {
                        if (e instanceof NonManifoldBooleanResultException) {
                            // The turn can leave two parts in contact at an edge
                            answered++;
                        } else if (e instanceof PolyhedralBoundedSolidOperationException) {
                            failed++;
                        } else {
                            throw e;
                        }
                    }
                }
            }

            // Assert
            expect(wrong).toEqual([]);
            expect(failed).toBeLessThan(Math.trunc(answered / 20));
        },
        TIMEOUT_MILLISECONDS,
    );
});
