package vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables;

import vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs;

/**
The binary angles (Binary Angle Measurement, BAM): an unsigned number of 32 bits
is a full turn, and its FINEANGLES fine angles index the lookup tables. An
angle (`angle_t` of the C++ port, unsigned) is an `int` whose bits are those
of the unsigned number: compare, divide and shift it as unsigned
(Integer.compareUnsigned, Integer.divideUnsigned, >>>).
*/
public final class LookUpTableTrigonometricDefs
{
    public static final int FINEANGLES = 8192;
    public static final int FINEMASK = (FINEANGLES - 1);

    // 0x100000000 to 0x2000
    public static final int ANGLETOFINESHIFT = 19;

    // Binary Angle Measurement, BAM.

    public static final int ANG45 = 0x20000000;
    public static final int ANG90 = 0x40000000;
    public static final int ANG180 = 0x80000000;
    public static final int ANG270 = 0xc0000000;
    public static final int ANG_MAX = 0xffffffff;

    public static final int ANG1 = (ANG45 / 45);
    public static final int ANG60 = Integer.divideUnsigned(ANG180, 3);

    // Heretic code uses this definition as though it represents one
    // degree, but it is not!  This is actually ~1.40 degrees.

    public static final int ANG1_X = 0x01000000;

    public static final int SLOPERANGE = 2048;
    public static final int SLOPEBITS = 11;
    public static final int DBITS = (FixedPointDefs.FRACBITS - SLOPEBITS);

    private LookUpTableTrigonometricDefs()
    {
    }
}
