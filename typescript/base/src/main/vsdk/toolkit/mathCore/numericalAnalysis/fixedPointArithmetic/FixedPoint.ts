import { FixedPointDefs } from "./FixedPointDefs.js";

/**
The arithmetic of the fixed point numbers of FixedPointDefs.ts, as the Doom engine does it.

C++ computes in `int64_t`: TypeScript gives the same bits. `fixedMul` splits
the second factor into its high and low 16 bits, which keeps every partial
product exact in a `number`; `fixedDiv` divides with `BigInt`, which truncates
toward zero as C++ does, and keeps the low 32 bits as the cast to `fixed_t`
does.
*/
export class FixedPoint {
    private static readonly INT_MIN = -2147483648;
    private static readonly INT_MAX = 2147483647;

    public static fixedMul(a: number, b: number): number {
        // ((int64_t)a * (int64_t)b) >> FRACBITS, kept to 32 bits
        const low = b & 0xffff;
        const high = b >> 16;
        return (Math.imul(a, high) + Math.floor((a * low) / 65536)) | 0;
    }

    /**
    INT_MIN or INT_MAX, with the sign of the quotient, when it does not fit
    */
    public static fixedDiv(a: number, b: number): number {
        if ((Math.abs(a) | 0) >> 14 >= (Math.abs(b) | 0)) {
            return (a ^ b) < 0 ? FixedPoint.INT_MIN : FixedPoint.INT_MAX;
        } else {
            const result = (BigInt(a | 0) << BigInt(FixedPointDefs.FRACBITS)) / BigInt(b | 0);

            return Number(BigInt.asIntN(32, result));
        }
    }
}
