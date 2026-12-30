package vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic;

import static vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic.FixedPointDefs.FRACBITS;

/**
The arithmetic of the fixed point numbers of FixedPointDefs, as the Doom engine does it
*/
public final class FixedPoint
{
    private FixedPoint()
    {
    }

    public static int fixedMul(int a, int b)
    {
        return (int)(((long)a * (long)b) >> FRACBITS);
    }

    /**
    Integer.MIN_VALUE or Integer.MAX_VALUE, with the sign of the quotient, when it does not fit
    */
    public static int fixedDiv(int a, int b)
    {
        if ( (Math.abs(a) >> 14) >= Math.abs(b) ) {
            return (a ^ b) < 0 ? Integer.MIN_VALUE : Integer.MAX_VALUE;
        }
        else {
            long result;

            result = ((long)a << FRACBITS) / b;

            return (int)result;
        }
    }
}
