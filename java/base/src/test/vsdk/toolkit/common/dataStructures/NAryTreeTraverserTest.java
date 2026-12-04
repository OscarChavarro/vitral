package vsdk.toolkit.common.dataStructures;

import java.io.Serial;

import org.junit.jupiter.params.ParameterizedTest;
import org.junit.jupiter.params.provider.CsvSource;

import static org.assertj.core.api.Assertions.assertThat;

class NAryTreeTraverserTest
{
    private static final class ReportTraverser extends NAryTreeTraverser
    {
        @Serial private static final long serialVersionUID = 20261204L;

        private String report;

        @Override
        public void start()
        {
            report = "";
        }

        @Override
        public void end()
        {
        }

        @Override
        public void visit(Object inElement, int inLevel)
        {
            report += formatHeader(inLevel) + inElement;
        }
    }

    /**
    Tree levels are counted from 1, the root, which has no indentation.
    */
    @ParameterizedTest
    @CsvSource({
        "1, 'x'",
        "2, '  - x'",
        "3, '      . x'",
        "4, '        x'",
        "6, '            x'"
    })
    void given_level_when_formatHeader_then_indentationGrowsWithIt(int level, String expected)
    {
        // 1. Arrange
        final ReportTraverser traverser = new ReportTraverser();
        traverser.start();

        // Action
        traverser.visit("x", level);
        traverser.end();

        // Assert
        assertThat(traverser.report).isEqualTo(expected);
    }
}
