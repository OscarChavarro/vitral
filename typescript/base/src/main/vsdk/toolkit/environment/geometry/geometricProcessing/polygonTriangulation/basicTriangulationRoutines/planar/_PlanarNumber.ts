/**
Number of the polynomials of `_PlanarPredicates`, that are written once for its
two implementations: `_IntervalNumber` and `_ExactNumber`.
*/
export interface _PlanarNumber<N> {
    add(other: N): N;
    subtract(other: N): N;
    multiply(other: N): N;

    /** Returns -1, 0 or 1, or null when the number does not determine the sign. */
    findSign(): number | null;
}
