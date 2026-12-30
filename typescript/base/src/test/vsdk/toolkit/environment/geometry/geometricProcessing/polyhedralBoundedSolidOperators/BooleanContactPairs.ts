import { Matrix4x4d } from "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.js";
import { PolyhedralBoundedSolidModeler } from "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.js";
import type { PolyhedralBoundedSolid } from "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.js";
import { Shape } from "./CompositeShapeOracle.js";
import { PolyhedralBoundedSolidVolumeOracle } from "./PolyhedralBoundedSolidVolumeOracle.js";

const rotation = PolyhedralBoundedSolidVolumeOracle.rotation;
const translation = PolyhedralBoundedSolidVolumeOracle.translation;
const NONE: number[][] = [];

/** Java enum `BooleanContactPairsOracleTest.Operation`. */
export class Operation {
    public static readonly A_UNION_B = new Operation("A_UNION_B", (m) => m[0]! || m[1]!);
    public static readonly A_INTERSECTION_B = new Operation("A_INTERSECTION_B", (m) => m[0]! && m[1]!);
    public static readonly A_MINUS_B = new Operation("A_MINUS_B", (m) => m[0]! && !m[1]!);
    public static readonly B_MINUS_A = new Operation("B_MINUS_A", (m) => m[1]! && !m[0]!);

    private constructor(
        private readonly name: string,
        public readonly membership: (member: boolean[]) => boolean,
    ) {}

    public apply(a: PolyhedralBoundedSolid, b: PolyhedralBoundedSolid): PolyhedralBoundedSolid {
        switch (this) {
            case Operation.A_UNION_B:
                return PolyhedralBoundedSolidModeler.setOp(a, b, PolyhedralBoundedSolidModeler.UNION);
            case Operation.A_INTERSECTION_B:
                return PolyhedralBoundedSolidModeler.setOp(a, b, PolyhedralBoundedSolidModeler.INTERSECTION);
            case Operation.A_MINUS_B:
                return PolyhedralBoundedSolidModeler.setOp(a, b, PolyhedralBoundedSolidModeler.SUBTRACT);
            default:
                return PolyhedralBoundedSolidModeler.setOp(b, a, PolyhedralBoundedSolidModeler.SUBTRACT);
        }
    }

    public toString(): string {
        return this.name;
    }
}

/**
Boxes [x0, y0, z0, x1, y1, z1] that make and cut each solid, the motion of
B with respect to A, and the motion of both. In the pairs inside the
tolerance band some faces are closer than the tolerance of the kernel.

Java keeps these pairs in `BooleanContactPairsOracleTest`; they are apart
here because importing a spec file would run its tests again.
*/
export class Pair {
    public constructor(
        public readonly name: string,
        public readonly operation: Operation,
        public readonly insideToleranceBand: boolean,
        public readonly solidA: number[][],
        public readonly cutsA: number[][],
        public readonly solidB: number[][],
        public readonly cutsB: number[][],
        public readonly common: Matrix4x4d,
        public readonly relative: Matrix4x4d,
    ) {}

    public shapeA(): Shape {
        return new Shape("A", this.solidA, this.cutsA, this.common);
    }

    public shapeB(): Shape {
        return new Shape("B", this.solidB, this.cutsB, this.common.multiply(this.relative));
    }

    public toString(): string {
        return this.name + " " + this.operation.toString();
    }
}

export class BooleanContactPairs {
    public static pairs(): Pair[] {
        return [
            new Pair(
                "1: grid contacts, B turned by multiples of 45 degrees",
                Operation.A_INTERSECTION_B,
                false,
                [[1, 0, 1, 4, 4, 2]],
                NONE,
                [
                    [0, 0, 2, 1, 3, 4],
                    [0, 0, 0, 2, 4, 4],
                ],
                [[0, 2, 1, 4, 3, 4]],
                Matrix4x4d.identityMatrix(),
                translation(1, 1, 1).multiply(rotation((7 * Math.PI) / 4, 0, 0, 1)),
            ),
            new Pair(
                "2: B turned by a tiny angle",
                Operation.B_MINUS_A,
                true,
                [
                    [0, 1, 0, 2, 2, 1],
                    [0, 1, 1, 1, 2, 2],
                ],
                [[0, 1, 0, 1, 2, 2]],
                [
                    [0, 0, 0, 2, 2, 2],
                    [0, 0, 1, 1, 2, 2],
                    [1, 0, 0, 2, 1, 1],
                ],
                NONE,
                rotation(2.339, 0.136, -0.147, 0.369),
                rotation(1.0e-5, 1, 1, 1).multiply(translation(-1, 0, 0)),
            ),
            new Pair(
                "3: grid contacts",
                Operation.A_MINUS_B,
                false,
                [
                    [2, 2, 0, 4, 3, 4],
                    [1, 0, 0, 4, 4, 3],
                ],
                NONE,
                [
                    [1, 3, 1, 2, 4, 2],
                    [0, 0, 0, 4, 2, 4],
                ],
                [[0, 1, 0, 2, 3, 4]],
                Matrix4x4d.identityMatrix(),
                translation(-1, 1, 1),
            ),
            new Pair(
                "4: B turned by a tiny angle",
                Operation.A_INTERSECTION_B,
                true,
                [
                    [1, 3, 3, 3, 4, 4],
                    [1, 0, 3, 4, 2, 4],
                    [2, 2, 0, 3, 4, 4],
                ],
                NONE,
                [
                    [0, 0, 2, 2, 4, 4],
                    [1, 1, 1, 2, 4, 2],
                ],
                [
                    [2, 0, 1, 3, 2, 3],
                    [0, 0, 1, 2, 3, 4],
                ],
                rotation(2.006, -1.158, 0.529, 1.741),
                rotation(1.0e-4, 0, 0, 1).multiply(translation(1, 0, 1)),
            ),
            new Pair(
                "5: grid contacts",
                Operation.A_UNION_B,
                false,
                [
                    [3, 0, 0, 4, 1, 4],
                    [0, 0, 2, 1, 1, 3],
                    [2, 2, 0, 4, 4, 3],
                ],
                NONE,
                [
                    [2, 0, 0, 4, 4, 3],
                    [1, 0, 0, 2, 1, 4],
                    [1, 1, 0, 2, 4, 4],
                ],
                NONE,
                rotation(0.718, 0.173, 0.798, -0.067),
                translation(1, -1, 0),
            ),
            new Pair(
                "6: B turned by a tiny angle",
                Operation.A_INTERSECTION_B,
                true,
                [
                    [0, 3, 2, 1, 4, 4],
                    [3, 0, 2, 4, 1, 4],
                    [0, 0, 2, 3, 1, 3],
                ],
                NONE,
                [
                    [3, 1, 0, 4, 3, 4],
                    [2, 2, 2, 4, 3, 3],
                    [0, 2, 3, 1, 3, 4],
                ],
                [
                    [0, 3, 0, 3, 4, 4],
                    [2, 2, 0, 3, 4, 2],
                ],
                rotation(1.421, -0.963, 0.508, 1.042),
                rotation(1.0e-4, 0, 0, 1).multiply(translation(-1, 0, 1)),
            ),
            new Pair(
                "7: grid contacts",
                Operation.A_UNION_B,
                false,
                [[1, 0, 1, 2, 1, 3]],
                [
                    [0, 1, 1, 3, 3, 2],
                    [2, 0, 0, 4, 4, 2],
                ],
                [
                    [0, 0, 1, 4, 4, 2],
                    [2, 2, 2, 3, 3, 4],
                ],
                NONE,
                rotation(1.391, -1.338, -0.129, 0.598),
                translation(0, -1, 1),
            ),
            new Pair(
                "8: B turned by a tiny angle",
                Operation.B_MINUS_A,
                true,
                [
                    [0, 1, 1, 2, 2, 3],
                    [0, 0, 0, 1, 3, 2],
                    [0, 0, 0, 2, 2, 1],
                ],
                [
                    [0, 2, 0, 2, 3, 1],
                    [0, 2, 2, 2, 3, 3],
                ],
                [
                    [0, 1, 2, 3, 3, 3],
                    [0, 1, 0, 3, 3, 2],
                    [0, 0, 0, 2, 1, 3],
                ],
                [
                    [0, 2, 0, 1, 3, 3],
                    [1, 0, 0, 2, 3, 3],
                ],
                Matrix4x4d.identityMatrix(),
                rotation(1.0e-6, 0, 0, 1).multiply(translation(0, 0, 0)),
            ),
            new Pair(
                "9: B turned about a grid vertex",
                Operation.B_MINUS_A,
                false,
                [
                    [0, 0, 0, 1, 2, 2],
                    [1, 0, 0, 2, 2, 2],
                    [0, 0, 1, 1, 2, 2],
                ],
                [[0, 1, 0, 1, 2, 1]],
                [[0, 0, 0, 1, 1, 2]],
                [[1, 1, 0, 2, 2, 1]],
                Matrix4x4d.identityMatrix(),
                translation(0, 2, 2)
                    .multiply(rotation(4.915, 0, 1, 1))
                    .multiply(translation(-1, -1, -2)),
            ),
            new Pair(
                "10: grid contacts",
                Operation.B_MINUS_A,
                false,
                [[0, 1, 1, 4, 4, 4]],
                NONE,
                [
                    [2, 1, 1, 4, 3, 4],
                    [2, 2, 1, 3, 4, 4],
                    [1, 2, 2, 3, 3, 3],
                ],
                NONE,
                Matrix4x4d.identityMatrix(),
                translation(1, -1, 0),
            ),
            new Pair(
                "11: B displaced by less than the tolerance",
                Operation.A_INTERSECTION_B,
                true,
                [
                    [1, 0, 2, 4, 3, 3],
                    [0, 0, 1, 4, 3, 4],
                ],
                [
                    [3, 1, 1, 4, 2, 2],
                    [1, 2, 3, 2, 3, 4],
                ],
                [
                    [3, 2, 0, 4, 3, 1],
                    [3, 1, 2, 4, 2, 3],
                    [0, 3, 0, 1, 4, 4],
                ],
                NONE,
                rotation(1.379, -0.077, 3.698, 0.096),
                translation(-1.0, 0, -1.0e-8),
            ),
            new Pair(
                "12: B turned by a tiny angle",
                Operation.B_MINUS_A,
                true,
                [
                    [0, 0, 0, 2, 1, 1],
                    [0, 0, 0, 2, 2, 2],
                    [1, 0, 0, 2, 2, 2],
                ],
                [[0, 1, 0, 1, 2, 1]],
                [
                    [1, 0, 0, 2, 1, 1],
                    [0, 0, 0, 1, 1, 1],
                    [0, 0, 0, 2, 1, 1],
                ],
                NONE,
                rotation(0.042, -0.383, -1.988, -0.808),
                rotation(1.0e-4, 1, 0, 1).multiply(translation(1, 0, -1)),
            ),
            new Pair(
                "13: B turned about a grid vertex",
                Operation.A_UNION_B,
                false,
                [[0, 1, 0, 1, 3, 2]],
                NONE,
                [
                    [2, 0, 0, 3, 3, 3],
                    [1, 2, 1, 2, 3, 2],
                ],
                NONE,
                Matrix4x4d.identityMatrix(),
                translation(0, 3, 0)
                    .multiply(rotation(1.322, 0, 0, 1))
                    .multiply(translation(-2, -3, 0)),
            ),
            new Pair(
                "14: grid contacts, B turned by multiples of 45 degrees",
                Operation.A_INTERSECTION_B,
                false,
                [
                    [1, 0, 1, 2, 1, 2],
                    [0, 1, 0, 2, 2, 2],
                ],
                [[0, 0, 0, 2, 1, 1]],
                [
                    [0, 0, 1, 1, 1, 2],
                    [0, 0, 1, 1, 2, 2],
                    [0, 1, 1, 1, 2, 2],
                ],
                [[1, 0, 0, 2, 1, 2]],
                Matrix4x4d.identityMatrix(),
                translation(1, 1, -1).multiply(rotation((2 * Math.PI) / 4, 1, 0, 1)),
            ),
            new Pair(
                "15: B turned by a tiny angle",
                Operation.B_MINUS_A,
                true,
                [
                    [2, 0, 0, 3, 1, 1],
                    [0, 2, 1, 3, 3, 3],
                ],
                [[0, 0, 0, 1, 1, 2]],
                [
                    [0, 1, 0, 2, 2, 3],
                    [0, 0, 2, 2, 1, 3],
                ],
                [[0, 1, 0, 1, 2, 2]],
                rotation(1.974, 1.252, 1.897, -1.167),
                rotation(1.0e-5, 1, 0, 1).multiply(translation(0, 0, 1)),
            ),
            new Pair(
                "16: grid contacts, B turned by multiples of 45 degrees",
                Operation.B_MINUS_A,
                false,
                [
                    [0, 1, 1, 2, 2, 2],
                    [0, 2, 0, 3, 3, 2],
                ],
                [[2, 0, 0, 3, 3, 3]],
                [[2, 1, 0, 3, 3, 2]],
                [[0, 0, 0, 3, 1, 3]],
                rotation(1.799, 0.491, 0.555, -0.222),
                translation(1, 0, -1).multiply(rotation(Math.PI / 4, 1, 0, 1)),
            ),
            new Pair(
                "17: grid contacts, B turned by multiples of 45 degrees",
                Operation.A_UNION_B,
                false,
                [[2, 0, 0, 3, 3, 4]],
                [[1, 1, 1, 3, 2, 3]],
                [
                    [0, 3, 0, 3, 4, 1],
                    [3, 1, 0, 4, 2, 4],
                ],
                [[0, 2, 0, 3, 4, 2]],
                Matrix4x4d.identityMatrix(),
                translation(3, 1, 1).multiply(rotation((2 * Math.PI) / 4, 0, 0, 1)),
            ),
            new Pair(
                "18: grid contacts, B turned by multiples of 45 degrees",
                Operation.A_UNION_B,
                false,
                [
                    [0, 0, 0, 3, 3, 3],
                    [0, 2, 1, 1, 3, 3],
                ],
                [[1, 0, 1, 3, 1, 2]],
                [
                    [0, 1, 1, 2, 2, 2],
                    [0, 2, 1, 2, 3, 2],
                ],
                [[2, 0, 0, 3, 3, 2]],
                rotation(0.47, 0.335, -1.733, 1.164),
                translation(0, 3, 0).multiply(rotation((4 * Math.PI) / 4, 1, 0, 1)),
            ),
            new Pair(
                "19: general position",
                Operation.A_UNION_B,
                false,
                [
                    [0, 2, 1, 2, 3, 4],
                    [2, 0, 1, 4, 4, 3],
                ],
                [[1, 2, 1, 4, 3, 2]],
                [
                    [3, 2, 0, 4, 3, 3],
                    [0, 1, 0, 1, 2, 4],
                    [0, 1, 1, 2, 2, 4],
                ],
                [
                    [2, 0, 2, 4, 4, 3],
                    [0, 1, 2, 2, 4, 3],
                ],
                Matrix4x4d.identityMatrix(),
                translation(0.468, 0.264, 0.259).multiply(rotation(1.719, -0.117, 0.448, 1.361)),
            ),
            new Pair(
                "20: B turned by a tiny angle",
                Operation.A_INTERSECTION_B,
                true,
                [
                    [1, 0, 1, 3, 1, 3],
                    [0, 0, 0, 3, 2, 3],
                ],
                NONE,
                [[1, 1, 0, 3, 2, 2]],
                [
                    [2, 0, 0, 3, 2, 1],
                    [1, 0, 1, 3, 3, 2],
                ],
                rotation(2.333, 0.11, 0.748, -1.138),
                rotation(1.0e-4, 0, 0, 1).multiply(translation(1, 0, 0)),
            ),
        ];
    }
}
