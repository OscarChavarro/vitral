import { FixedPointDefs } from "../fixedPointArithmetic/FixedPointDefs.js";

/**
Port of the C++ `LookUpTableTrigonometricDefs.h`.

The binary angles (Binary Angle Measurement, BAM): an unsigned number of 32 bits
is a full turn, and its FINEANGLES fine angles index the lookup tables. C++
has the same class and `typedef unsigned int angle_t`; in TypeScript an `angle_t` is a `number`
that holds an unsigned 32 bit integer (kept so with `>>> 0`).
*/
export class LookUpTableTrigonometricDefs {
    public static readonly FINEANGLES = 8192;
    public static readonly FINEMASK = LookUpTableTrigonometricDefs.FINEANGLES - 1;

    // 0x100000000 to 0x2000
    public static readonly ANGLETOFINESHIFT = 19;

    // Binary Angle Measurement, BAM.

    public static readonly ANG45 = 0x20000000;
    public static readonly ANG90 = 0x40000000;
    public static readonly ANG180 = 0x80000000;
    public static readonly ANG270 = 0xc0000000;
    public static readonly ANG_MAX = 0xffffffff;

    public static readonly ANG1 = Math.trunc(LookUpTableTrigonometricDefs.ANG45 / 45);
    public static readonly ANG60 = Math.trunc(LookUpTableTrigonometricDefs.ANG180 / 3);

    // Heretic code uses this definition as though it represents one
    // degree, but it is not!  This is actually ~1.40 degrees.

    public static readonly ANG1_X = 0x01000000;

    public static readonly SLOPERANGE = 2048;
    public static readonly SLOPEBITS = 11;
    public static readonly DBITS = FixedPointDefs.FRACBITS - LookUpTableTrigonometricDefs.SLOPEBITS;
}
