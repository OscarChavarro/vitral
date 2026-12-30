package vsdk.toolkit.mathCore.statistics;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.PrintStream;
import java.lang.reflect.Method;
import java.net.URL;
import java.net.URLClassLoader;
import java.nio.charset.StandardCharsets;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.ValueSource;

import static org.assertj.core.api.Assertions.assertThat;

/**
The statistics are enabled by the system property `vsdk.polyhedral.stats`, read
only once, when the class is loaded. Each test loads its own copy of the class
with the value of the property it needs, so the copy used by the other tests of
the virtual machine is not affected.
*/
class PolyhedralBoundedSolidStatisticsTest
{
    private static final String PROPERTY = "vsdk.polyhedral.stats";

    /**
    Public operations of one copy of the statistics class.
    */
    private static final class IsolatedStatistics implements AutoCloseable
    {
        private final URLClassLoader loader;
        private final Class<?> statistics;

        private IsolatedStatistics(boolean enabled) throws ReflectiveOperationException
        {
            final URL classes = PolyhedralBoundedSolidStatistics.class.getProtectionDomain()
                .getCodeSource().getLocation();
            final String previous = System.getProperty(PROPERTY);
            loader = new URLClassLoader(
                new URL[] {classes}, ClassLoader.getPlatformClassLoader());
            System.setProperty(PROPERTY, Boolean.toString(enabled));
            try {
                statistics = Class.forName(
                    PolyhedralBoundedSolidStatistics.class.getName(), true, loader);
            }
            finally {
                if ( previous == null ) {
                    System.clearProperty(PROPERTY);
                }
                else {
                    System.setProperty(PROPERTY, previous);
                }
            }
        }

        private Object call(String name, int... arguments) throws ReflectiveOperationException
        {
            final Class<?>[] types = new Class<?>[arguments.length];
            final Object[] values = new Object[arguments.length];
            for ( int i = 0; i < arguments.length; i++ ) {
                types[i] = int.class;
                values[i] = arguments[i];
            }
            final Method method = statistics.getMethod(name, types);
            return method.invoke(null, values);
        }

        private void repeat(int times, String name) throws ReflectiveOperationException
        {
            for ( int i = 0; i < times; i++ ) {
                call(name);
            }
        }

        /// The text of printSummary, with one trimmed line per element
        private String[] summary() throws ReflectiveOperationException
        {
            final ByteArrayOutputStream captured = new ByteArrayOutputStream();
            final PrintStream previous = System.out;
            System.setOut(new PrintStream(captured, true, StandardCharsets.UTF_8));
            try {
                call("printSummary");
            }
            finally {
                System.setOut(previous);
            }
            return captured.toString(StandardCharsets.UTF_8).lines()
                .map(String::trim).toArray(String[]::new);
        }

        @Override
        public void close() throws IOException
        {
            loader.close();
        }
    }

    /// Records a different amount of each kind of event
    private static void recordEverything(IsolatedStatistics statistics)
        throws ReflectiveOperationException
    {
        statistics.repeat(1, "recordLmevCall");
        statistics.repeat(2, "recordLkevCall");
        statistics.repeat(3, "recordLkefCall");
        statistics.repeat(4, "recordLmefCall");
        statistics.repeat(5, "recordLkemrCall");
        statistics.repeat(6, "recordLmekrCall");
        statistics.repeat(7, "recordLringmvCall");
        // 1 union, 2 intersection, 3 subtract; any other one only counts as a call
        for ( int operation : new int[] {1, 2, 2, 3, 3, 3, 99} ) {
            statistics.call("recordSetOpCall", operation);
        }
        statistics.repeat(8, "recordSplitCall");
        statistics.repeat(9, "recordSplitNoNullEdgesCase");
        statistics.call("recordSplitProducedSolids", 10, 0);
        statistics.call("recordSplitProducedSolids", 1, 12);
        statistics.repeat(13, "recordJoinCall");
        statistics.repeat(14, "recordJoinIncompleteCase");
        statistics.repeat(15, "recordHe1EqualsHe2Case");
        statistics.repeat(16, "recordInvalidHalfEdgeInputCase");
        statistics.repeat(17, "recordConsistencyWarningCase");
        statistics.repeat(18, "recordOperationFailureCase");
    }

    @Test
    void given_enabledStatistics_when_recorded_then_summaryHasEveryCounter() throws Exception
    {
        try ( IsolatedStatistics statistics = new IsolatedStatistics(true) ) {
            // Action
            recordEverything(statistics);
            final String[] summary = statistics.summary();

            // Assert
            assertThat(statistics.call("isEnabled")).isEqualTo(true);
            assertThat(summary).containsExactly(
                "PolyhedralBoundedSolid statistics (enabled=true):",
                "Euler ops total: 28",
                "lmev: 1",
                "lkev: 2",
                "lkef: 3",
                "lmef: 4",
                "lkemr: 5",
                "lmekr: 6",
                "lringmv: 7",
                "Boolean setOp calls: 7",
                "union: 1",
                "intersection: 2",
                "subtract: 3",
                "Slicing split calls: 8",
                "no-null-edges fast-path: 9",
                "produced above solids: 11",
                "produced below solids: 12",
                "Join calls: 13",
                "Join incomplete cases: 14",
                "Borderline he1 == he2 cases: 15",
                "Invalid half-edge inputs: 16",
                "Consistency warnings: 17",
                "Operation failure cases: 18");
            assertThat(statistics.call("getSetOpCalls")).isEqualTo(7L);
            assertThat(statistics.call("getJoinIncompleteCases")).isEqualTo(14L);
            assertThat(statistics.call("getHe1EqualsHe2Cases")).isEqualTo(15L);
            assertThat(statistics.call("getInvalidHalfEdgeInputCases")).isEqualTo(16L);
            assertThat(statistics.call("getConsistencyWarningCases")).isEqualTo(17L);
            assertThat(statistics.call("getOperationFailureCases")).isEqualTo(18L);
        }
    }

    @ParameterizedTest
    @ValueSource(booleans = {true, false})
    void given_resetOrDisabledStatistics_when_read_then_everyCounterIsZero(boolean enabled)
        throws Exception
    {
        try ( IsolatedStatistics statistics = new IsolatedStatistics(enabled) ) {
            // 1. Arrange
            recordEverything(statistics);

            // Action
            if ( enabled ) {
                statistics.call("reset");
            }
            final String[] summary = statistics.summary();

            // Assert
            assertThat(statistics.call("isEnabled")).isEqualTo(enabled);
            assertThat(summary).hasSize(23);
            assertThat(summary[0]).endsWith("(enabled=" + enabled + "):");
            assertThat(summary).filteredOn(line -> !line.startsWith("PolyhedralBoundedSolid"))
                .allMatch(line -> line.endsWith(": 0"));
        }
    }
}
