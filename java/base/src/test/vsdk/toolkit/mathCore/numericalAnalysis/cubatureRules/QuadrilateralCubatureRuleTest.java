package vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;
import static org.assertj.core.api.Assertions.within;

class QuadrilateralCubatureRuleTest
{
    // The twelve rules requested by RenderPark: the non-product rules of degree
    // 1 to 9, then the Gauss product rules of degree 3, 5 and 7
    private record RuleRequest(CubatureDegree degree, CubatureFamily family)
    {
    }

    private static final RuleRequest[] ALL_REQUESTS = {
        new RuleRequest(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_2, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_3, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_4, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_5, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_6, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_7, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_8, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_9, CubatureFamily.NON_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_5, CubatureFamily.GAUSS_PRODUCT),
        new RuleRequest(CubatureDegree.DEGREE_7, CubatureFamily.GAUSS_PRODUCT)
    };
    // Relative error below which a monomial counts as integrated exactly
    private static final double EXACT = 1.0e-12;

    /**
    Degree actually built for each request (degree, family); the product rules keep their own degree
    */
    @Test
    void given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated()
    {
        final int[] expectedDegree = {1, 2, 3, 4, 5, 6, 7, 8, 9, 3, 5, 7};
        final int[] expectedNodes = {1, 3, 4, 6, 7, 10, 12, 16, 17, 4, 9, 16};
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 3. Assert
            assertThat(rule.getDegree()).as("request %d", d).isEqualTo(expectedDegree[d]);
            assertThat(rule.getNumberOfNodes()).as("request %d", d).isEqualTo(expectedNodes[d]);
            assertThat(rule.getDescription()).isNotNull();
        }
    }

    @Test
    void given_everyDegree_when_monomialsUpToDegreeIntegrated_then_exact()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
                // 2. Action
                final double error = CubatureRuleTestSupport.worstRelativeError(rule,
                    CubatureRuleTestSupport.Domain.UNIT_SQUARE, degree);

                // 3. Assert
                assertThat(error).as("%s, monomials of degree %d", rule.getDescription(), degree)
                    .isLessThan(EXACT);
            }
        }
    }

    // The tabulated degree is the largest one: the rules are not exact one degree above
    @Test
    void given_everyDegree_when_monomialsOfNextDegreeIntegrated_then_notExact()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 2. Action
            final double error = CubatureRuleTestSupport.worstRelativeError(rule,
                CubatureRuleTestSupport.Domain.UNIT_SQUARE, rule.getDegree() + 1);

            // 3. Assert
            assertThat(error).as(rule.getDescription()).isGreaterThan(EXACT);
        }
    }

    @Test
    void given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());
            double sum = 0.0;

            for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                // 2. Action
                sum += rule.getWeight(k);

                // 3. Assert
                final String node = rule.getDescription() + " node " + k;
                assertThat(rule.getU(k)).as(node).isGreaterThanOrEqualTo(0.0);
                assertThat(rule.getV(k)).as(node).isGreaterThanOrEqualTo(0.0);
                assertThat(rule.getU(k)).as(node).isLessThanOrEqualTo(1.0);
                assertThat(rule.getV(k)).as(node).isLessThanOrEqualTo(1.0);
                assertThat(rule.getT(k)).as(node).isEqualTo(0.0);
            }
            assertThat(sum).as(rule.getDescription()).isCloseTo(1.0, within(1.0e-15));
        }
    }

    /**
    Hashes of the nodes and weights of every rule, taken from the static
    implementation before the immutable redesign (RenderPark, 2026)
    */
    @Test
    void given_everyDegree_when_nodesHashed_then_matchPreRedesignTables()
    {
        final long[] expected = {
            0xdd9f5935a257f119L, 0xfdc9ce2fdfa2762cL, 0xa8cabe26fe85d1e5L, 0x6a26f805bc970767L,
            0x6a19c81e120d25ccL, 0xa4a96b7b0b8955d2L, 0x915bc3990283f0b9L, 0xf291cbb3a18fcb66L,
            0xeba6e0cd1eb16b1fL, 0x7bafe6aed0111c61L, 0x10e47efd3f1be33dL, 0x2ceb291ee548cb3dL
        };
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 3. Assert
            assertThat(CubatureRuleTestSupport.hashOf(rule)).as(rule.getDescription()).isEqualTo(expected[d]);
        }
    }

    // The product Gauss rules are the tensor products of the 1D Gauss-Legendre rules [GAUS1815]
    @Test
    void given_productDegrees_when_constructed_then_squaredNumberOfNodes()
    {
        // 1. Arrange and 2. Action
        final QuadrilateralCubatureRule rule3 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_3,
            CubatureFamily.GAUSS_PRODUCT);
        final QuadrilateralCubatureRule rule5 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_5,
            CubatureFamily.GAUSS_PRODUCT);
        final QuadrilateralCubatureRule rule7 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_7,
            CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        assertThat(rule3.getNumberOfNodes()).isEqualTo(2 * 2);
        assertThat(rule5.getNumberOfNodes()).isEqualTo(3 * 3);
        assertThat(rule7.getNumberOfNodes()).isEqualTo(4 * 4);
    }

    // Gauss product rules exist for odd degrees 3, 5 and 7 only
    @Test
    void given_gaussProductOfOtherDegree_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final CubatureDegree[] degrees = {
            CubatureDegree.DEGREE_1, CubatureDegree.DEGREE_2, CubatureDegree.DEGREE_4, CubatureDegree.DEGREE_6,
            CubatureDegree.DEGREE_8, CubatureDegree.DEGREE_9
        };

        // 2. Action and 3. Assert
        for ( CubatureDegree degree : degrees ) {
            assertThatExceptionOfType(VSDKFatalException.class).as("degree %d", degree.value())
                .isThrownBy(() -> new QuadrilateralCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT));
        }
    }

    /**
    The 8 symmetries of the square (dihedral group D4) about its center
    (1/2, 1/2), on the centered coordinates (x, y) = (u - 1/2, v - 1/2)
    */
    private enum SquareSymmetry
    {
        IDENTITY,           // (x, y)
        U_REFLECTION,       // (-x, y): u -> 1 - u
        V_REFLECTION,       // (x, -y): v -> 1 - v
        HALF_TURN,          // (-x, -y)
        DIAGONAL,           // (y, x)
        QUARTER_TURN,       // (-y, x)
        THREE_QUARTER_TURN, // (y, -x)
        ANTI_DIAGONAL       // (-y, -x)
    }

    private static final int NUMBER_OF_SQUARE_SYMMETRIES = 8;

    private static boolean invariantUnderSquareSymmetry(CubatureRule rule, SquareSymmetry symmetry)
    {
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            final double x = rule.getU(k) - 0.5;
            final double y = rule.getV(k) - 0.5;
            final double[][] image = {
                {x, y}, {-x, y}, {x, -y}, {-x, -y}, {y, x}, {-y, x}, {y, -x}, {-y, -x}
            };
            if ( !CubatureRuleTestSupport.hasNode(rule, image[symmetry.ordinal()][0] + 0.5,
                image[symmetry.ordinal()][1] + 0.5, 0.0, rule.getWeight(k)) ) {
                return false;
            }
        }
        return true;
    }

    /**
    Symmetry group of each rule, as tabulated: the product rules and the rules of
    degree 1, 3 and 7 have the full group D4; degree 2 (3 nodes at 120 degrees)
    only the reflection v -> 1 - v; the rules of [WISS1986] (degree 4, 6, 8) only
    u -> 1 - u; Radon's rule (degree 5) the group of the rectangle (both
    reflections and the half turn); the rule of [MOLL1976] (degree 9) the
    rotations only
    */
    @Test
    void given_everyDegree_when_squareSymmetriesApplied_then_invariantUnderItsSymmetryGroup()
    {
        final boolean[] d4 = {true, true, true, true, true, true, true, true};
        final boolean[] vOnly = {true, false, true, false, false, false, false, false};
        final boolean[] uOnly = {true, true, false, false, false, false, false, false};
        final boolean[] rectangle = {true, true, true, true, false, false, false, false};
        final boolean[] rotations = {true, false, false, true, false, true, true, false};
        final boolean[][] expected = {d4, vOnly, d4, uOnly, rectangle, uOnly, d4, uOnly, rotations, d4, d4, d4};
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            for ( int s = 0; s < NUMBER_OF_SQUARE_SYMMETRIES; s++ ) {
                // 2. Action
                final boolean invariant = invariantUnderSquareSymmetry(rule, SquareSymmetry.values()[s]);

                // 3. Assert
                assertThat(invariant).as("%s, symmetry %d", rule.getDescription(), s).isEqualTo(expected[d][s]);
            }
        }
    }

    @Test
    void given_everyDegree_when_constructed_then_weightsPositive()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 3. Assert
            for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                assertThat(rule.getWeight(k)).as("%s node %d", rule.getDescription(), k).isGreaterThan(0.0);
            }
        }
    }

    /**
    The Gauss product rule of degree 2n - 1 is the tensor product of the n-node
    1D Gauss-Legendre rule [GAUS1815] with itself: n^2 nodes (x_i, x_j) with
    weights w_i w_j, the 1D rule computed here from the Legendre polynomials
    */
    @Test
    void given_gaussProductDegrees_when_constructed_then_tensorProductOfGaussLegendreRule()
    {
        final CubatureDegree[] degrees = {CubatureDegree.DEGREE_3, CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7};
        for ( CubatureDegree degree : degrees ) {
            // 1. Arrange
            final int n = (degree.value() + 1) / 2;
            final double[] nodes = new double[4];
            final double[] weights = new double[4];
            CubatureRuleTestSupport.gaussLegendre(n, nodes, weights);

            // 2. Action
            final QuadrilateralCubatureRule rule = new QuadrilateralCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT);

            // 3. Assert
            assertThat(rule.getNumberOfNodes()).isEqualTo(n * n);
            for ( int i = 0; i < n; i++ ) {
                for ( int j = 0; j < n; j++ ) {
                    assertThat(CubatureRuleTestSupport.hasNode(rule, nodes[i], nodes[j], 0.0, weights[i] * weights[j]))
                        .as("%s, node %d,%d", rule.getDescription(), i, j).isTrue();
                }
            }
        }
    }

    /**
    The underlying int of CubatureDegree admits values outside DEGREE_1 .. DEGREE_9: no rule has them.
    Port note: a Java enum cannot hold them; they are null (see CubatureRuleTestSupport.degreeOf)
    */
    @Test
    void given_degreeOutsideEnumeration_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final int[] degrees = {0, 10};

        // 2. Action and 3. Assert
        for ( int degree : degrees ) {
            assertThatExceptionOfType(VSDKFatalException.class).as("degree %d", degree).isThrownBy(
                () -> new QuadrilateralCubatureRule(CubatureRuleTestSupport.degreeOf(degree), CubatureFamily.NON_PRODUCT));
            assertThatExceptionOfType(VSDKFatalException.class).as("degree %d", degree).isThrownBy(
                () -> new QuadrilateralCubatureRule(CubatureRuleTestSupport.degreeOf(degree),
                    CubatureFamily.GAUSS_PRODUCT));
        }
    }

    // When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
    @Test
    void given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final QuadrilateralCubatureRule degree1;
        final QuadrilateralCubatureRule product;
        final QuadrilateralCubatureRule outside;
        try {
            degree1 = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

            // 2. Action
            product = new QuadrilateralCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.GAUSS_PRODUCT);
            outside = new QuadrilateralCubatureRule(CubatureRuleTestSupport.degreeOf(10), CubatureFamily.NON_PRODUCT);
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }

        // 3. Assert
        assertThat(CubatureRuleTestSupport.sameNodes(product, degree1)).isTrue();
        assertThat(CubatureRuleTestSupport.sameNodes(outside, degree1)).isTrue();
    }
}
