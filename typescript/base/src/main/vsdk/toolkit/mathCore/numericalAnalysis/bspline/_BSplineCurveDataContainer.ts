import { BSplineCurveAlgorithms } from "./BSplineCurveAlgorithms.js";

/** Auxiliary structure providing buffers for poles and knots used in evaluation of bspline. */
export class _BSplineCurveDataContainer {
    private readonly poles: Float64Array;
    private readonly knots: Float64Array;
    private readonly derivatives: Float64Array;

    /** @param dimension number of dimensions of the points, without the weight */
    public constructor(dimension: number) {
        this.poles = new Float64Array((BSplineCurveAlgorithms.getMaximumDegree() + 1) * (dimension + 1));
        this.knots = new Float64Array(2 * BSplineCurveAlgorithms.getMaximumDegree());
        this.derivatives = new Float64Array(dimension * 4);
    }

    public getDerivatives(): Float64Array {
        return this.derivatives;
    }

    public getPoles(): Float64Array {
        return this.poles;
    }

    public getKnots(): Float64Array {
        return this.knots;
    }
}
