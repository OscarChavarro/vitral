package matrixexample.config;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.processing.linealAlgebra.StrategySelector;

import static org.assertj.core.api.Assertions.assertThat;

class CommandLineOptionsTest
{
    @Test
    void given_strategySelection_when_parsingOptions_then_itMatchesRequestedStrategy()
    {
        // 1. Arrange
        String[] arguments = {"--strategy", "LU_CPU"};

        // Action
        CommandLineOptions options = CommandLineOptions.parse(arguments);

        // Assert
        assertThat(options.strategy()).isEqualTo(StrategySelector.ComputeStrategy.LU_CPU);
    }
}
