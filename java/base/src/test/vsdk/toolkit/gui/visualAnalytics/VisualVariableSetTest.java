package vsdk.toolkit.gui.visualAnalytics;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The container of the variables shown by a visual analytics widget.
*/
class VisualVariableSetTest
{
    @Test
    void given_newSet_when_addingVariables_then_keepsThemInOrder()
    {
        // 1. Arrange
        VisualVariableSet set = new VisualVariableSet();
        VisualDoubleVariable first = new VisualDoubleVariable();
        VisualDoubleVariable second = new VisualDoubleVariable();

        // Action
        boolean wasEmpty = set.getDoubles().isEmpty();
        set.getDoubles().add(first);
        set.getDoubles().add(second);

        // Assert
        assertThat(wasEmpty).isTrue();
        assertThat(set.getDoubles()).hasSize(2);
        assertThat(set.getDoubles().get(0)).isSameAs(first);
        assertThat(set.getDoubles().get(1)).isSameAs(second);
    }
}
