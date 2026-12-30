package vsdk.toolkit.mathCore.numericalAnalysis.cubatureRules;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;
import vsdk.toolkit.common.logging.Logger;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatExceptionOfType;

class CubatureRuleTest
{
    // Documented limit: at most 20 nodes per rule
    private static final int MAXIMUM_NODES = 20;

    @Test
    void given_nodeArrays_when_constructed_then_gettersReturnCopies()
    {
        // 1. Arrange
        final double[] u = {0.25, 0.75};
        final double[] v = {0.5, 0.125};
        final double[] t = {0.0, 1.0};
        final double[] w = {0.375, 0.625};

        // 2. Action
        final CubatureRule rule = new CubatureRule("two nodes", 1, 2, u, v, t, w);
        u[0] = v[0] = t[0] = w[0] = -1.0;

        // 3. Assert
        assertThat(rule.getDescription()).isEqualTo("two nodes");
        assertThat(rule.getDegree()).isEqualTo(1);
        assertThat(rule.getNumberOfNodes()).isEqualTo(2);
        assertThat(rule.getU(0)).isEqualTo(0.25);
        assertThat(rule.getV(0)).isEqualTo(0.5);
        assertThat(rule.getT(0)).isEqualTo(0.0);
        assertThat(rule.getWeight(0)).isEqualTo(0.375);
        assertThat(rule.getU(1)).isEqualTo(0.75);
        assertThat(rule.getV(1)).isEqualTo(0.125);
        assertThat(rule.getT(1)).isEqualTo(1.0);
        assertThat(rule.getWeight(1)).isEqualTo(0.625);
    }

    @Test
    void given_maximumNumberOfNodes_when_constructed_then_allNodesKept()
    {
        // 1. Arrange
        final double[] u = new double[MAXIMUM_NODES];
        final double[] w = new double[MAXIMUM_NODES];
        for ( int k = 0; k < MAXIMUM_NODES; k++ ) {
            u[k] = k;
            w[k] = 1.0 / MAXIMUM_NODES;
        }

        // 2. Action
        final CubatureRule rule = new CubatureRule("full", 0, MAXIMUM_NODES, u, u, u, w);

        // 3. Assert
        assertThat(rule.getNumberOfNodes()).isEqualTo(MAXIMUM_NODES);
        assertThat(rule.getMaximumNumberOfNodes()).isEqualTo(MAXIMUM_NODES);
        assertThat(rule.getU(MAXIMUM_NODES - 1)).isEqualTo(MAXIMUM_NODES - 1.0);
    }

    @Test
    void given_oneNode_when_constructed_then_smallestRuleAccepted()
    {
        // 1. Arrange
        final double[] u = {0.5};
        final double[] v = {0.25};
        final double[] t = {0.125};
        final double[] w = {1.0};

        // 2. Action
        final CubatureRule rule = new CubatureRule("center", 1, 1, u, v, t, w);

        // 3. Assert
        assertThat(rule.getNumberOfNodes()).isEqualTo(1);
        assertThat(rule.getU(0)).isEqualTo(0.5);
        assertThat(rule.getV(0)).isEqualTo(0.25);
        assertThat(rule.getT(0)).isEqualTo(0.125);
        assertThat(rule.getWeight(0)).isEqualTo(1.0);
    }

    // When fatal errors neither exit nor throw, the rule keeps its description
    // and degree but no node
    @Test
    void given_numberOfNodesOutsideRange_when_fatalErrorReturns_then_ruleKeepsNoNodes()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(false);
        final double[] x = new double[MAXIMUM_NODES + 1];
        final int[] numbers = {-1, 0, MAXIMUM_NODES + 1};

        // The finally block restores fatal exceptions even if an assertion fails,
        // as the non-fatal cpp EXPECT checks let the test reach its last line
        try {
            for ( int number : numbers ) {
                // 2. Action
                final CubatureRule rule = new CubatureRule("rejected", 3, number, x, x, x, x);

                // 3. Assert
                assertThat(rule.getNumberOfNodes()).as("number of nodes %d", number).isZero();
                assertThat(rule.getDegree()).as("number of nodes %d", number).isEqualTo(3);
                assertThat(rule.getDescription()).isEqualTo("rejected");
            }
        }
        finally {
            Logger.setWithFatalExceptions(true);
        }
    }

    @Test
    void given_numberOfNodesOutsideRange_when_constructed_then_fatalError()
    {
        // 1. Arrange
        Logger.setWithSystemExit(false);
        Logger.setWithFatalExceptions(true);
        final double[] x = new double[MAXIMUM_NODES + 1];

        // 2. Action and 3. Assert
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new CubatureRule("none", 1, 0, x, x, x, x));
        assertThatExceptionOfType(VSDKFatalException.class)
            .isThrownBy(() -> new CubatureRule("too many", 1, MAXIMUM_NODES + 1, x, x, x, x));
    }
}
