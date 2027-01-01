import { Math as JavaMath } from "../../../../java/lang/Math.js";

/** Moves the parameters of a periodic curve or surface into its period. */
export class PeriodicParameter {
    /** A parameter that is not less, in absolute value, stands for infinity: the operations with it could overflow. */
    private static readonly LEAST_INFINITE_PARAMETER: number = 1e100;

    /**
     * Return a value in the range <firstParameter, lastParameter> by
     * adding or removing the period <lastParameter - firstParameter> to
     * <U>.
     * ATTENTION!!!
     *   It is expected but not checked that (lastParameter > firstParameter)
     */
    public static getInPeriod(parameter: number, firstParameter: number, lastParameter: number): number {
        if (
            PeriodicParameter.isInfinite(parameter) ||
            PeriodicParameter.isInfinite(firstParameter) ||
            PeriodicParameter.isInfinite(lastParameter)
        ) {
            // In order to avoid FLT_Overflow exception
            return parameter;
        }

        const period = lastParameter - firstParameter;

        if (period < JavaMath.ulp(lastParameter)) {
            return parameter;
        }

        let numberOfPeriods = Math.ceil((firstParameter - parameter) / period);
        // A positive quotient can underflow to zero, but its ceiling is at least one.
        if (parameter < firstParameter && numberOfPeriods < 1.0) {
            numberOfPeriods = 1.0;
        }
        return Math.max(firstParameter, parameter + period * numberOfPeriods);
    }

    private static isInfinite(parameter: number): boolean {
        return Math.abs(parameter) >= PeriodicParameter.LEAST_INFINITE_PARAMETER;
    }
}
