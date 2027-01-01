import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import type { RangedArray } from "../../../common/dataStructures/RangedArray.js";
import type { RangedArray2D } from "../../../common/dataStructures/RangedArray2D.js";
import type { RangedArray2DOfDoubles } from "../../../common/dataStructures/RangedArray2DOfDoubles.js";
import type { RangedArrayOfDoubles } from "../../../common/dataStructures/RangedArrayOfDoubles.js";
import type { RangedArrayOfInts } from "../../../common/dataStructures/RangedArrayOfInts.js";
import { Vector3Dd } from "../../linealAlgebra/Vector3Dd.js";
import { PolynomialAlgorithms } from "../polynomial/PolynomialAlgorithms.js";
import { BSplineBasisRecurrence } from "./BSplineBasisRecurrence.js";
import { BSplineCurveAlgorithms } from "./BSplineCurveAlgorithms.js";
import { BSplineKnotAlgorithms } from "./BSplineKnotAlgorithms.js";

/** Form of the local poles prepared by prepareEvaluation. */
const enum SurfaceValue {
    CARTESIAN, // point; constant weights are dropped
    HOMOGENEOUS, // weighted point and weight, always rational when weights exist
    AFFINE, // weighted projection onto a direction and weight
}

/** Auxiliary structure providing buffers for poles and knots used in evaluation of bspline. */
class BSplineSurfaceDataContainer {
    private weightExponent = 0; // Binary scale of the homogeneous coefficients.
    private readonly poles: Float64Array;
    private readonly firstKnots: Float64Array;
    private readonly secondKnots: Float64Array;
    private readonly derivatives: Float64Array;
    public constructor(uDegree: number, vDegree: number) {
        this.poles = new Float64Array(4 * (Math.max(uDegree, 0) + 1) * (Math.max(vDegree, 0) + 1));
        this.firstKnots = new Float64Array(2 * BSplineSurfaceAlgorithms.MAXIMUM_DEGREE);
        this.secondKnots = new Float64Array(2 * BSplineSurfaceAlgorithms.MAXIMUM_DEGREE);
        this.derivatives = new Float64Array(48);
    }

    public getWeightExponent(): number {
        return this.weightExponent;
    }

    public setWeightExponent(value: number): void {
        this.weightExponent = value;
    }

    public getPoles(): Float64Array {
        return this.poles;
    }

    public getFirstKnots(): Float64Array {
        return this.firstKnots;
    }

    public getSecondKnots(): Float64Array {
        return this.secondKnots;
    }

    public getDerivatives(): Float64Array {
        return this.derivatives;
    }
}

/** What is done with each group of count poles that are contiguous in a row, from (row, column). */
type RowVisitor = (uPoleIndex: number, vPoleIndex: number, row: number, column: number, count: number) => void;

/** Stores a coefficient, which is four numbers, of the Taylor expansion. */
type CoefficientStore = (row: number, column: number, coefficient: Float64Array, exponent: number) => void;

/** The poles that have influence in a span of the surface. In a periodic surface they can straddle the last and first ones. */
class ActivePoles {
    private readonly poles: RangedArray2D<Vector3Dd>;
    private readonly firstRow: number;
    private readonly firstColumn: number;
    private readonly uDegree: number;
    private readonly vDegree: number;
    public constructor(
        poles: RangedArray2D<Vector3Dd>,
        firstRow: number,
        firstColumn: number,
        uDegree: number,
        vDegree: number,
    ) {
        this.poles = poles;
        this.firstRow = firstRow;
        this.firstColumn = firstColumn;
        this.uDegree = uDegree;
        this.vDegree = vDegree;
    }

    /** Visits each group of poles that are contiguous in a row. */
    public visitRows(visitor: RowVisitor): void {
        let column = this.firstColumn;
        for (let vPoleIndex = 0; vPoleIndex <= this.vDegree;) {
            const count = Math.min(this.vDegree + 1 - vPoleIndex, this.poles.getNumberOfColumns() - column);
            let row = this.firstRow;
            for (let uPoleIndex = 0; uPoleIndex <= this.uDegree; ++uPoleIndex) {
                visitor(uPoleIndex, vPoleIndex, row, column, count);
                if (++row === this.poles.getNumberOfRows()) {
                    row = 0;
                }
            }
            vPoleIndex += count;
            column = 0;
        }
    }

    /** Copies the poles to the evaluation buffer, multiplied by their scaled weights if rational. */
    public copyTo(
        mode: SurfaceValue,
        rational: boolean,
        evaluationData: BSplineSurfaceDataContainer,
        weights: RangedArray2DOfDoubles | null,
        isUFirst: boolean,
        origin: Vector3Dd | null,
        direction: Vector3Dd | null,
    ): void {
        const dimension = (mode === SurfaceValue.AFFINE ? 1 : 3) + (rational ? 1 : 0);
        const uStride = isUFirst ? dimension * (this.vDegree + 1) : dimension;
        const vStride = isUFirst ? dimension : dimension * (this.uDegree + 1);
        const targets = evaluationData.getPoles();
        this.visitRows((uPoleIndex, vPoleIndex, row, column, count) => {
            for (let offset = 0; offset < count; ++offset) {
                const pole = this.poles.at(row, column + offset);
                const target = uPoleIndex * uStride + (vPoleIndex + offset) * vStride;
                let weight = 1.0;
                if (rational) {
                    weight = JavaMath.scalb(weights!.at(row, column + offset), -evaluationData.getWeightExponent());
                    targets[target + dimension - 1] = weight;
                }
                if (mode === SurfaceValue.AFFINE) {
                    targets[target] = pole.subtract(origin!).dotProduct(direction!) * weight;
                } else {
                    targets[target] = pole.x() * weight;
                    targets[target + 1] = pole.y() * weight;
                    targets[target + 2] = pole.z() * weight;
                }
            }
        });
    }
}

/**
 * Algorithms of the B-spline surfaces. It is the `BSplSLib` of OCCT, and provides an implementation of geometric
 * functions for rational and non rational, periodic and non
 * periodic B-spline surface computation.
 *
 * It uses the methods for any number of dimensions of BSplineCurveAlgorithms.
 *
 * The B-spline surface is defined with:
 * . its control points :  RangedArray2D<Vector3Dd> poles
 * . its weights        :  RangedArray2D<double>    weights
 * . its knots and their multiplicity in the two parametric
 * direction U and V: RangedArray<double> uKnots, vKnots and
 * RangedArray<int> uMultiplicities, vMultiplicities.
 * . the degree of the normalized Spline functions:
 * UDegree, VDegree
 *
 * . the Booleans URational, VRational to know if the weights
 * are constant in the U or V direction.
 *
 * . the Booleans UPeriodic, VRational to know if the surface
 * is periodic in the U or V direction.
 *
 * Warnings: The bounds of UKnots and uMultiplicities should be the
 * same, the bounds of VKnots and vMultiplicities should be the same,
 * the bounds of Poles and Weights should be the same.
 *
 * The Control points representation is:
 * poles(Uorigin,Vorigin) ...................poles(Uorigin,Vend)
 * .                                     .
 * .                                     .
 * poles(Uend, Vorigin) .....................poles(Uend, Vend)
 *
 * For the double array the row indice corresponds to the
 * parametric U direction and the columns indice corresponds
 * to the parametric V direction.
 *
 * Note: weight and multiplicity arrays can be passed by pointer for
 * some functions so that NULL pointer is valid.
 * That means no weights/no multiplicities passed.
 *
 * KeyWords :
 * B-spline surface, Functions, Library
 *
 * References:
 * - [BOHM1984] Bohm, W., Farin, G., Kahmann, J. "A survey of curve and surface
 *   methods in CAGD". Computer Aided Geometric Design 1(1), 1984, pp. 1-60.
 * - [BOEH1988] Boehm, W. "On de Boor-like algorithms and blossoming". Computer
 *   Aided Geometric Design 5(1), 1988, pp. 71-79.
 * - [GOLD1990] Goldman, R. "Blossoming and knot insertion algorithms for B-spline
 *   curves". Computer Aided Geometric Design 7(1-4), 1990, pp. 69-81.
 * - [GIAUnd] Giaume, H. "Modelisation des surfaces en CAO". Peugeot SA, no date.
 * - [FARInd] Farin, G. "Curves and Surfaces for Computer Aided Geometric Design: A
 *   Practical Guide". Academic Press (the original comment gives no edition).
 */
export class BSplineSurfaceAlgorithms {
    private static readonly ZERO_COORDINATES: Float64Array = Float64Array.of(0.0, 0.0, 0.0);
    /** Maximum supported degree for B-spline surfaces. */
    public static readonly MAXIMUM_DEGREE: number = BSplineCurveAlgorithms.getMaximumDegree();

    /**
     * Select an interior interval from an already located parameter.
     * Periodic seam parameters are mapped to the requested derivative side.
     * Localization, trim tolerance and input validation belong to the caller.
     * @param parameter before local side selection
     * @param side -1 for left, +1 for right, 0 for default
     * @param locatedFirst lower located distinct-knot index
     * @param locatedLast upper located index; equal to first at a knot
     * @param firstKnot first knot index of the active spline domain
     * @param lastKnot last knot index of the active spline domain
     * @param knots distinct knots
     * @param isPeriodic whether this direction is periodic
     * @return selected nonempty interval and whether localization identified a knot
     */
    public static selectLocalSpan(
        parameter: number,
        side: number,
        locatedFirst: number,
        locatedLast: number,
        firstKnot: number,
        lastKnot: number,
        knots: RangedArrayOfDoubles,
        isPeriodic: boolean,
    ): BSplineSurfaceAlgorithms.LocalSpan {
        const result = new BSplineSurfaceAlgorithms.LocalSpan(
            parameter,
            locatedFirst,
            locatedLast,
            locatedFirst === locatedLast,
        );
        if (result.isKnot() && isPeriodic && (locatedFirst === firstKnot || locatedFirst === lastKnot)) {
            if (side < 0) {
                result.setFirst(lastKnot);
                result.setLast(lastKnot);
                result.setParameter(knots.getValue(lastKnot));
            } else if (side > 0) {
                result.setFirst(firstKnot);
                result.setLast(firstKnot);
                result.setParameter(knots.getValue(firstKnot));
            }
        }
        const firstSpan = Int32Array.of(result.getFirst());
        const lastSpan = Int32Array.of(result.getLast());
        BSplineSurfaceAlgorithms.selectSpanEnds(
            side,
            result.getFirst(),
            result.getLast(),
            firstSpan,
            lastSpan,
            firstKnot,
            lastKnot,
        );
        result.setFirst(firstSpan[0]!);
        result.setLast(lastSpan[0]!);
        return result;
    }

    /**
     * this is a one dimensional function
     * typedef  void (*EvaluatorFunction)  (
     * int     // Derivative Request
     * double    *   // StartEnd[2][2]
     * //  [0] = U
     * //  [1] = V
     * //        [0] = start
     * //        [1] = end
     * double        // UParameter
     * double        // VParamerer
     * double    &   // Result
     * int &) ;// Error Code
     * serves to multiply a given vectorial BSpline by a function
     * Computes the derivatives of a ratio of two-variables
     * functions x(u,v) / w(u,v) at orders
     * <N,M>, x(u,v) is a vector in dimension <3>.
     *
     * <ders> is an array containing the values of the
     * input derivatives from 0 to Math.min(<N>,<uDegree>), 0 to
     * Math.min(<M>,<vDegree>). For orders higher than
     * <uDegree,vDegree> the input derivatives are assumed to
     * be 0.
     *
     * The <ders> is a 2d array and the dimension of the
     * lines is always (<vDegree>+1) * (<3>+1), even
     * if <N> is smaller than <uDegree> (the derivatives
     * higher than <N> are not used).
     *
     * Content of <ders>:
     *
     * x(i,j)[k] means: the composant k of x derivated
     * (i) times in u and (j) times in v.
     *
     * ... First line ...
     *
     * x[1],x[2],...,x[3],w
     * x(0,1)[1],...,x(0,1)[3],w(1,0)
     * ...
     * x(0,vDegree)[1],...,x(0,vDegree)[3],w(0,vDegree)
     *
     * ... Then second line ...
     *
     * x(1,0)[1],...,x(1,0)[3],w(1,0)
     * x(1,1)[1],...,x(1,1)[3],w(1,1)
     * ...
     * x(1,vDegree)[1],...,x(1,vDegree)[3],w(1,vDegree)
     *
     * ...
     *
     * ... Last line ...
     *
     * x(uDegree,0)[1],...,x(uDegree,0)[3],w(uDegree,0)
     * x(uDegree,1)[1],...,x(uDegree,1)[3],w(uDegree,1)
     * ...
     * x(uDegree,vDegree)[1],...,x(uDegree,vDegree)[3],w(uDegree,vDegree)
     *
     * If <all> is false, only the derivative at order
     * <N,M> is computed. <rationalDerivatives> is an array of length
     * 3 which will contain the result :
     *
     * x(1)/w , x(2)/w ,  ... derivated <N> <M> times
     *
     * If <all> is true multiples derivatives are
     * computed. all the derivatives (i,j) with 0 <= i+j
     * <= Math.max(N,M) are computed. <rationalDerivatives> is an array of
     * length 3 * (<N>+1) * (<M>+1) which will contains:
     *
     * x(1)/w , x(2)/w ,  ...
     * x(1)/w , x(2)/w ,  ... derivated <0,1> times
     * x(1)/w , x(2)/w ,  ... derivated <0,2> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <0,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <1,0> times
     * x(1)/w , x(2)/w ,  ... derivated <1,1> times
     * ...
     * x(1)/w , x(2)/w ,  ... derivated <1,N> times
     *
     * x(1)/w , x(2)/w ,  ... derivated <N,0> times
     * ....
     * Warning: <rationalDerivatives> must be dimensioned properly.
     */
    public static computeRationalDerivative(
        uDegree: number,
        vDegree: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
        homogeneousDerivatives: Float64Array,
        homogeneousDerivativesOffset: number,
        rationalDerivatives: Float64Array,
        rationalDerivativesOffset: number,
        all = true,
    ): void {
        //
        //  if all is True all derivatives are computed. if Not only
        //  the requested N, M is computed
        //
        //                                           Numerator(u,v)
        //   let f(u,v) be a rational function  = ------------------
        //                                         Denominator(u,v)
        //
        //
        //   Let (N,M) the order of the derivatives we want : then since
        //   we have :
        //
        //         Numerator = f * Denominator
        //
        //   we derive :
        //
        //   (N,M)         1           (         (N M)                  (p q)            (N -p M-q) )
        //  f       =  ------------    (  Numerator   -  SUM SUM  a   * f    * Denominator          )
        //                       (0,0) (                 p<N q<M   p q                              )
        //             Denominator
        //
        //   with :
        //
        //              ( N )  ( M )
        //    a      =  (   )  (   )
        //     p q      ( p )  ( q )
        //
        //
        //   homogeneousDerivatives is an array where derivatives are stored in the following form
        //   Numerator is assumee to have 3 functions that is a vector of dimension
        //   3
        //
        //             (0,0)           (0,0)                       (0, DegV)           (0, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //             (1,0)           (1,0)                       (1, DegV)           (1, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //         ...........................................................
        //
        //
        //            (DegU,0)        (DegU,0)                  (DegU, DegV)           (DegU, DegV)
        //     Numerator     Denominator      ...         Numerator          Denominator
        //
        //
        let vOrder: number;
        let vLowerOrder: number;
        let lowerOrderIndex: number;
        let weightIndex: number;
        let uOrderLimit: number;
        let vOrderLimit: number;
        let vectorIndex: number;
        let weightStoreIndex: number;

        const vOrderCount = vDerivativeOrder + 1;
        const uOrderCount = uDerivativeOrder + 1;
        let uOrder: number;
        const vectorStride = (vOrderCount << 1) + vOrderCount;
        const homogeneousStride = (vDegree + 1) << 2;

        const numberOfDerivatives = uOrderCount * vOrderCount;
        const numberOfCoordinates = all ? 0 : 3 * numberOfDerivatives;
        const storedDerivatives = new Float64Array(numberOfCoordinates);
        let resultArray = all ? rationalDerivatives : storedDerivatives;
        let resultArrayOffset = all ? rationalDerivativesOffset : 0;
        const storedWeights = new Float64Array(numberOfDerivatives);
        const homogeneousArray = homogeneousDerivatives;
        const homogeneousArrayOffset = homogeneousDerivativesOffset;
        let factor: number;

        const denominator = 1.0 / homogeneousArray[homogeneousArrayOffset + 3]!;
        let vectorRowStart = 0;
        let homogeneousRowStart = 0;
        if (uDegree < uDerivativeOrder) {
            uOrderLimit = uDegree;
        } else {
            uOrderLimit = uDerivativeOrder;
        }
        if (vDegree < vDerivativeOrder) {
            vOrderLimit = vDegree;
        } else {
            vOrderLimit = vDerivativeOrder;
        }
        const uAvailableCount = uOrderLimit + 1;
        const vAvailableCount = vOrderLimit + 1;
        let weightRowStart = -vOrderCount;

        for (uOrder = 0; uOrder < uAvailableCount; uOrder++) {
            weightRowStart += vOrderCount;
            vectorIndex = vectorRowStart;
            let homogeneousIndex = homogeneousRowStart;
            weightStoreIndex = weightRowStart;

            for (vOrder = 0; vOrder < vAvailableCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++]!;
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++]!;
                resultArray[resultArrayOffset + vectorIndex++] =
                    homogeneousArray[homogeneousArrayOffset + homogeneousIndex++]!;
                storedWeights[weightStoreIndex++] = homogeneousArray[homogeneousArrayOffset + homogeneousIndex++]!;
            }

            for (vOrder = vAvailableCount; vOrder < vOrderCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] = 0;
                resultArray[resultArrayOffset + vectorIndex++] = 0;
                resultArray[resultArrayOffset + vectorIndex++] = 0;
                storedWeights[weightStoreIndex++] = 0;
            }
            homogeneousRowStart += homogeneousStride;
            vectorRowStart += vectorStride;
        }
        vectorIndex = uAvailableCount * vectorStride;
        weightStoreIndex = uAvailableCount * vOrderCount;

        for (uOrder = uAvailableCount; uOrder < uOrderCount; uOrder++) {
            for (vOrder = 0; vOrder < vOrderCount; vOrder++) {
                resultArray[resultArrayOffset + vectorIndex++] = 0.0;
                resultArray[resultArrayOffset + vectorIndex++] = 0.0;
                resultArray[resultArrayOffset + vectorIndex++] = 0.0;
                storedWeights[weightStoreIndex++] = 0.0;
            }
        }

        // ---------------  Calculation ----------------
        weightRowStart = -vOrderCount;
        let resultRowStart = -vectorStride;

        for (uOrder = 0; uOrder <= uDerivativeOrder; uOrder++) {
            weightRowStart += vOrderCount;
            resultRowStart += vectorStride;
            let resultIndex = resultRowStart - 3;
            let weightEnd = weightRowStart;

            for (vOrder = 0; vOrder <= vDerivativeOrder; vOrder++) {
                weightEnd++;
                let lowerWeightOffset = -vOrderCount;
                let lowerResultOffset = -vectorStride;
                resultIndex += 3;

                for (let uLowerOrder = 0; uLowerOrder < uOrder; uLowerOrder++) {
                    lowerWeightOffset += vOrderCount;
                    lowerResultOffset += vectorStride;
                    lowerOrderIndex = lowerResultOffset;
                    weightIndex = weightEnd - lowerWeightOffset;
                    const uBinomial = PolynomialAlgorithms.getBinomialCoefficient(uOrder, uLowerOrder);

                    for (vLowerOrder = 0; vLowerOrder <= vOrder; vLowerOrder++) {
                        weightIndex--;
                        factor =
                            uBinomial *
                            PolynomialAlgorithms.getBinomialCoefficient(vOrder, vLowerOrder) *
                            storedWeights[weightIndex]!;
                        resultArray[resultArrayOffset + resultIndex]! -=
                            factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                        lowerOrderIndex++;
                        resultIndex++;
                        resultArray[resultArrayOffset + resultIndex]! -=
                            factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                        lowerOrderIndex++;
                        resultIndex++;
                        resultArray[resultArrayOffset + resultIndex]! -=
                            factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                        lowerOrderIndex++;
                        resultIndex -= 2;
                    }
                }
                lowerOrderIndex = resultRowStart;
                weightIndex = vOrder + 1;
                const uBinomial = PolynomialAlgorithms.getBinomialCoefficient(uOrder, uOrder);

                for (vLowerOrder = 0; vLowerOrder < vOrder; vLowerOrder++) {
                    weightIndex--;
                    factor =
                        uBinomial *
                        PolynomialAlgorithms.getBinomialCoefficient(vOrder, vLowerOrder) *
                        storedWeights[weightIndex]!;
                    resultArray[resultArrayOffset + resultIndex]! -=
                        factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultArrayOffset + resultIndex]! -=
                        factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                    lowerOrderIndex++;
                    resultIndex++;
                    resultArray[resultArrayOffset + resultIndex]! -=
                        factor * resultArray[resultArrayOffset + lowerOrderIndex]!;
                    lowerOrderIndex++;
                    resultIndex -= 2;
                }
                resultArray[resultArrayOffset + resultIndex]! *= denominator;
                resultIndex++;
                resultArray[resultArrayOffset + resultIndex]! *= denominator;
                resultIndex++;
                resultArray[resultArrayOffset + resultIndex]! *= denominator;
                resultIndex -= 2;
            }
        }
        if (!all) {
            resultArray = rationalDerivatives;
            resultArrayOffset = rationalDerivativesOffset;
            lowerOrderIndex = uDerivativeOrder * vOrderCount + vDerivativeOrder;
            lowerOrderIndex = (lowerOrderIndex << 1) + lowerOrderIndex;
            resultArray[resultArrayOffset] = storedDerivatives[lowerOrderIndex]!;
            lowerOrderIndex++;
            resultArray[resultArrayOffset + 1] = storedDerivatives[lowerOrderIndex]!;
            lowerOrderIndex++;
            resultArray[resultArrayOffset + 2] = storedDerivatives[lowerOrderIndex]!;
        }
    }

    /**
     * Evaluates the affine scalar (S(U,V) - origin) dot direction at the active poles.
     * Subtracting the origin before spline interpolation preserves small residuals.
     * @param uParameter U parameter inside the nonperiodic spline domain
     * @param vParameter V parameter inside the nonperiodic spline domain
     * @param poles surface poles in U and V order
     * @param weights positive weights, or null for a polynomial surface
     * @param uKnots flat U knot sequence
     * @param vKnots flat V knot sequence
     * @param uDegree U degree
     * @param vDegree V degree
     * @param origin origin of the affine equation
     * @param direction direction of its linear part
     * @return The scalar value at the given parameters.
     */
    public static evaluateAffine(
        uParameter: number,
        vParameter: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uDegree: number,
        vDegree: number,
        origin: Vector3Dd,
        direction: Vector3Dd,
    ): number {
        const data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);
        const isRational: boolean[] = new Array<boolean>(1);
        BSplineSurfaceAlgorithms.prepareEvaluationOfMode(
            SurfaceValue.AFFINE,
            uParameter,
            vParameter,
            uKnots.getLower(),
            vKnots.getLower(),
            uDegree,
            vDegree,
            weights !== null,
            false,
            false,
            false,
            poles,
            weights,
            uKnots,
            vKnots,
            null,
            null,
            firstParameter,
            secondParameter,
            firstDegree,
            secondDegree,
            isRational,
            data,
            origin,
            direction,
        );
        BSplineSurfaceAlgorithms.evaluatePrepared(
            firstParameter[0]!,
            secondParameter[0]!,
            firstDegree[0]!,
            secondDegree[0]!,
            isRational[0]! ? 2 : 1,
            data,
        );
        return isRational[0]! ? data.getPoles()[0]! / data.getPoles()[1]! : data.getPoles()[0]!;
    }

    public static computePoint(
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
    ): Vector3Dd {
        const point: Vector3Dd[] = new Array<Vector3Dd>(1);
        BSplineSurfaceAlgorithms.evaluateSurfacePoint(
            SurfaceValue.CARTESIAN,
            uParameter,
            vParameter,
            uIndex,
            vIndex,
            poles,
            weights,
            uKnots,
            vKnots,
            uMultiplicities,
            vMultiplicities,
            uDegree,
            vDegree,
            uRational,
            vRational,
            uPeriodic,
            vPeriodic,
            point,
        );
        return point[0]!;
    }

    public static computeUpToFirstDerivative(
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
    ): Vector3Dd[] {
        const rational: boolean[] = new Array<boolean>(1);
        let dimension: number;
        let coordinatesPerRow: number;
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);
        let pointCoordinates: Float64Array | null = null;
        let pointCoordinatesOffset = 0;
        let firstDerivativeUCoordinates: Float64Array | null = null;
        let firstDerivativeUCoordinatesOffset = 0;
        let firstDerivativeVCoordinates: Float64Array | null = null;
        let firstDerivativeVCoordinatesOffset = 0;
        const evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (
            BSplineSurfaceAlgorithms.prepareEvaluation(
                uParameter,
                vParameter,
                uIndex,
                vIndex,
                uDegree,
                vDegree,
                uRational,
                vRational,
                uPeriodic,
                vPeriodic,
                poles,
                weights,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                firstParameter,
                secondParameter,
                firstDegree,
                secondDegree,
                rational,
                evaluationData,
            )
        ) {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    1,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluate(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    1,
                    1,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    1,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluate(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
            }
        } else {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    1,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluate(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    1,
                    1,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    1,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluate(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
            }
        }

        return [
            BSplineSurfaceAlgorithms.createVector(pointCoordinates, pointCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset),
        ];
    }

    public static computeUpToSecondDerivative(
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
    ): Vector3Dd[] {
        const rational: boolean[] = new Array<boolean>(1);
        let dimension: number;
        let coordinatesPerRow: number;
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);
        let pointCoordinates: Float64Array | null = null;
        let pointCoordinatesOffset = 0;
        let firstDerivativeUCoordinates: Float64Array | null = null;
        let firstDerivativeUCoordinatesOffset = 0;
        let firstDerivativeVCoordinates: Float64Array | null = null;
        let firstDerivativeVCoordinatesOffset = 0;
        let secondDerivativeUCoordinates: Float64Array | null = null;
        let secondDerivativeUCoordinatesOffset = 0;
        let secondDerivativeVCoordinates: Float64Array | null = null;
        let secondDerivativeVCoordinatesOffset = 0;
        let mixedDerivativeUVCoordinates: Float64Array | null = null;
        let mixedDerivativeUVCoordinatesOffset = 0;
        const evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (
            BSplineSurfaceAlgorithms.prepareEvaluation(
                uParameter,
                vParameter,
                uIndex,
                vIndex,
                uDegree,
                vDegree,
                uRational,
                vRational,
                uPeriodic,
                vPeriodic,
                poles,
                weights,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                firstParameter,
                secondParameter,
                firstDegree,
                secondDegree,
                rational,
                evaluationData,
            )
        ) {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    2,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    2,
                    2,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 18;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 12;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    2,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset =
                    pointCoordinatesOffset + (secondDegree[0]! << 1) + secondDegree[0]! + 6;
            }
        } else {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    2,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    2,
                    2,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 18;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 12;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    2,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    1,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset =
                    pointCoordinatesOffset + (secondDegree[0]! << 1) + secondDegree[0]! + 6;
            }
        }

        return [
            BSplineSurfaceAlgorithms.createVector(pointCoordinates, pointCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(secondDerivativeUCoordinates, secondDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(secondDerivativeVCoordinates, secondDerivativeVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(mixedDerivativeUVCoordinates, mixedDerivativeUVCoordinatesOffset),
        ];
    }

    public static computeUpToThirdDerivative(
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
    ): Vector3Dd[] {
        const rational: boolean[] = new Array<boolean>(1);
        let dimension: number;
        let coordinatesPerRow: number;
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);
        let pointCoordinates: Float64Array | null = null;
        let pointCoordinatesOffset = 0;
        let firstDerivativeUCoordinates: Float64Array | null = null;
        let firstDerivativeUCoordinatesOffset = 0;
        let firstDerivativeVCoordinates: Float64Array | null = null;
        let firstDerivativeVCoordinatesOffset = 0;
        let secondDerivativeUCoordinates: Float64Array | null = null;
        let secondDerivativeUCoordinatesOffset = 0;
        let secondDerivativeVCoordinates: Float64Array | null = null;
        let secondDerivativeVCoordinatesOffset = 0;
        let mixedDerivativeUVCoordinates: Float64Array | null = null;
        let mixedDerivativeUVCoordinatesOffset = 0;
        let thirdDerivativeUCoordinates: Float64Array | null = null;
        let thirdDerivativeUCoordinatesOffset = 0;
        let thirdDerivativeVCoordinates: Float64Array | null = null;
        let thirdDerivativeVCoordinatesOffset = 0;
        let thirdDerivativeUUVCoordinates: Float64Array | null = null;
        let thirdDerivativeUUVCoordinatesOffset = 0;
        let thirdDerivativeUVVCoordinates: Float64Array | null = null;
        let thirdDerivativeUVVCoordinatesOffset = 0;
        const evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        if (
            BSplineSurfaceAlgorithms.prepareEvaluation(
                uParameter,
                vParameter,
                uIndex,
                vIndex,
                uDegree,
                vDegree,
                uRational,
                vRational,
                uPeriodic,
                vPeriodic,
                poles,
                weights,
                uKnots,
                vKnots,
                uMultiplicities,
                vMultiplicities,
                firstParameter,
                secondParameter,
                firstDegree,
                secondDegree,
                rational,
                evaluationData,
            )
        ) {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    3,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    3,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        1,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                if (firstDegree[0]! > 2) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow,
                    );
                }
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    3,
                    3,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 12;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 24;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 15;
                thirdDerivativeUCoordinates = pointCoordinates;
                thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 36;
                thirdDerivativeVCoordinates = pointCoordinates;
                thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                thirdDerivativeUUVCoordinates = pointCoordinates;
                thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + 27;
                thirdDerivativeUVVCoordinates = pointCoordinates;
                thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + 18;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    3,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    3,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        1,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                if (firstDegree[0]! > 2) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow,
                    );
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 3;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                    thirdDerivativeUUVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUUVCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                    thirdDerivativeUUVCoordinates = pointCoordinates;
                    thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) + 3;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                    thirdDerivativeUVVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUVVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 6;
                    thirdDerivativeUVVCoordinates = pointCoordinates;
                    thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow + 6;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset =
                    pointCoordinatesOffset + (secondDegree[0]! << 1) + secondDegree[0]! + 6;
                if (uDegree <= 2) {
                    thirdDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUCoordinatesOffset = 0;
                } else {
                    thirdDerivativeUCoordinates = pointCoordinates;
                    thirdDerivativeUCoordinatesOffset =
                        pointCoordinatesOffset + (coordinatesPerRow << 1) + coordinatesPerRow;
                }
                if (vDegree <= 2) {
                    thirdDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeVCoordinatesOffset = 0;
                } else {
                    thirdDerivativeVCoordinates = pointCoordinates;
                    thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 9;
                }
            }
        } else {
            if (rational[0]!) {
                dimension = 4;
                coordinatesPerRow = (secondDegree[0]! + 1) << 2;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    3,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    3,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        1,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                if (firstDegree[0]! > 2) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow,
                    );
                }
                BSplineSurfaceAlgorithms.computeRationalDerivative(
                    firstDegree[0]!,
                    secondDegree[0]!,
                    3,
                    3,
                    evaluationData.getPoles(),
                    0,
                    evaluationData.getDerivatives(),
                    0,
                );
                pointCoordinates = evaluationData.getDerivatives();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + 12;
                secondDerivativeUCoordinates = pointCoordinates;
                secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                secondDerivativeVCoordinates = pointCoordinates;
                secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + 24;
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset = pointCoordinatesOffset + 15;
                thirdDerivativeUCoordinates = pointCoordinates;
                thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                thirdDerivativeVCoordinates = pointCoordinates;
                thirdDerivativeVCoordinatesOffset = pointCoordinatesOffset + 36;
                thirdDerivativeUUVCoordinates = pointCoordinates;
                thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + 18;
                thirdDerivativeUVVCoordinates = pointCoordinates;
                thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + 27;
            } else {
                dimension = 3;
                coordinatesPerRow = secondDegree[0]! + 1;
                coordinatesPerRow = (coordinatesPerRow << 1) + coordinatesPerRow;
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    firstParameter[0]!,
                    firstDegree[0]!,
                    3,
                    evaluationData.getFirstKnots(),
                    0,
                    coordinatesPerRow,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    3,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    0,
                );
                BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                    secondParameter[0]!,
                    secondDegree[0]!,
                    2,
                    evaluationData.getSecondKnots(),
                    0,
                    dimension,
                    evaluationData.getPoles(),
                    coordinatesPerRow,
                );
                if (firstDegree[0]! > 1) {
                    BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        1,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        coordinatesPerRow << 1,
                    );
                }
                if (firstDegree[0]! > 2) {
                    BSplineCurveAlgorithms.evaluate(
                        secondParameter[0]!,
                        secondDegree[0]!,
                        evaluationData.getSecondKnots(),
                        0,
                        dimension,
                        evaluationData.getPoles(),
                        (coordinatesPerRow << 1) + coordinatesPerRow,
                    );
                }
                pointCoordinates = evaluationData.getPoles();
                pointCoordinatesOffset = 0;
                firstDerivativeUCoordinates = pointCoordinates;
                firstDerivativeUCoordinatesOffset = pointCoordinatesOffset + 3;
                firstDerivativeVCoordinates = pointCoordinates;
                firstDerivativeVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow;
                if (uDegree <= 1) {
                    secondDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeUCoordinatesOffset = 0;
                    thirdDerivativeUUVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUUVCoordinatesOffset = 0;
                } else {
                    secondDerivativeUCoordinates = pointCoordinates;
                    secondDerivativeUCoordinatesOffset = pointCoordinatesOffset + 6;
                    thirdDerivativeUUVCoordinates = pointCoordinates;
                    thirdDerivativeUUVCoordinatesOffset = pointCoordinatesOffset + coordinatesPerRow + 6;
                }
                if (vDegree <= 1) {
                    secondDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    secondDerivativeVCoordinatesOffset = 0;
                    thirdDerivativeUVVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUVVCoordinatesOffset = 0;
                } else {
                    secondDerivativeVCoordinates = pointCoordinates;
                    secondDerivativeVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1);
                    thirdDerivativeUVVCoordinates = pointCoordinates;
                    thirdDerivativeUVVCoordinatesOffset = pointCoordinatesOffset + (coordinatesPerRow << 1) + 3;
                }
                mixedDerivativeUVCoordinates = pointCoordinates;
                mixedDerivativeUVCoordinatesOffset =
                    pointCoordinatesOffset + (secondDegree[0]! << 1) + secondDegree[0]! + 6;
                if (uDegree <= 2) {
                    thirdDerivativeUCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeUCoordinatesOffset = 0;
                } else {
                    thirdDerivativeUCoordinates = pointCoordinates;
                    thirdDerivativeUCoordinatesOffset = pointCoordinatesOffset + 9;
                }
                if (vDegree <= 2) {
                    thirdDerivativeVCoordinates = BSplineSurfaceAlgorithms.ZERO_COORDINATES;
                    thirdDerivativeVCoordinatesOffset = 0;
                } else {
                    thirdDerivativeVCoordinates = pointCoordinates;
                    thirdDerivativeVCoordinatesOffset =
                        pointCoordinatesOffset + (coordinatesPerRow << 1) + coordinatesPerRow;
                }
            }
        }

        return [
            BSplineSurfaceAlgorithms.createVector(pointCoordinates, pointCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeUCoordinates, firstDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(firstDerivativeVCoordinates, firstDerivativeVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(secondDerivativeUCoordinates, secondDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(secondDerivativeVCoordinates, secondDerivativeVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(mixedDerivativeUVCoordinates, mixedDerivativeUVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(thirdDerivativeUCoordinates, thirdDerivativeUCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(thirdDerivativeVCoordinates, thirdDerivativeVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(thirdDerivativeUUVCoordinates, thirdDerivativeUUVCoordinatesOffset),
            BSplineSurfaceAlgorithms.createVector(thirdDerivativeUVVCoordinates, thirdDerivativeUVVCoordinatesOffset),
        ];
    }

    public static computeDerivative(
        uParameter: number,
        vParameter: number,
        uDerivativeOrder: number,
        vDerivativeOrder: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
    ): Vector3Dd {
        const rational: boolean[] = new Array<boolean>(1);
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);

        const evaluationData = new BSplineSurfaceDataContainer(uDegree, vDegree);
        const isUFirst = BSplineSurfaceAlgorithms.prepareEvaluation(
            uParameter,
            vParameter,
            uIndex,
            vIndex,
            uDegree,
            vDegree,
            uRational,
            vRational,
            uPeriodic,
            vPeriodic,
            poles,
            weights,
            uKnots,
            vKnots,
            uMultiplicities,
            vMultiplicities,
            firstParameter,
            secondParameter,
            firstDegree,
            secondDegree,
            rational,
            evaluationData,
        );
        const dimension = rational[0]! ? 4 : 3;

        if (!rational[0]!) {
            if (uDerivativeOrder > uDegree || vDerivativeOrder > vDegree) {
                return new Vector3Dd(0, 0, 0);
            }
        }

        const firstDerivativeOrder = isUFirst ? uDerivativeOrder : vDerivativeOrder;
        const secondDerivativeOrder = isUFirst ? vDerivativeOrder : uDerivativeOrder;

        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
            firstParameter[0]!,
            firstDegree[0]!,
            firstDerivativeOrder,
            evaluationData.getFirstKnots(),
            0,
            dimension * (secondDegree[0]! + 1),
            evaluationData.getPoles(),
            0,
        );

        for (let rowIndex = 0; rowIndex <= Math.min(firstDerivativeOrder, firstDegree[0]!); rowIndex++) {
            BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
                secondParameter[0]!,
                secondDegree[0]!,
                secondDerivativeOrder,
                evaluationData.getSecondKnots(),
                0,
                dimension,
                evaluationData.getPoles(),
                rowIndex * dimension * (secondDegree[0]! + 1),
            );
        }

        let derivativeCoordinates: Float64Array | null = null;
        let derivativeCoordinatesOffset = 0;
        if (rational[0]!) {
            BSplineSurfaceAlgorithms.computeRationalDerivative(
                firstDegree[0]!,
                secondDegree[0]!,
                firstDerivativeOrder,
                secondDerivativeOrder,
                evaluationData.getPoles(),
                0,
                evaluationData.getDerivatives(),
                0,
                false,
            );
            derivativeCoordinates = evaluationData.getDerivatives();
            derivativeCoordinatesOffset = 0; // because all is false above
        } else {
            derivativeCoordinates = evaluationData.getPoles();
            derivativeCoordinatesOffset =
                (firstDerivativeOrder * (secondDegree[0]! + 1) + secondDerivativeOrder) * dimension;
        }

        return BSplineSurfaceAlgorithms.createVector(derivativeCoordinates, derivativeCoordinatesOffset);
    }

    /**
     * Computes the poles and weights of an isoparametric
     * curve at parameter <param> (UIso if <isConstantU> is True,
     * VIso else).
     */
    public static computeIsoparametricCurve(
        parameter: number,
        isConstantU: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        degree: number,
        periodic: boolean,
        curvePoles: RangedArray<Vector3Dd>,
        curveWeights: RangedArrayOfDoubles | null,
    ): void {
        const index = Int32Array.of(0);
        const newParameter = Float64Array.of(parameter);
        const rational = weights !== null;
        const dimension = rational ? 4 : 3;

        // compute local knots
        const numberOfKnots = 2 * degree;
        const localKnots = new Float64Array(numberOfKnots);
        BSplineKnotAlgorithms.locateParameter(
            degree,
            knots,
            multiplicities,
            newParameter[0]!,
            periodic,
            index,
            newParameter,
        );
        BSplineKnotAlgorithms.buildKnots(degree, index[0]!, periodic, knots, multiplicities, localKnots, 0);
        if (multiplicities === null) {
            index[0]! -= knots.getLower() + degree;
        } else {
            index[0] = BSplineKnotAlgorithms.getPoleIndex(degree, index[0]!, periodic, multiplicities);
        }

        // copy the local poles
        let firstPoleIndex: number;
        let lastPoleIndex: number;
        let firstCurveIndex: number;
        let lastCurveIndex: number;

        if (isConstantU) {
            firstPoleIndex = poles.getLowerRow();
            lastPoleIndex = poles.getUpperRow();
            firstCurveIndex = poles.getLowerCol();
            lastCurveIndex = poles.getUpperCol();
        } else {
            firstPoleIndex = poles.getLowerCol();
            lastPoleIndex = poles.getUpperCol();
            firstCurveIndex = poles.getLowerRow();
            lastCurveIndex = poles.getUpperRow();
        }

        const localPoles = new Float64Array((degree + 1) * (lastCurveIndex - firstCurveIndex + 1) * dimension);

        let localPole = localPoles;
        let localPoleOffset = 0;
        index[0]! += firstPoleIndex;

        for (let functionIndex = 0; functionIndex <= degree; functionIndex++) {
            for (let curveIndex = firstCurveIndex; curveIndex <= lastCurveIndex; curveIndex++) {
                const point = isConstantU
                    ? poles.getValue(index[0]!, curveIndex)
                    : poles.getValue(curveIndex, index[0]!);
                if (rational) {
                    const weight = isConstantU
                        ? weights!.getValue(index[0]!, curveIndex)
                        : weights!.getValue(curveIndex, index[0]!);
                    localPole[localPoleOffset + 3] = weight;
                    localPole[localPoleOffset] = point.x() * weight;
                    localPole[localPoleOffset + 1] = point.y() * weight;
                    localPole[localPoleOffset + 2] = point.z() * weight;
                } else {
                    localPole[localPoleOffset] = point.x();
                    localPole[localPoleOffset + 1] = point.y();
                    localPole[localPoleOffset + 2] = point.z();
                }
                localPoleOffset += dimension;
            }
            index[0]!++;
            if (index[0]! > lastPoleIndex) {
                index[0] = firstPoleIndex;
            }
        }

        // compute the iso
        BSplineCurveAlgorithms.evaluate(
            newParameter[0]!,
            degree,
            localKnots,
            0,
            (lastCurveIndex - firstCurveIndex + 1) * dimension,
            localPoles,
            0,
        );

        // get the result
        localPole = localPoles;
        localPoleOffset = 0;

        for (let curvePoleIndex = curvePoles.getLower(); curvePoleIndex <= curvePoles.getUpper(); curvePoleIndex++) {
            if (rational) {
                const poleWeight = localPole[localPoleOffset + 3]!;
                curveWeights!.setValue(curvePoleIndex, poleWeight);
                curvePoles.setValue(
                    curvePoleIndex,
                    new Vector3Dd(
                        localPole[localPoleOffset]! / poleWeight,
                        localPole[localPoleOffset + 1]! / poleWeight,
                        localPole[localPoleOffset + 2]! / poleWeight,
                    ),
                );
            } else {
                curvePoles.setValue(curvePoleIndex, BSplineSurfaceAlgorithms.createVector(localPole, localPoleOffset));
            }
            localPoleOffset += dimension;
        }

        // if the input is not rational but weights are wanted
        if (!rational && curveWeights !== null) {
            for (
                let curvePoleIndex = curveWeights.getLower();
                curvePoleIndex <= curveWeights.getUpper();
                curvePoleIndex++
            ) {
                curveWeights.setValue(curvePoleIndex, 1);
            }
        }
    }

    /** Used as argument for a non rational curve. */
    public static noWeights(): RangedArray2DOfDoubles | null {
        return null;
    }

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * If rational computes the homogeneous Taylor expansion
     * for the numerator and stores it in cachePoles
     */
    public static buildCache(
        uParameter: number,
        vParameter: number,
        uSpanDomain: number,
        vSpanDomain: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
        uDegree: number,
        vDegree: number,
        uIndex: number,
        vIndex: number,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        cachePoles: RangedArray2D<Vector3Dd>,
        cacheWeights: RangedArray2DOfDoubles | null,
    ): void;

    /**
     * Perform the evaluation of the Taylor expansion
     * of the Bspline normalized between 0 and 1.
     * Stores the coefficients in an array. Rational numerator and denominator
     * coefficients share a binary scale to keep their ratio representable.
     */
    public static buildCache(
        uParameter: number,
        vParameter: number,
        uSpanDomain: number,
        vSpanDomain: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
        uDegree: number,
        vDegree: number,
        uIndex: number,
        vIndex: number,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        cacheArray: RangedArray2DOfDoubles,
    ): void;
    public static buildCache(...args: unknown[]): void {
        if (args.length === 16) {
            BSplineSurfaceAlgorithms.buildCacheOfPolesAndWeights(
                ...(args as [
                    uParameter: number,
                    vParameter: number,
                    uSpanDomain: number,
                    vSpanDomain: number,
                    uPeriodic: boolean,
                    vPeriodic: boolean,
                    uDegree: number,
                    vDegree: number,
                    uIndex: number,
                    vIndex: number,
                    uFlatKnots: RangedArrayOfDoubles,
                    vFlatKnots: RangedArrayOfDoubles,
                    poles: RangedArray2D<Vector3Dd>,
                    weights: RangedArray2DOfDoubles | null,
                    cachePoles: RangedArray2D<Vector3Dd>,
                    cacheWeights: RangedArray2DOfDoubles,
                ]),
            );
            return;
        }
        BSplineSurfaceAlgorithms.buildCacheOfCoordinates(
            ...(args as [
                uParameter: number,
                vParameter: number,
                uSpanDomain: number,
                vSpanDomain: number,
                uPeriodic: boolean,
                vPeriodic: boolean,
                uDegree: number,
                vDegree: number,
                uIndex: number,
                vIndex: number,
                uFlatKnots: RangedArrayOfDoubles,
                vFlatKnots: RangedArrayOfDoubles,
                poles: RangedArray2D<Vector3Dd>,
                weights: RangedArray2DOfDoubles | null,
                cacheArray: RangedArray2DOfDoubles,
            ]),
        );
    }

    private static buildCacheOfPolesAndWeights(
        uParameter: number,
        vParameter: number,
        uSpanDomain: number,
        vSpanDomain: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
        uDegree: number,
        vDegree: number,
        uIndex: number,
        vIndex: number,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        cachePoles: RangedArray2D<Vector3Dd>,
        cacheWeights: RangedArray2DOfDoubles | null,
    ): void {
        BSplineSurfaceAlgorithms.buildCacheCoefficients(
            uParameter,
            vParameter,
            uSpanDomain,
            vSpanDomain,
            uPeriodic,
            vPeriodic,
            uDegree,
            vDegree,
            uIndex,
            vIndex,
            uFlatKnots,
            vFlatKnots,
            poles,
            weights,
            (row, column, coefficient, exponent) => {
                BSplineSurfaceAlgorithms.restoreWeightScale(coefficient, 0, exponent);
                cachePoles.setAt(row, column, BSplineSurfaceAlgorithms.createVector(coefficient, 0));
                if (weights !== null) {
                    cacheWeights!.setAt(row, column, coefficient[3]!);
                }
            },
        );
    }

    private static buildCacheOfCoordinates(
        uParameter: number,
        vParameter: number,
        uSpanDomain: number,
        vSpanDomain: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
        uDegree: number,
        vDegree: number,
        uIndex: number,
        vIndex: number,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        cacheArray: RangedArray2DOfDoubles,
    ): void {
        const stride = weights !== null ? 4 : 3;
        const target = cacheArray.getData();
        const targetPosition = Int32Array.of(
            cacheArray.getPosition(cacheArray.getLowerRow(), cacheArray.getLowerCol()),
        );
        BSplineSurfaceAlgorithms.buildCacheCoefficients(
            uParameter,
            vParameter,
            uSpanDomain,
            vSpanDomain,
            uPeriodic,
            vPeriodic,
            uDegree,
            vDegree,
            uIndex,
            vIndex,
            uFlatKnots,
            vFlatKnots,
            poles,
            weights,
            (_row, _column, coefficient, _exponent) => {
                target.set(coefficient.subarray(0, stride), targetPosition[0]!);
                targetPosition[0]! += stride;
            },
        );
    }

    /** Evaluate each direction once, with the other direction stored as coordinates. */
    private static evaluateCache(
        uParameter: number,
        vParameter: number,
        uDegree: number,
        vDegree: number,
        dimension: number,
        data: BSplineSurfaceDataContainer,
    ): void {
        const numberOfUPoles = uDegree + 1;
        const numberOfVPoles = vDegree + 1;
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
            uParameter,
            uDegree,
            uDegree,
            data.getFirstKnots(),
            0,
            dimension * numberOfVPoles,
            data.getPoles(),
            0,
        );
        const numberOfCoordinates = numberOfUPoles * numberOfVPoles * dimension;
        const transposed = new Float64Array(numberOfCoordinates);
        for (let uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
            for (let vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
                transposed.set(
                    data
                        .getPoles()
                        .subarray(
                            (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension,
                            (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension + dimension,
                        ),
                    (vPoleIndex * numberOfUPoles + uPoleIndex) * dimension,
                );
            }
        }
        BSplineCurveAlgorithms.evaluateDerivativesWithBohmAlgorithm(
            vParameter,
            vDegree,
            vDegree,
            data.getSecondKnots(),
            0,
            dimension * numberOfUPoles,
            transposed,
            0,
        );
        for (let uPoleIndex = 0; uPoleIndex < numberOfUPoles; ++uPoleIndex) {
            for (let vPoleIndex = 0; vPoleIndex < numberOfVPoles; ++vPoleIndex) {
                data.getPoles().set(
                    transposed.subarray(
                        (vPoleIndex * numberOfUPoles + uPoleIndex) * dimension,
                        (vPoleIndex * numberOfUPoles + uPoleIndex) * dimension + dimension,
                    ),
                    (uPoleIndex * numberOfVPoles + vPoleIndex) * dimension,
                );
            }
        }
    }

    /** An explicit domain span selects its polynomial even when uParameter lies outside that span. */
    private static locateSpan(
        degree: number,
        knots: RangedArrayOfDoubles,
        multiplicities: RangedArrayOfInts | null,
        periodic: boolean,
        parameter: number,
        index: Int32Array,
        newParameter: Float64Array,
    ): void {
        let isUsable = false;
        if (multiplicities !== null) {
            const firstIndex = periodic
                ? knots.getLower()
                : BSplineKnotAlgorithms.getFirstUKnotIndex(degree, multiplicities);
            const lastIndex = periodic
                ? knots.getUpper()
                : BSplineKnotAlgorithms.getLastUKnotIndex(degree, multiplicities);
            isUsable = index[0]! >= firstIndex && index[0]! < lastIndex;
        } else {
            const firstIndex = knots.getLower() + degree;
            const lastIndex = knots.getUpper() - degree;
            if (!periodic && lastIndex - firstIndex === 1) {
                index[0] = firstIndex;
            }
            isUsable =
                index[0]! >= firstIndex &&
                index[0]! < lastIndex &&
                knots.getValue(index[0]!) < knots.getValue(index[0]! + 1);
        }
        if (isUsable) {
            newParameter[0] = parameter;
            return;
        }
        index[0] = knots.getLower() - 1;
        BSplineKnotAlgorithms.locateParameter(degree, knots, multiplicities, parameter, periodic, index, newParameter);
    }

    /**
     * Fill the local knots and the local poles in the order of the smaller degree first.
     * Rational poles are multiplied by weights scaled by 2^-weightExponent.
     * Returns true when U is the first evaluated direction.
     */
    private static prepareEvaluationOfMode(
        mode: SurfaceValue,
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        firstParameter: Float64Array,
        secondParameter: Float64Array,
        firstDegree: Int32Array,
        secondDegree: Int32Array,
        rational: boolean[],
        evaluationData: BSplineSurfaceDataContainer,
        origin: Vector3Dd | null,
        direction: Vector3Dd | null,
    ): boolean {
        const isUFirst = uDegree <= vDegree;
        firstDegree[0] = isUFirst ? uDegree : vDegree;
        secondDegree[0] = isUFirst ? vDegree : uDegree;

        // Locate the active poles in surface order. Only the evaluation buffers change order.
        const uSpan = Int32Array.of(uIndex);
        const vSpan = Int32Array.of(vIndex);
        BSplineSurfaceAlgorithms.locateSpan(
            uDegree,
            uKnots,
            uMultiplicities,
            uPeriodic,
            uParameter,
            uSpan,
            isUFirst ? firstParameter : secondParameter,
        );
        BSplineSurfaceAlgorithms.locateSpan(
            vDegree,
            vKnots,
            vMultiplicities,
            vPeriodic,
            vParameter,
            vSpan,
            isUFirst ? secondParameter : firstParameter,
        );
        BSplineKnotAlgorithms.buildKnots(
            uDegree,
            uSpan[0]!,
            uPeriodic,
            uKnots,
            uMultiplicities,
            isUFirst ? evaluationData.getFirstKnots() : evaluationData.getSecondKnots(),
            0,
        );
        BSplineKnotAlgorithms.buildKnots(
            vDegree,
            vSpan[0]!,
            vPeriodic,
            vKnots,
            vMultiplicities,
            isUFirst ? evaluationData.getSecondKnots() : evaluationData.getFirstKnots(),
            0,
        );

        const uOffset =
            uMultiplicities === null
                ? uSpan[0]! - uKnots.getLower() - uDegree
                : BSplineKnotAlgorithms.getPoleIndex(uDegree, uSpan[0]!, uPeriodic, uMultiplicities);
        const vOffset =
            vMultiplicities === null
                ? vSpan[0]! - vKnots.getLower() - vDegree
                : BSplineKnotAlgorithms.getPoleIndex(vDegree, vSpan[0]!, vPeriodic, vMultiplicities);
        // A periodic span can straddle the last and first poles.
        const firstRow = uOffset < 0 ? poles.getNumberOfRows() - 1 : uOffset;
        const firstColumn = vOffset < 0 ? poles.getNumberOfColumns() - 1 : vOffset;
        const activePoles = new ActivePoles(poles, firstRow, firstColumn, uDegree, vDegree);

        evaluationData.setWeightExponent(0);
        rational[0] = false;
        if (mode === SurfaceValue.HOMOGENEOUS ? weights !== null : uRational || vRational) {
            const firstWeight = weights!.at(firstRow, firstColumn);
            const weightRange = Float64Array.of(firstWeight, firstWeight);
            activePoles.visitRows((uPoleIndex, vPoleIndex, row, column, count) => {
                for (let offset = 0; offset < count; ++offset) {
                    const weight = weights!.at(row, column + offset);
                    if (weight < weightRange[0]!) {
                        weightRange[0] = weight;
                    }
                    if (weight > weightRange[1]!) {
                        weightRange[1] = weight;
                    }
                }
            });
            const minimumWeight = weightRange[0]!;
            const maximumWeight = weightRange[1]!;
            // Surface weights are positive. Constant weights cancel in the Cartesian result.
            rational[0] = mode === SurfaceValue.HOMOGENEOUS || minimumWeight !== maximumWeight;
            if (rational[0]!) {
                evaluationData.setWeightExponent(
                    BSplineBasisRecurrence.weightScaleExponent(minimumWeight, maximumWeight),
                );
            }
        }

        activePoles.copyTo(mode, rational[0]!, evaluationData, weights, isUFirst, origin, direction);
        return isUFirst;
    }

    private static prepareEvaluation(
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        firstParameter: Float64Array,
        secondParameter: Float64Array,
        firstDegree: Int32Array,
        secondDegree: Int32Array,
        rational: boolean[],
        evaluationData: BSplineSurfaceDataContainer,
    ): boolean {
        return BSplineSurfaceAlgorithms.prepareEvaluationOfMode(
            SurfaceValue.CARTESIAN,
            uParameter,
            vParameter,
            uIndex,
            vIndex,
            uDegree,
            vDegree,
            uRational,
            vRational,
            uPeriodic,
            vPeriodic,
            poles,
            weights,
            uKnots,
            vKnots,
            uMultiplicities,
            vMultiplicities,
            firstParameter,
            secondParameter,
            firstDegree,
            secondDegree,
            rational,
            evaluationData,
            null,
            null,
        );
    }

    private static createVector(coordinates: Float64Array, coordinatesOffset: number): Vector3Dd {
        return new Vector3Dd(
            coordinates[coordinatesOffset]!,
            coordinates[coordinatesOffset + 1]!,
            coordinates[coordinatesOffset + 2]!,
        );
    }

    private static evaluatePrepared(
        uParameter: number,
        vParameter: number,
        uDegree: number,
        vDegree: number,
        dimension: number,
        data: BSplineSurfaceDataContainer,
    ): void {
        BSplineCurveAlgorithms.evaluate(
            uParameter,
            uDegree,
            data.getFirstKnots(),
            0,
            dimension * (vDegree + 1),
            data.getPoles(),
            0,
        );
        BSplineCurveAlgorithms.evaluate(vParameter, vDegree, data.getSecondKnots(), 0, dimension, data.getPoles(), 0);
    }

    /** Restore the input scale of the three numerator coordinates and the denominator. */
    private static restoreWeightScale(values: Float64Array, valuesOffset: number, exponent: number): void {
        if (exponent === 0) {
            return;
        }
        for (let coordinate = 0; coordinate < 4; ++coordinate) {
            values[valuesOffset + coordinate] = JavaMath.scalb(values[valuesOffset + coordinate]!, exponent);
        }
    }

    private static evaluateSurfacePoint(
        mode: SurfaceValue,
        uParameter: number,
        vParameter: number,
        uIndex: number,
        vIndex: number,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        uKnots: RangedArrayOfDoubles,
        vKnots: RangedArrayOfDoubles,
        uMultiplicities: RangedArrayOfInts | null,
        vMultiplicities: RangedArrayOfInts | null,
        uDegree: number,
        vDegree: number,
        uRational: boolean,
        vRational: boolean,
        uPeriodic: boolean,
        vPeriodic: boolean,
        point: Vector3Dd[],
    ): number {
        const isRational: boolean[] = new Array<boolean>(1);
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);

        const data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        BSplineSurfaceAlgorithms.prepareEvaluationOfMode(
            mode,
            uParameter,
            vParameter,
            uIndex,
            vIndex,
            uDegree,
            vDegree,
            uRational,
            vRational,
            uPeriodic,
            vPeriodic,
            poles,
            weights,
            uKnots,
            vKnots,
            uMultiplicities,
            vMultiplicities,
            firstParameter,
            secondParameter,
            firstDegree,
            secondDegree,
            isRational,
            data,
            null,
            null,
        );
        const dimension = isRational[0]! ? 4 : 3;
        BSplineSurfaceAlgorithms.evaluatePrepared(
            firstParameter[0]!,
            secondParameter[0]!,
            firstDegree[0]!,
            secondDegree[0]!,
            dimension,
            data,
        );
        if (mode === SurfaceValue.CARTESIAN) {
            const weight = isRational[0]! ? data.getPoles()[3]! : 1.0;
            point[0] = new Vector3Dd(
                data.getPoles()[0]! / weight,
                data.getPoles()[1]! / weight,
                data.getPoles()[2]! / weight,
            );
            return 1.0;
        }
        BSplineSurfaceAlgorithms.restoreWeightScale(data.getPoles(), 0, data.getWeightExponent());
        point[0] = BSplineSurfaceAlgorithms.createVector(data.getPoles(), 0);
        return isRational[0]! ? data.getPoles()[3]! : 1.0;
    }

    private static buildCacheCoefficients(
        uParameter: number,
        vParameter: number,
        uSpanDomain: number,
        vSpanDomain: number,
        uPeriodic: boolean,
        vPeriodic: boolean,
        uDegree: number,
        vDegree: number,
        uIndex: number,
        vIndex: number,
        uFlatKnots: RangedArrayOfDoubles,
        vFlatKnots: RangedArrayOfDoubles,
        poles: RangedArray2D<Vector3Dd>,
        weights: RangedArray2DOfDoubles | null,
        coefficientStore: CoefficientStore,
    ): void {
        const data = new BSplineSurfaceDataContainer(uDegree, vDegree);
        const firstParameter = new Float64Array(1);
        const secondParameter = new Float64Array(1);
        const firstDegree = new Int32Array(1);
        const secondDegree = new Int32Array(1);
        const isRational: boolean[] = new Array<boolean>(1);

        const isUFirst = BSplineSurfaceAlgorithms.prepareEvaluation(
            uParameter,
            vParameter,
            uIndex,
            vIndex,
            uDegree,
            vDegree,
            weights !== null,
            weights !== null,
            uPeriodic,
            vPeriodic,
            poles,
            weights,
            uFlatKnots,
            vFlatKnots,
            null,
            null,
            firstParameter,
            secondParameter,
            firstDegree,
            secondDegree,
            isRational,
            data,
        );

        const dimension = isRational[0]! ? 4 : 3;
        BSplineSurfaceAlgorithms.evaluateCache(
            firstParameter[0]!,
            secondParameter[0]!,
            firstDegree[0]!,
            secondDegree[0]!,
            dimension,
            data,
        );
        const firstSpan = isUFirst ? uSpanDomain : vSpanDomain;
        const secondSpan = isUFirst ? vSpanDomain : uSpanDomain;
        let secondFactor = 1.0;
        for (let secondOrder = 0; secondOrder <= secondDegree[0]!; ++secondOrder) {
            let firstFactor = 1.0;
            for (let firstOrder = 0; firstOrder <= firstDegree[0]!; ++firstOrder) {
                // Convert derivatives to coefficients in the normalized span parameters.
                const derivative = data.getPoles();
                const derivativeOffset = (firstOrder * (secondDegree[0]! + 1) + secondOrder) * dimension;
                const factor = firstFactor * secondFactor;
                const coefficient = Float64Array.of(
                    factor * derivative[derivativeOffset]!,
                    factor * derivative[derivativeOffset + 1]!,
                    factor * derivative[derivativeOffset + 2]!,
                    isRational[0]!
                        ? factor * derivative[derivativeOffset + 3]!
                        : firstOrder === 0 && secondOrder === 0
                          ? 1
                          : 0,
                );
                coefficientStore(secondOrder, firstOrder, coefficient, data.getWeightExponent());
                firstFactor *= firstSpan / (firstOrder + 1);
            }
            secondFactor *= secondSpan / (secondOrder + 1);
        }
    }

    private static selectSpanEnds(
        side: number,
        first: number,
        last: number,
        firstSpan: Int32Array,
        lastSpan: Int32Array,
        firstKnot: number,
        lastKnot: number,
    ): void {
        if (first !== last) {
            // not a knot
            if (first < firstKnot) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (last > lastKnot) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else if (first >= lastKnot - 1) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else if (last <= firstKnot + 1) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (first > last) {
                firstSpan[0] = last - 1;
                lastSpan[0] = last;
            } else {
                firstSpan[0] = first;
                lastSpan[0] = last;
            }
        } else {
            if (first <= firstKnot) {
                firstSpan[0] = firstKnot;
                lastSpan[0] = firstKnot + 1;
            } else if (last >= lastKnot) {
                firstSpan[0] = lastKnot - 1;
                lastSpan[0] = lastKnot;
            } else {
                // last knot
                if (side === -1) {
                    firstSpan[0] = first - 1;
                    lastSpan[0] = last;
                } else {
                    firstSpan[0] = first;
                    lastSpan[0] = last + 1;
                }
            }
        }
    }
}

export namespace BSplineSurfaceAlgorithms {
    /** Local knot interval and equivalent parameter for one surface direction. */
    export class LocalSpan {
        private parameter: number;
        private first: number;
        private last: number;
        private readonly knot: boolean;
        public constructor(parameter: number, first: number, last: number, knot: boolean) {
            this.parameter = parameter;
            this.first = first;
            this.last = last;
            this.knot = knot;
        }

        public getParameter(): number {
            return this.parameter;
        }

        public setParameter(value: number): void {
            this.parameter = value;
        }

        public getFirst(): number {
            return this.first;
        }

        public setFirst(value: number): void {
            this.first = value;
        }

        public getLast(): number {
            return this.last;
        }

        public setLast(value: number): void {
            this.last = value;
        }

        public isKnot(): boolean {
            return this.knot;
        }
    }
}
