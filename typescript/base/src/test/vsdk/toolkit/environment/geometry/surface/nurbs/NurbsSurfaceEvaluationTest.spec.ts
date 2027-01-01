import { describe, expect, it } from "vitest";
import { IllegalArgumentException } from "java/lang/IllegalArgumentException.js";
import { Math as JavaMath } from "java/lang/Math.js";
import { RangedArray2D } from "vsdk/toolkit/common/dataStructures/RangedArray2D.js";
import { RangedArray2DOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "vsdk/toolkit/common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "vsdk/toolkit/common/dataStructures/RangedArrayOfInts.js";
import { AlternateSurfaceEvaluation } from "vsdk/toolkit/environment/geometry/surface/nurbs/AlternateSurfaceEvaluation.js";
import { DifferentiableSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/DifferentiableSurface.js";
import { NurbsSurface } from "vsdk/toolkit/environment/geometry/surface/nurbs/NurbsSurface.js";
import { Vector3Dd } from "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.js";
import { BSplineKnotDistribution } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/BSplineKnotDistribution.js";
import { InvalidBSplineException } from "vsdk/toolkit/mathCore/numericalAnalysis/bspline/InvalidBSplineException.js";
import { ContinuityOrder } from "vsdk/toolkit/mathCore/numerics/ContinuityOrder.js";
import { NurbsTestDirection } from "../../NurbsTestDirection.js";
import { NurbsTestReference } from "../../NurbsTestReference.js";
import { SampleNurbsSurface } from "../../SampleNurbsSurface.js";

const PI = 3.141592653589793;

function expectNear(expected: Vector3Dd, value: Vector3Dd, what: string): void {
    expect(value.distance(expected), what).toBeLessThanOrEqual(1e-10 * (1.0 + expected.length()));
}

type SampleFunction = (surface: NurbsSurface) => void;

/** Calls a function with each pair of directions, and with weights that change in none, one and both of them. */
function forEachSample(action: SampleFunction): void {
    for (const uDirection of NurbsTestReference.getNurbsTestDirections()) {
        for (const vDirection of NurbsTestReference.getNurbsTestDirections()) {
            for (let rationalMode = 0; rationalMode < 4; rationalMode++) {
                const surface = new SampleNurbsSurface(
                    uDirection,
                    vDirection,
                    (rationalMode & 1) !== 0,
                    (rationalMode & 2) !== 0,
                );
                action(surface);
            }
        }
    }
}

/** Some of the parameters: all the combinations of the two directions would be too many. */
function getSomeParameters(flatKnots: RangedArrayOfDoubles, degree: number): number[] {
    const all = NurbsTestReference.getNurbsTestParameters(flatKnots, degree);
    return [all[1]!, all[Math.trunc(all.length / 2)]!, all[all.length - 1]!];
}

function expectSecondOrder(expected: Vector3Dd[][], result: DifferentiableSurface.ValuesUpToSecondDerivative): void {
    expectNear(expected[0]![0]!, result.getPoint(), "point");
    expectNear(expected[1]![0]!, result.getFirstDerivativeU(), "derivative u");
    expectNear(expected[0]![1]!, result.getFirstDerivativeV(), "derivative v");
    expectNear(expected[2]![0]!, result.getSecondDerivativeU(), "derivative uu");
    expectNear(expected[0]![2]!, result.getSecondDerivativeV(), "derivative vv");
    expectNear(expected[1]![1]!, result.getMixedDerivativeUV(), "derivative uv");
}

function expectThirdOrder(expected: Vector3Dd[][], result: DifferentiableSurface.ValuesUpToThirdDerivative): void {
    expectSecondOrder(
        expected,
        new DifferentiableSurface.ValuesUpToSecondDerivative(
            result.getPoint(),
            result.getFirstDerivativeU(),
            result.getFirstDerivativeV(),
            result.getSecondDerivativeU(),
            result.getSecondDerivativeV(),
            result.getMixedDerivativeUV(),
        ),
    );
    expectNear(expected[3]![0]!, result.getThirdDerivativeU(), "derivative uuu");
    expectNear(expected[0]![3]!, result.getThirdDerivativeV(), "derivative vvv");
    expectNear(expected[2]![1]!, result.getMixedDerivativeUUV(), "derivative uuv");
    expectNear(expected[1]![2]!, result.getMixedDerivativeUVV(), "derivative uvv");
}

/** Bilinear patch of 4 x 3 x 0, for the values that can be computed by hand. */
class RectangleSurface extends NurbsSurface {
    private static getRectanglePoles(): RangedArray2D<Vector3Dd> {
        const poles = new RangedArray2D<Vector3Dd>(1, 2, 1, 2);
        poles.setValue(1, 1, new Vector3Dd(0.0, 0.0, 0.0));
        poles.setValue(2, 1, new Vector3Dd(4.0, 0.0, 0.0));
        poles.setValue(1, 2, new Vector3Dd(0.0, 3.0, 0.0));
        poles.setValue(2, 2, new Vector3Dd(4.0, 3.0, 0.0));
        return poles;
    }
    public constructor() {
        super(
            RectangleSurface.getRectanglePoles(),
            NurbsTestDirection.toArrayOfDoubles([0.0, 1.0]),
            NurbsTestDirection.toArrayOfDoubles([0.0, 1.0]),
            NurbsTestDirection.toArrayOfInts([2, 2]),
            NurbsTestDirection.toArrayOfInts([2, 2]),
            1,
            1,
        );
    }
}

/** Torus of radii 3 and 1: the product of two circles of four arcs. */
class TorusSurface extends NurbsSurface {
    private static getCircleWeight(index: number): number {
        return index % 2 === 0 ? Math.sqrt(0.5) : 1.0;
    }
    private static getCircleCosine(index: number): number {
        return Math.cos(((index - 1) * PI) / 4.0) / TorusSurface.getCircleWeight(index);
    }
    private static getCircleSine(index: number): number {
        return Math.sin(((index - 1) * PI) / 4.0) / TorusSurface.getCircleWeight(index);
    }
    private static getTorusPoles(): RangedArray2D<Vector3Dd> {
        const poles = new RangedArray2D<Vector3Dd>(1, 9, 1, 9);
        for (let row = 1; row <= 9; row++) {
            for (let column = 1; column <= 9; column++) {
                const radius = 3.0 + TorusSurface.getCircleCosine(column);
                poles.setValue(
                    row,
                    column,
                    new Vector3Dd(
                        radius * TorusSurface.getCircleCosine(row),
                        radius * TorusSurface.getCircleSine(row),
                        TorusSurface.getCircleSine(column),
                    ),
                );
            }
        }
        return poles;
    }
    private static getTorusWeights(): RangedArray2DOfDoubles {
        const weights = new RangedArray2DOfDoubles(1, 9, 1, 9);
        for (let row = 1; row <= 9; row++) {
            for (let column = 1; column <= 9; column++) {
                weights.setValue(row, column, TorusSurface.getCircleWeight(row) * TorusSurface.getCircleWeight(column));
            }
        }
        return weights;
    }
    private static getCircleKnots(): RangedArrayOfDoubles {
        return NurbsTestDirection.toArrayOfDoubles([0.0, 1.0, 2.0, 3.0, 4.0]);
    }
    private static getCircleMultiplicities(): RangedArrayOfInts {
        return NurbsTestDirection.toArrayOfInts([3, 2, 2, 2, 3]);
    }
    public constructor() {
        super(
            TorusSurface.getTorusPoles(),
            TorusSurface.getTorusWeights(),
            TorusSurface.getCircleKnots(),
            TorusSurface.getCircleKnots(),
            TorusSurface.getCircleMultiplicities(),
            TorusSurface.getCircleMultiplicities(),
            2,
            2,
        );
    }
}

/** Answers with a fixed value the evaluations whose number of derivatives is the given one, and only these. */
class FixedEvaluation extends AlternateSurfaceEvaluation {
    private readonly answeredOrder: number;
    public rejectsTheSurface = false;
    public validations = 0;
    public constructor(answeredOrder: number) {
        super();
        this.answeredOrder = answeredOrder;
    }
    public static getFixed(): Vector3Dd {
        return new Vector3Dd(100.0, 200.0, 300.0);
    }
    public override tryEvaluatePoint(uParameter: number, vParameter: number, result: Vector3Dd[]): boolean {
        result[0] = FixedEvaluation.getFixed();
        return this.answeredOrder === 0;
    }
    public override tryEvaluateUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToFirstDerivative,
    ): boolean {
        result.setFirstDerivativeU(FixedEvaluation.getFixed());
        return this.answeredOrder === 1;
    }
    public override tryEvaluateUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToSecondDerivative,
    ): boolean {
        result.setMixedDerivativeUV(FixedEvaluation.getFixed());
        return this.answeredOrder === 2;
    }
    public override tryEvaluateUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
        result: DifferentiableSurface.ValuesUpToThirdDerivative,
    ): boolean {
        result.setMixedDerivativeUUV(FixedEvaluation.getFixed());
        return this.answeredOrder === 3;
    }
    public override tryEvaluateDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
        result: Vector3Dd[],
    ): boolean {
        result[0] = FixedEvaluation.getFixed();
        return this.answeredOrder === 4;
    }
    public override validate(_user: DifferentiableSurface): void {
        this.validations++;
        if (this.rejectsTheSurface) {
            throw new IllegalArgumentException("FixedEvaluation");
        }
    }
}

function expectAnswer(
    surface: NurbsSurface,
    answeredOrder: number,
    order: number,
    uOrder: number,
    vOrder: number,
    value: Vector3Dd,
): void {
    const expected =
        order === answeredOrder
            ? FixedEvaluation.getFixed()
            : NurbsTestReference.surfaceDerivative(surface, 0.4, 0.3, uOrder, vOrder);
    expectNear(expected, value, "value");
}

describe("NurbsSurfaceEvaluationTest", () => {
    it("PointsAndDerivativesAreTheOnesOfTheDefinition", () => {
        forEachSample((surface) => {
            for (const uParameter of getSomeParameters(surface.getUKnotSequence(), surface.getUDegree())) {
                for (const vParameter of getSomeParameters(surface.getVKnotSequence(), surface.getVDegree())) {
                    const expected: Vector3Dd[][] = Array.from({ length: 4 }, () => new Array<Vector3Dd>(4));
                    for (let uOrder = 0; uOrder <= 3; uOrder++) {
                        for (let vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                            expected[uOrder]![vOrder] = NurbsTestReference.surfaceDerivative(
                                surface,
                                uParameter,
                                vParameter,
                                uOrder,
                                vOrder,
                            );
                            if (uOrder + vOrder > 0) {
                                expectNear(
                                    expected[uOrder]![vOrder]!,
                                    surface.evaluateDerivative(uParameter, vParameter, uOrder, vOrder),
                                    "derivative",
                                );
                            }
                        }
                    }
                    expectNear(expected[0]![0]!, surface.evaluatePoint(uParameter, vParameter), "point");
                    const result = surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                    expectNear(expected[0]![0]!, result.getPoint(), "point of D1");
                    expectNear(expected[1]![0]!, result.getFirstDerivativeU(), "derivative u of D1");
                    expectNear(expected[0]![1]!, result.getFirstDerivativeV(), "derivative v of D1");
                    expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
                    expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
                }
            }
        });
    }, 120_000);

    it("DerivativesOfHighOrderInBothDirections", () => {
        const directions: NurbsTestDirection[] = NurbsTestReference.getNurbsTestDirections();
        for (let rationalMode = 0; rationalMode < 4; rationalMode++) {
            const surface = new SampleNurbsSurface(
                directions[2]!,
                directions[4]!,
                (rationalMode & 1) !== 0,
                (rationalMode & 2) !== 0,
            );
            for (let uOrder = 0; uOrder <= 4; uOrder++) {
                for (let vOrder = uOrder === 0 ? 1 : 0; vOrder <= 4; vOrder++) {
                    expectNear(
                        NurbsTestReference.surfaceDerivative(surface, 1.3, 0.1, uOrder, vOrder),
                        surface.evaluateDerivative(1.3, 0.1, uOrder, vOrder),
                        "derivative",
                    );
                }
            }
        }
    });

    it("AtTheKnotsTheIntervalAtTheRightIsUsed", () => {
        forEachSample((surface) => {
            for (let uKnot = surface.getFirstUKnotIndex(); uKnot < surface.getLastUKnotIndex(); uKnot++) {
                const uParameter = surface.getUKnot(uKnot);
                const vParameter = surface.getVKnot(surface.getLastVKnotIndex() - 1);
                const result = surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                expectNear(
                    NurbsTestReference.surfaceDerivative(surface, uParameter, vParameter, 0, 0),
                    result.getPoint(),
                    "point",
                );
                expectNear(
                    NurbsTestReference.surfaceDerivative(surface, uParameter, vParameter, 1, 0),
                    result.getFirstDerivativeU(),
                    "derivative u",
                );
                expectNear(
                    NurbsTestReference.surfaceDerivative(surface, uParameter, vParameter, 0, 1),
                    result.getFirstDerivativeV(),
                    "derivative v",
                );
                expectNear(
                    NurbsTestReference.surfaceDerivative(surface, uParameter, vParameter, 1, 1),
                    surface.evaluateDerivative(uParameter, vParameter, 1, 1),
                    "derivative uv",
                );
            }
        });
    }, 120_000);

    it("LocalEvaluationUsesThePolynomialsOfThePatch", () => {
        forEachSample((surface) => {
            const uFirst = surface.getFirstUKnotIndex();
            const vLast = surface.getLastVKnotIndex();
            const uSpan = NurbsTestReference.findSpanOfKnot(surface.getUKnotSequence(), surface.getUKnot(uFirst));
            const vSpan = NurbsTestReference.findSpanOfKnot(surface.getVKnotSequence(), surface.getVKnot(vLast - 1));
            // The corner at the end of the first interval of u and at the start of the last one of v, and a point
            // inside
            for (const share of [0.0, 0.4]) {
                const uParameter =
                    surface.getUKnot(uFirst + 1) - share * (surface.getUKnot(uFirst + 1) - surface.getUKnot(uFirst));
                const vParameter =
                    surface.getVKnot(vLast - 1) + share * (surface.getVKnot(vLast) - surface.getVKnot(vLast - 1));
                const expected: Vector3Dd[][] = Array.from({ length: 4 }, () => new Array<Vector3Dd>(4));
                for (let uOrder = 0; uOrder <= 3; uOrder++) {
                    for (let vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                        expected[uOrder]![vOrder] = NurbsTestReference.surfaceDerivativeInSpan(
                            surface,
                            uSpan,
                            vSpan,
                            uParameter,
                            vParameter,
                            uOrder,
                            vOrder,
                        );
                    }
                }
                expectNear(
                    expected[0]![0]!,
                    surface.evaluateLocalPoint(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast),
                    "point",
                );
                expectNear(
                    expected[0]![0]!,
                    surface.computeLocalPoint(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast),
                    "point of D0",
                );
                const firstValues = surface.computeLocalUpToFirstDerivative(
                    uParameter,
                    vParameter,
                    uFirst,
                    uFirst + 1,
                    vLast - 1,
                    vLast,
                );
                expectNear(expected[1]![0]!, firstValues.getFirstDerivativeU(), "derivative u of D1");
                expectNear(expected[0]![1]!, firstValues.getFirstDerivativeV(), "derivative v of D1");
                expectSecondOrder(
                    expected,
                    surface.computeLocalUpToSecondDerivative(
                        uParameter,
                        vParameter,
                        uFirst,
                        uFirst + 1,
                        vLast - 1,
                        vLast,
                    ),
                );
                expectThirdOrder(
                    expected,
                    surface.computeLocalUpToThirdDerivative(
                        uParameter,
                        vParameter,
                        uFirst,
                        uFirst + 1,
                        vLast - 1,
                        vLast,
                    ),
                );
                expectNear(
                    expected[1]![1]!,
                    surface.evaluateLocalDerivative(uParameter, vParameter, uFirst, uFirst + 1, vLast - 1, vLast, 1, 1),
                    "local derivative",
                );
            }
        });
    }, 120_000);

    it("APeriodicDirectionRepeats", () => {
        const directions: NurbsTestDirection[] = NurbsTestReference.getNurbsTestDirections();
        const surface = new SampleNurbsSurface(directions[6]!, directions[7]!, true, true);
        expect(surface.getUPeriod()).toBe(4.0);
        expect(surface.getVPeriod()).toBe(4.0);
        expect(surface.isUClosed()).toBe(true);
        expect(surface.isVClosed()).toBe(true);
        const expected: Vector3Dd[][] = Array.from({ length: 4 }, () => new Array<Vector3Dd>(4));
        for (let uOrder = 0; uOrder <= 3; uOrder++) {
            for (let vOrder = 0; uOrder + vOrder <= 3; vOrder++) {
                expected[uOrder]![vOrder] = NurbsTestReference.surfaceDerivative(surface, 2.3, 3.4, uOrder, vOrder);
            }
        }
        for (const uPeriods of [-2, 0, 1]) {
            for (const vPeriods of [-1, 0, 3]) {
                const uParameter = 2.3 + 4.0 * uPeriods;
                const vParameter = 3.4 + 4.0 * vPeriods;
                expectNear(expected[0]![0]!, surface.evaluatePoint(uParameter, vParameter), "point");
                expectNear(expected[1]![1]!, surface.evaluateDerivative(uParameter, vParameter, 1, 1), "derivative uv");
                expectSecondOrder(expected, surface.evaluateUpToSecondDerivative(uParameter, vParameter));
                expectThirdOrder(expected, surface.evaluateUpToThirdDerivative(uParameter, vParameter));
                const uNormalized = Float64Array.of(uParameter);
                const vNormalized = Float64Array.of(vParameter);
                surface.normalizeParameters(uNormalized, vNormalized);
                expect(Math.abs(uNormalized[0]! - 2.3)).toBeLessThanOrEqual(1e-14);
                expect(Math.abs(vNormalized[0]! - 3.4)).toBeLessThanOrEqual(1e-14);
            }
        }
    });

    it("WrongArgumentsOfTheEvaluationThrow", () => {
        const surface = new RectangleSurface();
        expect(() => surface.evaluateDerivative(0.5, 0.5, 0, 0)).toThrow(IllegalArgumentException);
        expect(() => surface.evaluateDerivative(0.5, 0.5, -1, 2)).toThrow(IllegalArgumentException);
        expect(() => surface.evaluateDerivative(0.5, 0.5, 2, -1)).toThrow(IllegalArgumentException);
        expect(() => surface.evaluateLocalPoint(0.5, 0.5, 1, 1, 1, 2)).toThrow(InvalidBSplineException);
        expect(() => surface.evaluateLocalPoint(0.5, 0.5, 1, 2, 2, 2)).toThrow(InvalidBSplineException);
        expect(() => surface.hasUContinuityOrder(-1)).toThrow(IllegalArgumentException);
    });

    it("ATorusIsExact", () => {
        const torus = new TorusSurface();
        expect(torus.isUClosed()).toBe(true);
        expect(torus.isVClosed()).toBe(true);
        for (let uSample = 0; uSample < 20; uSample++) {
            for (let vSample = 0; vSample < 20; vSample++) {
                const result = torus.evaluateUpToFirstDerivative(uSample / 5.0, vSample / 5.0);
                const point = result.getPoint();
                const ringDistance = Math.sqrt(point.x() * point.x() + point.y() * point.y()) - 3.0;
                expect(Math.abs(ringDistance * ringDistance + point.z() * point.z() - 1.0)).toBeLessThanOrEqual(1e-14);
                // The normal goes to the circle of the centers
                const normal = result.getFirstDerivativeU().crossProduct(result.getFirstDerivativeV()).normalized();
                const scale = 3.0 / (ringDistance + 3.0);
                const center = new Vector3Dd(point.x() * scale, point.y() * scale, 0.0);
                expect(Math.abs(normal.dotProduct(point.subtract(center)) - 1.0)).toBeLessThanOrEqual(1e-13);
            }
        }
    });

    it("ClosedOnlyInTheDirectionWhoseEndsAreEqual", () => {
        const surface = new RectangleSurface();
        expect(surface.isUClosed()).toBe(false);
        expect(surface.isVClosed()).toBe(false);
        surface.setPole(2, 1, surface.getPole(1, 1));
        surface.setPole(2, 2, surface.getPole(1, 2));
        expect(surface.isUClosed()).toBe(true);
        expect(surface.isVClosed()).toBe(false);
    });

    it("IsoparametricCurvesAreInTheSurface", () => {
        forEachSample((surface) => {
            const uParameter = NurbsTestReference.getNurbsTestParameters(
                surface.getUKnotSequence(),
                surface.getUDegree(),
            )[1]!;
            const vParameter = NurbsTestReference.getNurbsTestParameters(
                surface.getVKnotSequence(),
                surface.getVDegree(),
            )[2]!;
            const curveAtU = surface.getUIsoparametricCurve(uParameter);
            const curveAtV = surface.getVIsoparametricCurve(vParameter);
            expect(curveAtU.getDegree()).toBe(surface.getVDegree());
            expect(curveAtU.isPeriodic()).toBe(surface.isVPeriodic());
            expect(curveAtV.getDegree()).toBe(surface.getUDegree());
            expect(curveAtV.isPeriodic()).toBe(surface.isUPeriodic());
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                surface.getVKnotSequence(),
                surface.getVDegree(),
            )) {
                expectNear(
                    surface.evaluatePoint(uParameter, parameter),
                    curveAtU.evaluatePoint(parameter),
                    "curve at u",
                );
            }
            for (const parameter of NurbsTestReference.getNurbsTestParameters(
                surface.getUKnotSequence(),
                surface.getUDegree(),
            )) {
                expectNear(
                    surface.evaluatePoint(parameter, vParameter),
                    curveAtV.evaluatePoint(parameter),
                    "curve at v",
                );
            }
        });
    }, 120_000);

    it("ResolutionLimitsTheDistanceBetweenPoints", () => {
        forEachSample((sample) => {
            const surface = sample.copy();
            const uTolerance = Float64Array.of(0.0);
            const vTolerance = Float64Array.of(0.0);
            surface.computeParametricTolerance(0.01, uTolerance, vTolerance);
            expect(uTolerance[0]!).toBeGreaterThan(0.0);
            expect(vTolerance[0]!).toBeGreaterThan(0.0);
            let uSpeed = 0.0;
            let vSpeed = 0.0;
            for (const uParameter of NurbsTestReference.getNurbsTestParameters(
                surface.getUKnotSequence(),
                surface.getUDegree(),
            )) {
                for (const vParameter of NurbsTestReference.getNurbsTestParameters(
                    surface.getVKnotSequence(),
                    surface.getVDegree(),
                )) {
                    const result = surface.evaluateUpToFirstDerivative(uParameter, vParameter);
                    uSpeed = Math.max(uSpeed, result.getFirstDerivativeU().length());
                    vSpeed = Math.max(vSpeed, result.getFirstDerivativeV().length());
                }
            }
            expect(uSpeed * uTolerance[0]!).toBeLessThanOrEqual(0.01 * (1.0 + 1e-12));
            expect(vSpeed * vTolerance[0]!).toBeLessThanOrEqual(0.01 * (1.0 + 1e-12));
        });
    }, 120_000);

    it("ResolutionIsExchangedWithTheParameters", () => {
        forEachSample((surface) => {
            const original = surface.copy();
            const exchanged = surface.copy();
            const uTolerance = Float64Array.of(0.0);
            const vTolerance = Float64Array.of(0.0);
            const exchangedUTolerance = Float64Array.of(0.0);
            const exchangedVTolerance = Float64Array.of(0.0);
            original.computeParametricTolerance(0.01, uTolerance, vTolerance);
            exchanged.exchangeUV();
            exchanged.computeParametricTolerance(0.01, exchangedUTolerance, exchangedVTolerance);
            expect(Math.abs(exchangedVTolerance[0]! - uTolerance[0]!)).toBeLessThanOrEqual(1e-12 * uTolerance[0]!);
            expect(Math.abs(exchangedUTolerance[0]! - vTolerance[0]!)).toBeLessThanOrEqual(1e-12 * vTolerance[0]!);
        });
    }, 120_000);

    it("ResolutionIsComputedAgainAfterAChange", () => {
        const surface = new RectangleSurface();
        // The distance is shared by both parameters, that can change at the same time in perpendicular directions
        const distanceShare = Math.sqrt(0.5);
        const uTolerance = Float64Array.of(0.0);
        const vTolerance = Float64Array.of(0.0);
        surface.computeParametricTolerance(1.0, uTolerance, vTolerance);
        expect(Math.abs(uTolerance[0]! - distanceShare / 4.0)).toBeLessThanOrEqual(
            4.0 * JavaMath.ulp(distanceShare / 4.0),
        );
        expect(Math.abs(vTolerance[0]! - distanceShare / 3.0)).toBeLessThanOrEqual(
            4.0 * JavaMath.ulp(distanceShare / 3.0),
        );
        surface.exchangeUV();
        surface.computeParametricTolerance(1.0, uTolerance, vTolerance);
        expect(Math.abs(uTolerance[0]! - distanceShare / 3.0)).toBeLessThanOrEqual(
            4.0 * JavaMath.ulp(distanceShare / 3.0),
        );
        expect(Math.abs(vTolerance[0]! - distanceShare / 4.0)).toBeLessThanOrEqual(
            4.0 * JavaMath.ulp(distanceShare / 4.0),
        );
    });

    it("ContinuityIsTheLowestOfBothDirections", () => {
        const directions: NurbsTestDirection[] = NurbsTestReference.getNurbsTestDirections();
        // C1 and C2
        const surface = new SampleNurbsSurface(directions[2]!, directions[3]!, false, false);
        expect(surface.getContinuity()).toBe(ContinuityOrder.CONTINUITY_C1);
        expect(surface.hasUContinuityOrder(2)).toBe(false);
        expect(surface.hasVContinuityOrder(2)).toBe(true);
        expect(surface.getUKnotDistribution()).toBe(BSplineKnotDistribution.KNOT_DISTRIBUTION_NON_UNIFORM);
        expect(surface.getVKnotDistribution()).toBe(BSplineKnotDistribution.KNOT_DISTRIBUTION_UNIFORM);
        const uFirst = Float64Array.of(0.0);
        const uLast = Float64Array.of(0.0);
        const vFirst = Float64Array.of(0.0);
        const vLast = Float64Array.of(0.0);
        surface.computeBounds(uFirst, uLast, vFirst, vLast);
        expect(uFirst[0]!).toBe(0.0);
        expect(uLast[0]!).toBe(3.0);
        expect(vFirst[0]!).toBe(3.0); // without full multiplicity the domain is not the one of the knots
        expect(vLast[0]!).toBe(6.0);

        const firstKnot = Int32Array.of(0);
        const lastKnot = Int32Array.of(0);
        surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot);
        expect(firstKnot[0]!).toBe(2);
        expect(lastKnot[0]!).toBe(3);
        surface.locateUParameter(1.7, 1e-9, firstKnot, lastKnot, true);
        expect(firstKnot[0]!).toBe(5);
        surface.locateVParameter(5.0, 1e-9, firstKnot, lastKnot);
        expect(firstKnot[0]!).toBe(6);
        expect(lastKnot[0]!).toBe(6);
    });

    it("TheAlternateEvaluationIsAskedFirst", () => {
        const directions: NurbsTestDirection[] = NurbsTestReference.getNurbsTestDirections();
        for (let answeredOrder = -1; answeredOrder <= 4; answeredOrder++) {
            const surface = new SampleNurbsSurface(directions[2]!, directions[1]!, true, false);
            const alternate = new FixedEvaluation(answeredOrder);
            surface.setAlternateEvaluation(alternate);
            expect(alternate.validations).toBe(1);

            expectAnswer(surface, answeredOrder, 0, 0, 0, surface.evaluatePoint(0.4, 0.3));
            expectAnswer(
                surface,
                answeredOrder,
                1,
                1,
                0,
                surface.evaluateUpToFirstDerivative(0.4, 0.3).getFirstDerivativeU(),
            );
            expectAnswer(
                surface,
                answeredOrder,
                2,
                1,
                1,
                surface.evaluateUpToSecondDerivative(0.4, 0.3).getMixedDerivativeUV(),
            );
            expectAnswer(
                surface,
                answeredOrder,
                3,
                2,
                1,
                surface.evaluateUpToThirdDerivative(0.4, 0.3).getMixedDerivativeUUV(),
            );
            expectAnswer(surface, answeredOrder, 4, 2, 2, surface.evaluateDerivative(0.4, 0.3, 2, 2));
        }
    });

    it("TheAlternateEvaluationIsForgottenWithTheShape", () => {
        const surface = new RectangleSurface();
        const alternate = new FixedEvaluation(0);
        surface.setAlternateEvaluation(alternate);
        const copy = surface.copy();
        surface.increaseDegree(1, 1); // it changes nothing
        expect(surface.hasAlternateEvaluation()).toBe(true);
        surface.setPole(1, 1, new Vector3Dd(9.0, 9.0, 9.0));
        expect(surface.hasAlternateEvaluation()).toBe(false);
        expectNear(new Vector3Dd(9.0, 9.0, 9.0), surface.evaluatePoint(0.0, 0.0), "point");
        expect(copy.getAlternateEvaluation()).toBe(alternate);
        expect(copy.getPole(1, 1).x()).toBe(0.0);

        alternate.rejectsTheSurface = true;
        expect(() => surface.setAlternateEvaluation(alternate)).toThrow(IllegalArgumentException);
        expect(surface.hasAlternateEvaluation()).toBe(false);
    });
});
