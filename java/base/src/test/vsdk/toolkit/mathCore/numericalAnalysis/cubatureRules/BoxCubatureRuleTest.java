package vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;
import static org.assertj.core.api.Assertions.within;

class BoxCubatureRuleTest
{
    // Relative error below which a monomial counts as integrated exactly
    private static final double EXACT = 1.0e-12;

    @Test
    void given_supportedDegrees_when_constructed_then_degreeAndNodesAsTabulated()
    {
        // 1. Arrange and 2. Action
        final BoxCubatureRule cornersAndCenter = new BoxCubatureRule(CubatureDegree.DEGREE_1,
            CubatureFamily.NON_PRODUCT);
        final BoxCubatureRule product = new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        assertThat(cornersAndCenter.getDegree()).isEqualTo(1);
        assertThat(cornersAndCenter.getNumberOfNodes()).isEqualTo(9);
        assertThat(product.getDegree()).isEqualTo(3);
        assertThat(product.getNumberOfNodes()).isEqualTo(8);
    }

    @Test
    void given_supportedDegrees_when_monomialsIntegrated_then_exactUpToDegreeOnly()
    {
        final BoxCubatureRule[] rules = {
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT)
        };
        for ( BoxCubatureRule rule : rules ) {
            // 1. Arrange

            // 2. Action and 3. Assert
            for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
                assertThat(CubatureRuleTestSupport.worstRelativeError(rule, CubatureRuleTestSupport.Domain.UNIT_BOX,
                    degree)).as("%s, monomials of degree %d", rule.getDescription(), degree).isLessThan(EXACT);
            }
            assertThat(CubatureRuleTestSupport.worstRelativeError(rule, CubatureRuleTestSupport.Domain.UNIT_BOX,
                rule.getDegree() + 1)).as(rule.getDescription()).isGreaterThan(EXACT);
        }
    }

    @Test
    void given_supportedDegrees_when_constructed_then_nodesInsideUnitBoxAndWeightsSumToOne()
    {
        final BoxCubatureRule[] rules = {
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT)
        };
        for ( BoxCubatureRule rule : rules ) {
            // 1. Arrange
            double sum = 0.0;

            for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                // 2. Action
                sum += rule.getWeight(k);

                // 3. Assert
                assertThat(rule.getU(k)).isGreaterThanOrEqualTo(0.0);
                assertThat(rule.getV(k)).isGreaterThanOrEqualTo(0.0);
                assertThat(rule.getT(k)).isGreaterThanOrEqualTo(0.0);
                assertThat(rule.getU(k)).isLessThanOrEqualTo(1.0);
                assertThat(rule.getV(k)).isLessThanOrEqualTo(1.0);
                assertThat(rule.getT(k)).isLessThanOrEqualTo(1.0);
                assertThat(rule.getWeight(k)).isGreaterThan(0.0);
            }
            assertThat(sum).as(rule.getDescription()).isCloseTo(1.0, within(1.0e-15));
        }
    }

    // Hash of the degree 1 rule from the static implementation before its immutable redesign (RenderPark, 2026)
    @Test
    void given_degree1_when_nodesHashed_then_matchPreRedesignTable()
    {
        // 1. Arrange and 2. Action
        final BoxCubatureRule rule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        assertThat(CubatureRuleTestSupport.hashOf(rule)).isEqualTo(0xffc4693e9589ebc4L);
    }

    @Test
    void given_unsupportedDegree_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new BoxCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.NON_PRODUCT));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.NON_PRODUCT));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new BoxCubatureRule(CubatureDegree.DEGREE_9, CubatureFamily.NON_PRODUCT));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.GAUSS_PRODUCT));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new BoxCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.GAUSS_PRODUCT));
    }

    /**
    Every (degree, family) pair: only (1, NON_PRODUCT) and (3, GAUSS_PRODUCT)
    build a rule, any other pair is a fatal error. Port note: the degrees 0
    and 10, outside the enumeration, are null (see CubatureRuleTestSupport.degreeOf)
    */
    @Test
    void given_everyDegreeAndFamily_when_constructed_then_onlyTwoRulesExist()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final CubatureFamily[] families = {CubatureFamily.NON_PRODUCT, CubatureFamily.GAUSS_PRODUCT};

        for ( CubatureFamily family : families ) {
            for ( int degree = 0; degree <= 10; degree++ ) {
                final boolean supported = (family == CubatureFamily.NON_PRODUCT && degree == 1) ||
                    (family == CubatureFamily.GAUSS_PRODUCT && degree == 3);
                final CubatureDegree requested = CubatureRuleTestSupport.degreeOf(degree);

                // 2. Action and 3. Assert
                if ( supported ) {
                    final BoxCubatureRule rule = new BoxCubatureRule(requested, family);
                    assertThat(rule.getDegree()).isEqualTo(degree);
                }
                else {
                    assertThatExceptionOfType(VSDKFatalException.class)
                        .as("degree %d family %d", degree, family.ordinal())
                        .isThrownBy(() -> new BoxCubatureRule(requested, family));
                }
            }
        }
    }

    /**
    Both rules are invariant under the 48 symmetries of the cube about its
    center: the 6 permutations of the axes combined with the 8 reflections
    */
    @Test
    void given_supportedDegrees_when_cubeSymmetriesApplied_then_ruleInvariant()
    {
        final BoxCubatureRule[] rules = {
            new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT),
            new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT)
        };
        final int[][] permutations = {{0, 1, 2}, {1, 2, 0}, {2, 0, 1}, {1, 0, 2}, {0, 2, 1}, {2, 1, 0}};
        for ( BoxCubatureRule rule : rules ) {
            for ( int[] permutation : permutations ) {
                for ( int reflection = 0; reflection < 8; reflection++ ) {
                    // 1. Arrange
                    boolean invariant = true;

                    // 2. Action
                    for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                        final double[] centered = {rule.getU(k) - 0.5, rule.getV(k) - 0.5, rule.getT(k) - 0.5};
                        final double[] image = new double[3];
                        for ( int axis = 0; axis < 3; axis++ ) {
                            final double sign = ((reflection >> axis) & 1) != 0 ? -1.0 : 1.0;
                            image[axis] = sign * centered[permutation[axis]] + 0.5;
                        }
                        invariant = invariant &&
                            CubatureRuleTestSupport.hasNode(rule, image[0], image[1], image[2], rule.getWeight(k));
                    }

                    // 3. Assert
                    assertThat(invariant).as("%s, reflection %d", rule.getDescription(), reflection).isTrue();
                }
            }
        }
    }

    // [BEKA1996]: the 8 corners of the box and its center, weight 1/9 each
    @Test
    void given_degree1_when_constructed_then_cornersAndCenterOfUnitBox()
    {
        // 1. Arrange and 2. Action
        final BoxCubatureRule rule = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        assertThat(rule.getNumberOfNodes()).isEqualTo(9);
        for ( int corner = 0; corner < 8; corner++ ) {
            assertThat(CubatureRuleTestSupport.hasNode(rule, corner & 1, (corner >> 1) & 1, (corner >> 2) & 1,
                1.0 / 9.0)).as("corner %d", corner).isTrue();
        }
        assertThat(CubatureRuleTestSupport.hasNode(rule, 0.5, 0.5, 0.5, 1.0 / 9.0)).isTrue();
    }

    // The degree 3 rule is the cube of the 2-node 1D Gauss-Legendre rule [GAUS1815]
    @Test
    void given_degree3Product_when_constructed_then_tensorProductOfGaussLegendreRule()
    {
        // 1. Arrange
        final double[] nodes = new double[2];
        final double[] weights = new double[2];
        CubatureRuleTestSupport.gaussLegendre(2, nodes, weights);

        // 2. Action
        final BoxCubatureRule rule = new BoxCubatureRule(CubatureDegree.DEGREE_3, CubatureFamily.GAUSS_PRODUCT);

        // 3. Assert
        assertThat(rule.getNumberOfNodes()).isEqualTo(8);
        for ( int i = 0; i < 2; i++ ) {
            for ( int j = 0; j < 2; j++ ) {
                for ( int k = 0; k < 2; k++ ) {
                    assertThat(CubatureRuleTestSupport.hasNode(rule, nodes[i], nodes[j], nodes[k],
                        weights[i] * weights[j] * weights[k])).as("node %d,%d,%d", i, j, k).isTrue();
                }
            }
        }
    }

    // When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
    @Test
    void given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final BoxCubatureRule degree1;
        final BoxCubatureRule unsupported;
        try {
            degree1 = new BoxCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

            // 2. Action
            unsupported = new BoxCubatureRule(CubatureDegree.DEGREE_5, CubatureFamily.GAUSS_PRODUCT);
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }

        // 3. Assert
        assertThat(CubatureRuleTestSupport.sameNodes(unsupported, degree1)).isTrue();
    }
}
