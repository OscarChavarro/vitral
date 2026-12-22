package vsdk.toolkit.gui.widget.variable;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;

/**
The variables of a dialog, with their types and their ranges of valid values.
*/
class WidgetVariableTest
{
    @Test
    void given_variablesOfEachType_when_created_then_haveTheirTypesAndDefaultRanges()
    {
        // 1. Arrange
        WidgetVariable[] variables = {new WidgetBooleanVariable(),
            new WidgetIntegerVariable(), new WidgetDoubleVariable(),
            new WidgetStringVariable(), new WidgetColorRgbVariable(),
            new WidgetVector3DVariable()};
        String[] types = {"Boolean", "Integer", "Double", "String", "ColorRgb",
                          "Vector3Dd"};
        String[] ranges = {"false, true", "(-INF, INF)", "(-INF, INF)", "",
            "<[0.0, 1.0], [0.0, 1.0], [0.0, 1.0]>",
            "<(-INF, INF), (-INF, INF), (-INF, INF)>"};

        for ( int i = 0; i < variables.length; i++ ) {
            // Action / Assert
            assertThat(variables[i].getType()).isEqualTo(types[i]);
            assertThat(variables[i].getValidRange()).as(types[i]).isEqualTo(ranges[i]);
            assertThat(variables[i].getName()).isEmpty();
            assertThat(variables[i].getInitialvalue()).isEmpty();
        }
    }

    @Test
    void given_variablesOfEachType_when_settingTheirRanges_then_keepThemButTheBoolean()
    {
        // 1. Arrange
        WidgetVariable[] variables = {new WidgetIntegerVariable(),
            new WidgetDoubleVariable(), new WidgetStringVariable(),
            new WidgetColorRgbVariable(), new WidgetVector3DVariable()};
        WidgetVariable flag = new WidgetBooleanVariable();

        for ( WidgetVariable variable : variables ) {
            // Action
            variable.setValidRange("[0, 10]");

            // Assert
            assertThat(variable.getValidRange()).as(variable.getType())
                .isEqualTo("[0, 10]");
        }
        // The range of a boolean is fixed
        assertThatThrownBy(() -> flag.setValidRange("[0, 1]"))
            .isInstanceOf(UnsupportedOperationException.class);
    }

    @Test
    void given_variable_when_printingIt_then_givesItsTypeNameValueAndRange()
    {
        // 1. Arrange
        WidgetVariable radius = new WidgetDoubleVariable();
        radius.setName("sphere.radius");
        radius.setInitialvalue("5.0");
        radius.setValidRange("[0, INF)");

        // Action
        String text = radius.toString();

        // Assert
        assertThat(text).isEqualTo("VARIABLE:\n" +
            "     TYPE: Double\n" +
            "     NAME: sphere.radius\n" +
            "     INITIAL_VALUE: 5.0\n" +
            "     VALID_RANGE: [0, INF)\n");
    }

    @Test
    void given_booleanVariable_when_settingItsImages_then_keepsOneByState()
    {
        // 1. Arrange
        WidgetBooleanVariable flag = new WidgetBooleanVariable();
        vsdk.toolkit.media.image.RGBImageUncompressed on = new vsdk.toolkit.media.image.RGBImageUncompressed();
        vsdk.toolkit.media.image.RGBImageUncompressed off = new vsdk.toolkit.media.image.RGBImageUncompressed();

        // Action
        flag.setImageForTrueState(on);
        flag.setImageForFalseState(off);

        // Assert
        assertThat(flag.getImageForTrueState()).isSameAs(on);
        assertThat(flag.getImageForFalseState()).isSameAs(off);
    }
}
