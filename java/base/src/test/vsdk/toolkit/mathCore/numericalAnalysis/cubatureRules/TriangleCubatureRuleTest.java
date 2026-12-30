package vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;
import static org.assertj.core.api.Assertions.within;

class TriangleCubatureRuleTest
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
    Degree actually built for each request (degree, family): there is no triangle
    rule of degree 6 (it gives the degree 7 rule) and no product rule over the
    triangle (Gauss product of degree 3, 5, 7 gives the non-product rule of degree
    5, 7, 9)
    */
    @Test
    void given_everyDegree_when_constructed_then_degreeAndNodesAsTabulated()
    {
        final int[] expectedDegree = {1, 2, 3, 4, 5, 7, 7, 8, 9, 5, 7, 9};
        final int[] expectedNodes = {1, 3, 4, 6, 7, 12, 12, 16, 19, 7, 12, 19};
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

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
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            for ( int degree = 0; degree <= rule.getDegree(); degree++ ) {
                // 2. Action
                final double error = CubatureRuleTestSupport.worstRelativeError(rule,
                    CubatureRuleTestSupport.Domain.STANDARD_TRIANGLE, degree);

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
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 2. Action
            final double error = CubatureRuleTestSupport.worstRelativeError(rule,
                CubatureRuleTestSupport.Domain.STANDARD_TRIANGLE, rule.getDegree() + 1);

            // 3. Assert
            assertThat(error).as(rule.getDescription()).isGreaterThan(EXACT);
        }
    }

    @Test
    void given_everyDegree_when_constructed_then_nodesInsideDomainAndWeightsSumToOne()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());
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
                assertThat(rule.getU(k) + rule.getV(k)).as(node).isLessThanOrEqualTo(1.0 + 1.0e-15);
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
            0xb0cdfae86501e039L, 0xa68638a53d2b0940L, 0x7f42ff539eab1046L, 0xf5ac89377327101fL,
            0xdcddb725cd04a490L, 0x53a7163ba7757c31L, 0x53a7163ba7757c31L, 0xe856d673bcca250bL,
            0xa12f7b9da4f4106fL, 0xdcddb725cd04a490L, 0x53a7163ba7757c31L, 0xa12f7b9da4f4106fL
        };
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            // 3. Assert
            assertThat(CubatureRuleTestSupport.hashOf(rule)).as(rule.getDescription()).isEqualTo(expected[d]);
        }
    }

    // The degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight at the centroid
    @Test
    void given_degree3_when_constructed_then_negativeCentroidWeight()
    {
        // 1. Arrange and 2. Action
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_3,
            CubatureFamily.NON_PRODUCT);

        // 3. Assert
        assertThat(rule.getNumberOfNodes()).isEqualTo(4);
        assertThat(rule.getU(0)).isCloseTo(1.0 / 3.0, within(4 * Math.ulp(1.0 / 3.0)));
        assertThat(rule.getV(0)).isCloseTo(1.0 / 3.0, within(4 * Math.ulp(1.0 / 3.0)));
        assertThat(rule.getWeight(0)).isCloseTo(-27.0 / 48.0, within(4 * Math.ulp(27.0 / 48.0)));
    }

    // No product rules over the triangle: only degrees 3, 5 and 7 have a fallback
    @Test
    void given_gaussProductWithoutFallback_when_constructed_then_fatalError()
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
                .isThrownBy(() -> new TriangleCubatureRule(degree, CubatureFamily.GAUSS_PRODUCT));
        }
    }

    /**
    True when the rule is invariant under the permutation of the barycentric
    coordinates (u, v, 1 - u - v) of its nodes: the permuted node, with the
    same weight, is a node of the rule
    */
    private static boolean invariantUnderPermutation(CubatureRule rule, int[] permutation)
    {
        for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
            final double[] barycentric = {rule.getU(k), rule.getV(k), 1.0 - rule.getU(k) - rule.getV(k)};
            if ( !CubatureRuleTestSupport.hasNode(rule, barycentric[permutation[0]], barycentric[permutation[1]], 0.0,
                rule.getWeight(k)) ) {
                return false;
            }
        }
        return true;
    }

    // The two rotations and the three reflections of the triangle, as permutations of the barycentric coordinates
    private static final int[][] ROTATIONS = {{1, 2, 0}, {2, 0, 1}};
    private static final int[][] REFLECTIONS = {{1, 0, 2}, {0, 2, 1}, {2, 1, 0}};

    // Every rule is invariant under the rotations of the triangle (cyclic permutations of the barycentric coordinates)
    @Test
    void given_everyDegree_when_barycentricCoordinatesRotated_then_ruleInvariant()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());

            for ( int[] rotation : ROTATIONS ) {
                // 2. Action
                final boolean invariant = invariantUnderPermutation(rule, rotation);

                // 3. Assert
                assertThat(invariant).as(rule.getDescription()).isTrue();
            }
        }
    }

    /**
    The rules of degree 1, 2, 3, 4, 5, 8 and 9 are fully symmetric: invariant
    under the reflections of the triangle too (orbits of 1, 3 and 6 nodes)
    */
    @Test
    void given_fullySymmetricRules_when_barycentricCoordinatesReflected_then_ruleInvariant()
    {
        final CubatureDegree[] degrees = {
            CubatureDegree.DEGREE_1, CubatureDegree.DEGREE_2, CubatureDegree.DEGREE_3, CubatureDegree.DEGREE_4,
            CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_8, CubatureDegree.DEGREE_9
        };
        for ( CubatureDegree degree : degrees ) {
            // 1. Arrange
            final TriangleCubatureRule rule = new TriangleCubatureRule(degree, CubatureFamily.NON_PRODUCT);

            for ( int[] reflection : REFLECTIONS ) {
                // 2. Action
                final boolean invariant = invariantUnderPermutation(rule, reflection);

                // 3. Assert
                assertThat(invariant).as(rule.getDescription()).isTrue();
            }
        }
    }

    /**
    The degree 7 rule of [GATE1988] has four orbits of 3 nodes under the
    rotations only: no reflection of the triangle leaves it invariant
    */
    @Test
    void given_degree7Rule_when_barycentricCoordinatesReflected_then_ruleNotInvariant()
    {
        // 1. Arrange
        final TriangleCubatureRule rule = new TriangleCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.NON_PRODUCT);

        for ( int[] reflection : REFLECTIONS ) {
            // 2. Action
            final boolean invariant = invariantUnderPermutation(rule, reflection);

            // 3. Assert
            assertThat(invariant).as(rule.getDescription()).isFalse();
        }
    }

    // Only the degree 3 rule of Stroud T2:3-1 [STRO1971] has a negative weight
    @Test
    void given_everyDegreeButThree_when_constructed_then_weightsPositive()
    {
        for ( int d = 0; d < 12; d++ ) {
            // 1. Arrange and 2. Action
            final TriangleCubatureRule rule = new TriangleCubatureRule(ALL_REQUESTS[d].degree(), ALL_REQUESTS[d].family());
            if ( rule.getDegree() == 3 ) {
                continue;
            }

            // 3. Assert
            for ( int k = 0; k < rule.getNumberOfNodes(); k++ ) {
                assertThat(rule.getWeight(k)).as("%s node %d", rule.getDescription(), k).isGreaterThan(0.0);
            }
        }
    }

    // There is no degree 6 rule over the triangle: the degree 7 rule is built
    @Test
    void given_degree6Request_when_constructed_then_sameNodesAsDegree7()
    {
        // 1. Arrange and 2. Action
        final TriangleCubatureRule degree6 = new TriangleCubatureRule(CubatureDegree.DEGREE_6, CubatureFamily.NON_PRODUCT);
        final TriangleCubatureRule degree7 = new TriangleCubatureRule(CubatureDegree.DEGREE_7, CubatureFamily.NON_PRODUCT);

        // 3. Assert
        assertThat(CubatureRuleTestSupport.sameNodes(degree6, degree7)).isTrue();
    }

    // No product rule over the triangle: Gauss product of degree 3, 5, 7 gives the non-product rule of degree 5, 7, 9
    @Test
    void given_gaussProductRequest_when_constructed_then_sameNodesAsNonProductOfDegreePlusTwo()
    {
        final CubatureDegree[] requested = {CubatureDegree.DEGREE_3, CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7};
        final CubatureDegree[] built = {CubatureDegree.DEGREE_5, CubatureDegree.DEGREE_7, CubatureDegree.DEGREE_9};
        for ( int r = 0; r < 3; r++ ) {
            // 1. Arrange and 2. Action
            final TriangleCubatureRule product = new TriangleCubatureRule(requested[r], CubatureFamily.GAUSS_PRODUCT);
            final TriangleCubatureRule nonProduct = new TriangleCubatureRule(built[r], CubatureFamily.NON_PRODUCT);

            // 3. Assert
            assertThat(CubatureRuleTestSupport.sameNodes(product, nonProduct))
                .as("degree %d", requested[r].value()).isTrue();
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
                () -> new TriangleCubatureRule(CubatureRuleTestSupport.degreeOf(degree), CubatureFamily.NON_PRODUCT));
            assertThatExceptionOfType(VSDKFatalException.class).as("degree %d", degree).isThrownBy(
                () -> new TriangleCubatureRule(CubatureRuleTestSupport.degreeOf(degree), CubatureFamily.GAUSS_PRODUCT));
        }
    }

    // When fatal errors neither exit nor throw, an unsupported request builds the degree 1 rule
    @Test
    void given_unsupportedRequest_when_fatalErrorReturns_then_degree1Rule()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final TriangleCubatureRule degree1;
        final TriangleCubatureRule product;
        final TriangleCubatureRule outside;
        try {
            degree1 = new TriangleCubatureRule(CubatureDegree.DEGREE_1, CubatureFamily.NON_PRODUCT);

            // 2. Action
            product = new TriangleCubatureRule(CubatureDegree.DEGREE_2, CubatureFamily.GAUSS_PRODUCT);
            outside = new TriangleCubatureRule(CubatureRuleTestSupport.degreeOf(10), CubatureFamily.NON_PRODUCT);
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }

        // 3. Assert
        assertThat(CubatureRuleTestSupport.sameNodes(product, degree1)).isTrue();
        assertThat(CubatureRuleTestSupport.sameNodes(outside, degree1)).isTrue();
    }
}
