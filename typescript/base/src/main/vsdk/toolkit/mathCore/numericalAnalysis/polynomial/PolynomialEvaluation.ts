/** Evaluation of the value of a polynomial with coefficients of any number of dimensions. */
export class PolynomialEvaluation {
    public static multiplyAdd(multiplicand: number, multiplier: number, addend: number): number {
        return multiplicand * multiplier + addend;
    }

    /**
     * Horner evaluation with highest-order coefficient rows first.
     * Each row contains at least dimension elements, and so does the result.
     * The result must not overwrite coefficient rows that are still needed.
     *
     * @param coefficientPosition for each step, the position in coefficients of the first element of its row
     */
    public static evaluatePolynomialValue(
        degree: number,
        dimension: number,
        parameter: number,
        coefficients: Float64Array,
        coefficientPosition: (step: number) => number,
        result: Float64Array,
        resultOffset: number,
    ): void {
        const firstCoefficients = coefficientPosition(0);
        for (let coordinate = 0; coordinate < dimension; ++coordinate) {
            result[resultOffset + coordinate] = coefficients[firstCoefficients + coordinate]!;
        }
        for (let step = 1; step <= degree; ++step) {
            const stepCoefficients = coefficientPosition(step);
            for (let coordinate = 0; coordinate < dimension; ++coordinate) {
                result[resultOffset + coordinate] = PolynomialEvaluation.multiplyAdd(
                    result[resultOffset + coordinate]!,
                    parameter,
                    coefficients[stepCoefficients + coordinate]!,
                );
            }
        }
    }
}
