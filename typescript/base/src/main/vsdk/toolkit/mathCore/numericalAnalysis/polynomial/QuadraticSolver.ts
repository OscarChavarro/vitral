import { Math as JavaMath } from "../../../../../java/lang/Math.js";

// Port of cpp `QuadraticSolver`. cpp passes `&coefficients[k]`; the port
// passes the array and the offset of its first coefficient.
export class QuadraticSolver {
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call
    public static solve(coefficientsRef: ArrayLike<number>, rootsRef: number[]): number;
    /// BORROW: `coefficientsRef`, `rootsRef`: valid during the call
    public static solve(coefficientsRef: ArrayLike<number>, offset: number, rootsRef: number[]): number;
    public static solve(
        coefficientsRef: ArrayLike<number>,
        offsetOrRoots: number | number[],
        maybeRoots?: number[],
    ): number {
        let offset: number;
        let roots: number[];
        if (typeof offsetOrRoots === "number") {
            offset = offsetOrRoots;
            roots = maybeRoots as number[];
        } else {
            offset = 0;
            roots = offsetOrRoots;
        }
        const quadraticCoefficient = coefficientsRef[offset]!;
        const linearCoefficient = -coefficientsRef[offset + 1]!;
        const constantCoefficient = coefficientsRef[offset + 2]!;
        if (quadraticCoefficient === 0.0) {
            if (linearCoefficient === 0.0) {
                return 0;
            }
            roots[0] = constantCoefficient / linearCoefficient;
            return 1;
        }
        let discriminant = linearCoefficient * linearCoefficient - 4.0 * quadraticCoefficient * constantCoefficient;
        if (discriminant < 0.0) {
            return 0;
        }
        if (discriminant === 0.0) {
            roots[0] = (0.5 * linearCoefficient) / quadraticCoefficient;
            return 1;
        }
        discriminant = JavaMath.sqrt(discriminant);
        // The root whose numerator would subtract similar numbers is obtained
        // from the product of the roots
        if (linearCoefficient >= 0.0) {
            const numerator = linearCoefficient + discriminant;
            roots[0] = numerator / (2.0 * quadraticCoefficient);
            roots[1] = (2.0 * constantCoefficient) / numerator;
        } else {
            const numerator = linearCoefficient - discriminant;
            roots[0] = (2.0 * constantCoefficient) / numerator;
            roots[1] = numerator / (2.0 * quadraticCoefficient);
        }
        return 2;
    }
}
