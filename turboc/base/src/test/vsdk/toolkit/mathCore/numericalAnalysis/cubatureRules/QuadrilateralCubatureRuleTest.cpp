#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/QuadrilateralCubatureRule.h"
#include "vsdk/toolkit/mathCore/numericalAnalysis/cubatureRules/CubatureRuleTestSupport.h"

// The twelve rules requested by RenderPark: the non-product rules of degree
// 1 to 9, then the Gauss product rules of degree 3, 5 and 7
struct RuleRequest {
    CubatureDegree::Value degree;
    CubatureFamily::Value family;
};

static const RuleRequest ALL_REQUESTS[] = {
    {CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_2, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_4, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_6, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_8, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_9, CubatureFamily::NON_PRODUCT},
    {CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT},
    {CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT}
};
// Relative error below which a monomial counts as integrated exactly
static const double EXACT = 1.0e-12;

/**
Degree actually built for each request (degree, family); the product rules keep their own degree
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated) {
    const int expectedDegree[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 5, 7};
    const int expectedNodes[] = {1, 3, 4, 6, 7, 10, 12, 16, 17, 4, 9, 16};
    int d;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_EQ(rule.getDegree(), expectedDegree[d]);
        EXPECT_EQ(rule.getNumberOfNodes(), expectedNodes[d]);
        EXPECT_TRUE(rule.getDescription() != NULL);
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact) {
    int d;
    int degree;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( degree = 0; degree <= rule.getDegree(); degree++ ) {
            // 2. Action
            const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, degree);

            // 3. Assert
            EXPECT_LT(error, EXACT);
        }
    }
}

// The tabulated degree is the largest one: the rules are not exact one degree above
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact) {
    int d;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 2. Action
        const double error = CubatureRuleTestSupport::worstRelativeError(rule, CubatureRuleTestSupport::UNIT_SQUARE, rule.getDegree() + 1);

        // 3. Assert
        EXPECT_GT(error, EXACT);
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne) {
    int d;
    int k;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);
        double sum = 0.0;

        for ( k = 0; k < rule.getNumberOfNodes(); k++ ) {
            // 2. Action
            sum += rule.getWeight(k);

            // 3. Assert
            EXPECT_GE(rule.getU(k), 0.0);
            EXPECT_GE(rule.getV(k), 0.0);
            EXPECT_LE(rule.getU(k), 1.0);
            EXPECT_LE(rule.getV(k), 1.0);
            EXPECT_EQ(rule.getT(k), 0.0);
        }
        EXPECT_NEAR(sum, 1.0, 1.0e-15);
    }
}

/**
Hashes of the nodes and weights of every rule, taken from the static
implementation before the immutable redesign (RenderPark, 2026). C++ port
note: each 64 bit constant of the cpp test as its high and low 32 bits
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_nodesHashed_then_matchPreRedesignTables) {
    const unsigned long expected[12][2] = {
        {0xdd9f5935UL, 0xa257f119UL}, {0xfdc9ce2fUL, 0xdfa2762cUL}, {0xa8cabe26UL, 0xfe85d1e5UL}, {0x6a26f805UL, 0xbc970767UL},
        {0x6a19c81eUL, 0x120d25ccUL}, {0xa4a96b7bUL, 0x0b8955d2UL}, {0x915bc399UL, 0x0283f0b9UL}, {0xf291cbb3UL, 0xa18fcb66UL},
        {0xeba6e0cdUL, 0x1eb16b1fUL}, {0x7bafe6aeUL, 0xd0111c61UL}, {0x10e47efdUL, 0x3f1be33dUL}, {0x2ceb291eUL, 0xe548cb3dUL}
    };
    int d;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        EXPECT_TRUE(CubatureRuleTestSupport::hashOf(rule).matches(expected[d][0], expected[d][1]));
    }
}

// The product Gauss rules are the tensor products of the 1D Gauss-Legendre rules [GAUS1815]
TEST(QuadrilateralCubatureRuleTest, given_productDegrees_when_constructed_then_squaredNumberOfNodes) {
    // 1. Arrange and 2. Action
    const QuadrilateralCubatureRule rule3(CubatureDegree::DEGREE_3, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule5(CubatureDegree::DEGREE_5, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule rule7(CubatureDegree::DEGREE_7, CubatureFamily::GAUSS_PRODUCT);

    // 3. Assert
    EXPECT_EQ(rule3.getNumberOfNodes(), 2 * 2);
    EXPECT_EQ(rule5.getNumberOfNodes(), 3 * 3);
    EXPECT_EQ(rule7.getNumberOfNodes(), 4 * 4);
}

// Gauss product rules exist for odd degrees 3, 5 and 7 only
TEST(QuadrilateralCubatureRuleTest, given_gaussProductOfOtherDegree_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);
    const CubatureDegree::Value degrees[] = {
        CubatureDegree::DEGREE_1, CubatureDegree::DEGREE_2, CubatureDegree::DEGREE_4, CubatureDegree::DEGREE_6,
        CubatureDegree::DEGREE_8, CubatureDegree::DEGREE_9
    };
    int d;

    // 2. Action and 3. Assert
    for ( d = 0; d < 6; d++ ) {
        // (void): gcc 2.7.2 reads the bare construction as a declaration of an array
        EXPECT_THROW((void)QuadrilateralCubatureRule(degrees[d], CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
    }
    (void)degrees;
}

/**
The 8 symmetries of the square (dihedral group D4) about its center
(1/2, 1/2), on the centered coordinates (x, y) = (u - 1/2, v - 1/2)
*/
enum SquareSymmetry {
    IDENTITY,          // (x, y)
    U_REFLECTION,      // (-x, y): u -> 1 - u
    V_REFLECTION,      // (x, -y): v -> 1 - v
    HALF_TURN,         // (-x, -y)
    DIAGONAL,          // (y, x)
    QUARTER_TURN,      // (-y, x)
    THREE_QUARTER_TURN, // (y, -x)
    ANTI_DIAGONAL      // (-y, -x)
};

enum { NUMBER_OF_SQUARE_SYMMETRIES = 8 };

static BOOLEAN
invariantUnderSquareSymmetry(const CubatureRule &rule, SquareSymmetry symmetry) {
    int k;
    for ( k = 0; k < rule.getNumberOfNodes(); k++ ) {
        const double x = rule.getU(k) - 0.5;
        const double y = rule.getV(k) - 0.5;
        const double image[NUMBER_OF_SQUARE_SYMMETRIES][2] = {
            {x, y}, {-x, y}, {x, -y}, {-x, -y}, {y, x}, {-y, x}, {y, -x}, {-y, -x}
        };
        if ( !CubatureRuleTestSupport::hasNode(rule, image[symmetry][0] + 0.5, image[symmetry][1] + 0.5, 0.0,
                                               rule.getWeight(k)) ) {
            return FALSE;
        }
    }
    return TRUE;
}

/**
Symmetry group of each rule, as tabulated: the product rules and the rules of
degree 1, 3 and 7 have the full group D4; degree 2 (3 nodes at 120 degrees)
only the reflection v -> 1 - v; the rules of [WISS1986] (degree 4, 6, 8) only
u -> 1 - u; Radon's rule (degree 5) the group of the rectangle (both
reflections and the half turn); the rule of [MOLL1976] (degree 9) the
rotations only
*/
TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_squareSymmetriesApplied_then_invariantUnderItsSymmetryGroup) {
    const BOOLEAN D4[NUMBER_OF_SQUARE_SYMMETRIES] = {TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE, TRUE};
    const BOOLEAN V_ONLY[NUMBER_OF_SQUARE_SYMMETRIES] = {TRUE, FALSE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE};
    const BOOLEAN U_ONLY[NUMBER_OF_SQUARE_SYMMETRIES] = {TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE};
    const BOOLEAN RECTANGLE[NUMBER_OF_SQUARE_SYMMETRIES] = {TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE};
    const BOOLEAN ROTATIONS[NUMBER_OF_SQUARE_SYMMETRIES] = {TRUE, FALSE, FALSE, TRUE, FALSE, TRUE, TRUE, FALSE};
    const BOOLEAN *expected[12] = {D4, V_ONLY, D4, U_ONLY, RECTANGLE, U_ONLY, D4, U_ONLY, ROTATIONS, D4, D4, D4};
    int d;
    int s;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        for ( s = 0; s < NUMBER_OF_SQUARE_SYMMETRIES; s++ ) {
            // 2. Action
            const BOOLEAN invariant = invariantUnderSquareSymmetry(rule, (SquareSymmetry)s);

            // 3. Assert
            if ( !EXPECT_TRUE(invariant == expected[d][s]) ) {
                printf("%s, symmetry %d\n", rule.getDescription(), s);
            }
        }
    }
}

TEST(QuadrilateralCubatureRuleTest, given_everyDegree_when_constructed_then_weightsPositive) {
    int d;
    int k;
    for ( d = 0; d < 12; d++ ) {
        // 1. Arrange and 2. Action
        const QuadrilateralCubatureRule rule(ALL_REQUESTS[d].degree, ALL_REQUESTS[d].family);

        // 3. Assert
        for ( k = 0; k < rule.getNumberOfNodes(); k++ ) {
            EXPECT_GT(rule.getWeight(k), 0.0);
        }
    }
}

/**
The Gauss product rule of degree 2n - 1 is the tensor product of the n-node
1D Gauss-Legendre rule [GAUS1815] with itself: n^2 nodes (x_i, x_j) with
weights w_i w_j, the 1D rule computed here from the Legendre polynomials
*/
TEST(QuadrilateralCubatureRuleTest, given_gaussProductDegrees_when_constructed_then_tensorProductOfGaussLegendreRule) {
    const CubatureDegree::Value degrees[3] = {CubatureDegree::DEGREE_3, CubatureDegree::DEGREE_5, CubatureDegree::DEGREE_7};
    int r;
    int i;
    int j;
    for ( r = 0; r < 3; r++ ) {
        // 1. Arrange
        const CubatureDegree degree = degrees[r];
        const int n = ((int)degree + 1) / 2;
        double nodes[4];
        double weights[4];
        CubatureRuleTestSupport::gaussLegendre(n, nodes, weights);

        // 2. Action
        const QuadrilateralCubatureRule rule(degree, CubatureFamily::GAUSS_PRODUCT);

        // 3. Assert
        ASSERT_EQ(rule.getNumberOfNodes(), n * n);
        for ( i = 0; i < n; i++ ) {
            for ( j = 0; j < n; j++ ) {
                EXPECT_TRUE(CubatureRuleTestSupport::hasNode(rule, nodes[i], nodes[j], 0.0, weights[i] * weights[j]));
            }
        }
    }
}

// The underlying int of CubatureDegree admits values outside DEGREE_1 .. DEGREE_9: no rule has them
TEST(QuadrilateralCubatureRuleTest, given_degreeOutsideEnumeration_when_constructed_then_fatalError) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(TRUE);
    const int degrees[2] = {0, 10};
    int d;

    // 2. Action and 3. Assert
    for ( d = 0; d < 2; d++ ) {
        EXPECT_THROW(QuadrilateralCubatureRule(CubatureDegree(degrees[d]), CubatureFamily::NON_PRODUCT), VSDKFatalException);
        EXPECT_THROW(QuadrilateralCubatureRule(CubatureDegree(degrees[d]), CubatureFamily::GAUSS_PRODUCT), VSDKFatalException);
    }
    (void)degrees;
}

// When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
TEST(QuadrilateralCubatureRuleTest, given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule) {
    // 1. Arrange
    Logger::setWithSystemExit(FALSE);
    Logger::setWithFatalExceptions(FALSE);
    const QuadrilateralCubatureRule degree1(CubatureDegree::DEGREE_1, CubatureFamily::NON_PRODUCT);

    // 2. Action
    const QuadrilateralCubatureRule product(CubatureDegree::DEGREE_2, CubatureFamily::GAUSS_PRODUCT);
    const QuadrilateralCubatureRule outside(CubatureDegree(10), CubatureFamily::NON_PRODUCT);
    Logger::setWithFatalExceptions(TRUE);

    // 3. Assert
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(product, degree1));
    EXPECT_TRUE(CubatureRuleTestSupport::sameNodes(outside, degree1));
}

VITRAL_TEST_MAIN()
