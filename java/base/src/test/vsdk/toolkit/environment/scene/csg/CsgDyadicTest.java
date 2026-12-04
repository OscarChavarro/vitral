package vsdk.toolkit.environment.scene.csg;

import org.junit.jupiter.api.Test;

import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
Port of
`cpp/base/src/test/vsdk/toolkit/environment/scene/csg/CsgDyadicTest.cpp`;
each test method has the name of its cpp test.
*/
class CsgDyadicTest
{
    @Test
    void PreservesExtremeTermsCancellationAndNonRepresentableProducts()
    {
        // 1. Arrange
        CsgDyadic a = new CsgDyadic();
        CsgDyadic b = new CsgDyadic();
        CsgDyadic c = new CsgDyadic();
        CsgDyadic d = new CsgDyadic();
        CsgDyadic product = new CsgDyadic();
        CsgDyadic rounded = new CsgDyadic();
        CsgDyadic sum = new CsgDyadic();
        CsgDyadic recovered = new CsgDyadic();
        CsgDyadic ab = new CsgDyadic();
        CsgDyadic ac = new CsgDyadic();
        CsgDyadic ad = new CsgDyadic();
        CsgDyadic lhs = new CsgDyadic();
        CsgDyadic bc = new CsgDyadic();
        CsgDyadic rhs = new CsgDyadic();

        // Action
        boolean firstConverted = CsgDyadic.fromDouble(0.1,a);
        boolean secondConverted = CsgDyadic.fromDouble(0.1,b);
        boolean productMultiplySucceeded = CsgDyadic.multiply(a,b,product);
        boolean thirdConverted = CsgDyadic.fromDouble(0.01,rounded);
        boolean fourthConverted = CsgDyadic.fromDouble(Double.MAX_VALUE,a);
        boolean fifthConverted = CsgDyadic.fromDouble(Double.MIN_VALUE,b);
        boolean aAddSucceeded = CsgDyadic.add(a,b,sum);
        boolean sumSubtractSucceeded = CsgDyadic.subtract(sum,a,recovered);
        boolean sixthConverted = CsgDyadic.fromDouble(-0.125,c);
        boolean seventhConverted = CsgDyadic.fromDouble(0.75,d);

        // Assert
        expectTrue(firstConverted);
        expectTrue(secondConverted);
        expectTrue(productMultiplySucceeded);
        expectTrue(thirdConverted);
        expectFalse(product.equals(rounded));
        expectTrue(fourthConverted);
        expectTrue(fifthConverted);
        expectTrue(aAddSucceeded);
        expectTrue(sumSubtractSucceeded);
        expectTrue(recovered.equals(b));
        expectTrue(sixthConverted);
        expectTrue(seventhConverted);

        // Action
        boolean bAddSucceeded = CsgDyadic.add(b,c,bc);
        boolean lhsMultiplySucceeded = CsgDyadic.multiply(a,bc,lhs);
        boolean abMultiplySucceeded = CsgDyadic.multiply(a,b,ab);
        boolean acMultiplySucceeded = CsgDyadic.multiply(a,c,ac);
        boolean abAddSucceeded = CsgDyadic.add(ab,ac,rhs);
        boolean adMultiplySucceeded = CsgDyadic.multiply(c,d,ad);
        boolean adSubtractSucceeded = CsgDyadic.subtract(ad,ad,recovered);

        // Assert
        expectTrue(bAddSucceeded);
        expectTrue(lhsMultiplySucceeded);
        expectTrue(abMultiplySucceeded);
        expectTrue(acMultiplySucceeded);
        expectTrue(abAddSucceeded);
        expectTrue(lhs.equals(rhs));
        expectTrue(adMultiplySucceeded);
        expectTrue(adSubtractSucceeded);
        expectEq(0, recovered.getSign());
    }

    @Test
    void IndependentRationalMultiProductFixtures()
    {
        // 1. Arrange
        // The tables of csg_dyadic_reference.inc are read at test time; the loop
        // below is the code of that file.
        final CsgReferenceInclude.DyadicTables tables = CsgReferenceInclude.dyadicTables();
        final double[][] samples = tables.samples;

        // Action
        final boolean[] expected = tables.expected;

        // Assert
        expectEq(300, samples.length);
        expectEq(300, expected.length);

        // Action / Assert
        for (int caseIndex=0;caseIndex<300;++caseIndex) {
            CsgDyadic[] x = CsgDyadic.newArray(8);
            CsgDyadic l1 = new CsgDyadic(), l2 = new CsgDyadic(), r1 = new CsgDyadic(), r2 = new CsgDyadic(), l = new CsgDyadic(), r = new CsgDyadic();
            for(int i=0;i<8;++i) expectTrue(CsgDyadic.fromDouble(samples[caseIndex][i],x[i]));
            expectTrue(CsgDyadic.multiply(x[0],x[1],l1)); expectTrue(CsgDyadic.multiply(x[2],x[3],l2));
            expectTrue(CsgDyadic.multiply(x[4],x[5],r1)); expectTrue(CsgDyadic.multiply(x[6],x[7],r2));
            expectTrue(CsgDyadic.add(l1,l2,l)); expectTrue(CsgDyadic.add(r1,r2,r));
            expectEq(expected[caseIndex],l.equals(r));
            CsgDyadic combinedLeft = new CsgDyadic(), combinedRight = new CsgDyadic(), p00 = new CsgDyadic(), p01 = new CsgDyadic(),
                p10 = new CsgDyadic(), p11 = new CsgDyadic(), t0 = new CsgDyadic(), t1 = new CsgDyadic();
            expectTrue(CsgDyadic.multiply(l,r,combinedLeft));
            expectTrue(CsgDyadic.multiply(l1,r1,p00)); expectTrue(CsgDyadic.multiply(l1,r2,p01));
            expectTrue(CsgDyadic.multiply(l2,r1,p10)); expectTrue(CsgDyadic.multiply(l2,r2,p11));
            expectTrue(CsgDyadic.add(p00,p01,t0)); expectTrue(CsgDyadic.add(p10,p11,t1));
            expectTrue(CsgDyadic.add(t0,t1,combinedRight)); expectTrue(combinedLeft.equals(combinedRight));
        }
    }

    @Test
    void CapacityAndRoundingFailuresAreAtomic()
    {
        // 1. Arrange
        CsgDyadic high = new CsgDyadic();
        CsgDyadic one = new CsgDyadic();
        CsgDyadic sentinel = new CsgDyadic();
        CsgDyadic result = new CsgDyadic();

        // Action
        boolean firstConverted = CsgDyadic.fromDouble(2,high);
        boolean secondConverted = CsgDyadic.fromDouble(1,one);
        boolean thirdConverted = CsgDyadic.fromDouble(17,sentinel);

        // Assert
        expectTrue(firstConverted);
        expectTrue(secondConverted);
        expectTrue(thirdConverted);

        // Action / Assert
        for (int i=0;i<16;++i) expectTrue(CsgDyadic.multiply(high,high,high));

        // Action
        result=sentinel;
        boolean resultAddSucceeded = CsgDyadic.add(high,one,result);
        CsgDyadic dense = new CsgDyadic();
        CsgDyadic square = new CsgDyadic();
        boolean fourthConverted = CsgDyadic.fromDouble(2,high);

        // Assert
        expectFalse(resultAddSucceeded);
        expectTrue(result.equals(sentinel));
        expectTrue(fourthConverted);

        // Action / Assert
        for (int i=0;i<14;++i) expectTrue(CsgDyadic.multiply(high,high,high));

        // Action
        boolean denseAddSucceeded = CsgDyadic.add(high,one,dense);
        boolean denseMultiplySucceeded = CsgDyadic.multiply(dense,dense,square);
        boolean squareMultiplySucceeded = CsgDyadic.multiply(square,square,result);

        // Assert
        expectTrue(denseAddSucceeded);
        expectTrue(denseMultiplySucceeded);
        expectFalse(squareMultiplySucceeded);
        expectTrue(result.equals(sentinel));
    }
}
