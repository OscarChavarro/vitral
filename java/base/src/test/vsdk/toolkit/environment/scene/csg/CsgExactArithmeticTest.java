package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgExactArithmeticTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgExactArithmeticTest
{
    @Test
    void ComparesDyadicProductsAndAffineEndpointsExactly()
    {
        // Action
        boolean areFirstProductsEqual = CsgExactArithmetic.equalProducts(0.5,6,3,1);
        boolean areSecondProductsEqual = CsgExactArithmetic.equalProducts(0.1,0.1,0.01,1);
        boolean areThirdProductsEqual =
            CsgExactArithmetic.equalProducts(Double.MIN_VALUE,2,Math.scalb(Double.MIN_VALUE,1),1);
        boolean areFourthProductsEqual = CsgExactArithmetic.equalProducts(Double.MIN_VALUE,0.5,0,1);
        boolean areFifthProductsEqual =
            CsgExactArithmetic.equalProducts(Double.MAX_VALUE,2,2,Double.MAX_VALUE);
        boolean areSixthProductsEqual =
            CsgExactArithmetic.equalProducts(Double.MAX_VALUE,2,Double.MAX_VALUE,1);
        boolean firstAffineEqual = CsgExactArithmetic.equalAffine(2,3,-5,1,1,0);
        boolean secondAffineEqual =
            CsgExactArithmetic.equalAffine(1,Double.MAX_VALUE,1,1,Double.MAX_VALUE,0);
        boolean areSeventhProductsEqual = CsgExactArithmetic.equalProducts(Double.NaN,1,1,1);

        // Assert
        expectTrue(areFirstProductsEqual);
        expectFalse(areSecondProductsEqual);
        expectTrue(areThirdProductsEqual);
        expectFalse(areFourthProductsEqual);
        expectTrue(areFifthProductsEqual);
        expectFalse(areSixthProductsEqual);
        expectTrue(firstAffineEqual);
        expectFalse(secondAffineEqual);
        expectFalse(areSeventhProductsEqual);
    }

    @Test
    void IndependentExactRationalFixtures()
    {
        // Action
        // The statements of csg_exact_reference.inc, read at test time.
        final java.util.List<CsgReferenceInclude.ExactCase> cases = CsgReferenceInclude.exactCases();

        // Assert
        expectEq(1379, cases.size());

        for (CsgReferenceInclude.ExactCase c : cases) {
            // Action / Assert
            if (c.function.equals("equalProducts"))
                expectEq(c.expected, CsgExactArithmetic.equalProducts(c.scalars[0],c.scalars[1],c.scalars[2],c.scalars[3]));
            else if (c.function.equals("equalAffine"))
                expectEq(c.expected, CsgExactArithmetic.equalAffine(c.scalars[0],c.scalars[1],c.scalars[2],c.scalars[3],c.scalars[4],c.scalars[5]));
            else
                expectEq(c.expected, CsgExactArithmetic.equalSumProducts(c.arrays[0],c.arrays[1],c.arrays[2],c.arrays[3],c.count));
        }
    }
}
