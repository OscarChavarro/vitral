package vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.mathCore.numericalAnalysis.lookUpTables.LookUpTableTrigonometricDefs.FINEANGLES;

class LookUpTableTrigonometricTest
{
    @Test
    void finecosineUpToFineanglesIsTheCosineInTheTable()
    {
        for ( int an = 0; Integer.compareUnsigned(an, FINEANGLES) < 0; an += 37 ) {
            expectEq(LookUpTableTrigonometric.getFinecosine()[an],
                LookUpTableTrigonometric.finecosineUpToFineangles(an), "" + an);
        }
        expectEq(LookUpTableTrigonometric.finesine[FINEANGLES / 4],
            LookUpTableTrigonometric.finecosineUpToFineangles(0));
    }

    @Test
    void finecosineOfFineanglesIsTheZeroOfTheOriginalProgram()
    {
        // The original program read the first number of tantoangle, after the sines.
        expectEq(0, LookUpTableTrigonometric.tantoangle[0]);
        expectEq(0, LookUpTableTrigonometric.finecosineUpToFineangles(FINEANGLES));
    }
}
