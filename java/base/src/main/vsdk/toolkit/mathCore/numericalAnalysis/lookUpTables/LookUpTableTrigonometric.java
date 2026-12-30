package vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables;

import java.util.Arrays;

import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.FINEANGLES;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.SLOPERANGE;

import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.tables.FinesineTable;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.tables.FinetangentTable;
import vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.tables.TantoangleTable;

/**
The trigonometric functions of the binary angles of LookUpTableTrigonometricDefs,
in fixed point, as lookup tables (those of the Doom engine), in the order of appearance:
 finesine[10240]   - Sine lookup; serves as cosine too (finecosine
                     is a PI/2 phase shift into the same data).
 finetangent[4096] - Tangent LUT; works with BAM (12 of 16 bits,
                     effectively, by shifting).
 tantoangle[2049]  - ArcTan LUT, maps tan(angle) to angle fast.
*/
public final class LookUpTableTrigonometric
{
    // to get a global angle from cartesian coordinates, the coordinates are
    // flipped until they are in the first octant of the coordinate system, then
    // the y (<=x) is scaled and divided by x to get a tangent (slope) value
    // which is looked up in the tantoangle[] table.  The +1 size is to handle
    // the case when x==y without additional checking.

    // Effective size is 4096.
    public static final int[] finetangent = FinetangentTable.create();

    // Effective size is 10240.
    public static final int[] finesine = FinesineTable.create();

    // Effective size is 2049;
    // The +1 size is to handle the case when x==y
    //  without additional checking.
    public static final int[] tantoangle = TantoangleTable.create();

    // Re-use data, is just PI/2 phase shift. Java has no pointers into an
    // array: it is a copy of finesine from FINEANGLES / 4 on.
    /// BORROW: place inside the static table `finesine`.
    private static final int[] finecosine = Arrays.copyOfRange(finesine, FINEANGLES / 4, 5 * FINEANGLES / 4);

    private LookUpTableTrigonometric()
    {
    }

    /**
    Utility function,
     called by R_PointToAngle. Both numbers are unsigned.
    */
    public static int slopeDiv(int num, int den)
    {
        int ans;

        if ( Integer.compareUnsigned(den, 512) < 0 ) {
            return SLOPERANGE;
        }
        else {
            ans = Integer.divideUnsigned(num << 3, den >>> 8);

            if ( Integer.compareUnsigned(ans, SLOPERANGE) <= 0 ) {
                return ans;
            }
            else {
                return SLOPERANGE;
            }
        }
    }

    /// BORROW (return): place inside a static table.
    public static int[] getFinecosine()
    {
        return finecosine;
    }

    /**
    The cosine of a fine angle from 0 to FINEANGLES, this one included:
    Strife makes FINEANGLES from a random number of 255, and the original
    program then read past the table of the sines the first number of
    tantoangle, 0.  Reading past the table would give what the linker puts
    there. The angle is unsigned.
    */
    public static int finecosineUpToFineangles(int an)
    {
        return Integer.compareUnsigned(an, FINEANGLES) < 0 ? finecosine[an] : 0;
    }
}
