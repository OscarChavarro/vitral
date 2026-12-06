package vsdk.toolkit.gui.visualAnalytics;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
A named value of the visual analytics widgets.
*/
class VisualDoubleVariableTest
{
    @Test
    void given_newVariable_when_created_then_hasNoNameAndIsZero()
    {
        // Action
        VisualDoubleVariable variable = new VisualDoubleVariable();

        // Assert
        assertThat(variable.getName()).isNull();
        assertThat(variable.getDescription()).isNull();
        assertThat(variable.getCurrentValue()).isEqualTo(0.0);
    }

    @Test
    void given_changedVariable_when_readingIt_then_givesTheNewValues()
    {
        // 1. Arrange
        VisualDoubleVariable variable = new VisualDoubleVariable();

        // Action
        variable.setName("Water");
        variable.setDescription("Water consumption");
        variable.setCurrentValue(0.75);

        // Assert
        assertThat(variable.getName()).isEqualTo("Water");
        assertThat(variable.getDescription()).isEqualTo("Water consumption");
        assertThat(variable.getCurrentValue()).isEqualTo(0.75);
    }
}
