package vsdk.toolkit.mathCore.numericalAnalysis.fixedPointArithmetic;

/**
Fixed point numbers of 32 bits, as 16.16 (16 bits of integer part and 16 of
fraction), as the Doom engine uses them. A fixed point number (`fixed_t` of
the C++ port) is an `int`.
*/
public final class FixedPointDefs
{
    public static final int FRACBITS = 16;
    public static final int FRACUNIT = (1 << FRACBITS);

    private FixedPointDefs()
    {
    }
}
