#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include "vsdk/toolkit/mathCore/numericalAnalysis/lookUpTables/LookUpTableTrigonometric.h"


TEST(LookUpTableTrigonometricTest, finecosineUpToFineanglesIsTheCosineInTheTable)
{
    for (unsigned long an = 0; an < LookUpTableTrigonometricDefs::FINEANGLES; an += 37)
    {
        if (!EXPECT_EQ(LookUpTableTrigonometric::getFinecosine()[an],
                       LookUpTableTrigonometric::finecosineUpToFineangles(an)))
        {
            printf("%lu\n", an);
        }
    }
    EXPECT_EQ(LookUpTableTrigonometric::finesine[LookUpTableTrigonometricDefs::FINEANGLES / 4],
              LookUpTableTrigonometric::finecosineUpToFineangles(0));
}

TEST(LookUpTableTrigonometricTest, finecosineOfFineanglesIsTheZeroOfTheOriginalProgram)
{
    // The original program read the first number of tantoangle, after the sines.
    EXPECT_EQ(0, LookUpTableTrigonometric::tantoangle[0]);
    EXPECT_EQ(0, LookUpTableTrigonometric::finecosineUpToFineangles(LookUpTableTrigonometricDefs::FINEANGLES));
}

VITRAL_TEST_MAIN()
