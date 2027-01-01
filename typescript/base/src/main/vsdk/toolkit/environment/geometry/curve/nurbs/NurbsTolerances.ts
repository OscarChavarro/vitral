import { Double } from "../../../../../../java/lang/Double.js";
import { Math as JavaMath } from "../../../../../../java/lang/Math.js";

/**
 * Tolerances of the NURBS curves and surfaces: the values that decide when two of their numbers are the same. The algorithms on arrays of
 * knots and poles do not know them: they receive as an argument the tolerance that they need.
 */
export class NurbsTolerances {
    /**
     * The least positive number. A weight has to be greater, and two weights whose difference is not greater are the same. It only avoids
     * a division by zero: it is not a distance.
     */
    public static readonly RESOLUTION: number = Double.MIN_NORMAL;
    /** The precision of the numbers: the difference between 1 and the next one. */
    public static readonly COMPUTATIONAL: number = JavaMath.ulp(1.0);
    /** Two points whose distance is not greater are the same, in the units of the model. */
    public static readonly CONFUSION: number = 1e-7;
    /** Two parameters whose difference is not greater are the same. */
    public static readonly PARAMETRIC_CONFUSION: number = NurbsTolerances.CONFUSION * 0.01;

    /**
     * Tolerance of the parameters that corresponds to one of the points, for a curve whose length is about 100 when its parameter changes
     * by 1.
     */
    public static getParametric(tolerance: number): number {
        return tolerance * 0.01;
    }
}
