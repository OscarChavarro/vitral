package vsdk.toolkit.gui.visualAnalytics;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.within;

/**
The geometry, selection and colors of a percentage wheel.
*/
class PercentageWheelWidgetTest
{
    private static final double EPSILON = 1.0e-12;

    @Test
    void given_newWheel_when_created_then_hasTheDefaultGeometryAndNoSelection()
    {
        // 1. Arrange
        VisualVariableSet dataset = new VisualVariableSet();

        // Action
        PercentageWheelWidget wheel = new PercentageWheelWidget(dataset);

        // Assert
        assertThat(wheel.getDataset()).isSameAs(dataset);
        assertThat(wheel.getInnerRadius()).isCloseTo(0.2, within(EPSILON));
        assertThat(wheel.getBorderWidth()).isCloseTo(0.07, within(EPSILON));
        assertThat(wheel.getOuterRadius()).isCloseTo(0.93, within(EPSILON));
        assertThat(wheel.getAproximationSteps()).isEqualTo(160.0);
        assertThat(wheel.getScale()).isEqualTo(1.0);
        assertThat(wheel.getPosition().x()).isEqualTo(0.0);
        assertThat(wheel.getPosition().y()).isEqualTo(0.0);
        assertThat(wheel.getPosition().z()).isEqualTo(0.0);
        assertThat(wheel.getSelectedSector()).isEqualTo(-1);
        assertThat(wheel.getHighligtedSector()).isEqualTo(-1);
        assertThat(wheel.getDefaultTitle()).isEqualTo("Select Issue");
        assertThat(wheel.getSectorForegroundColor().getR()).isEqualTo(1.0);
        assertThat(wheel.getSectorForegroundColor().getG()).isEqualTo(1.0);
        assertThat(wheel.getSectorForegroundColor().getB()).isEqualTo(0.0);
        assertThat(wheel.getWheelBackgroundColor().getR()).isCloseTo(43.0 / 256.0, within(EPSILON));
    }

    @Test
    void given_changedWheel_when_readingIt_then_givesTheNewValues()
    {
        // 1. Arrange
        PercentageWheelWidget wheel = new PercentageWheelWidget(new VisualVariableSet());
        VisualVariableSet other = new VisualVariableSet();
        ColorRgb[] colors = new ColorRgb[9];
        int i;
        for ( i = 0; i < colors.length; i++ ) {
            colors[i] = new ColorRgb(i / 10.0, 0, 0);
        }

        // Action
        wheel.setDataset(other);
        wheel.setInnerRadius(0.1);
        wheel.setOuterRadius(0.8);
        wheel.setBorderWidth(0.05);
        wheel.setAproximationSteps(80);
        wheel.setPosition(new Vector3Dd(1, 2, 3));
        wheel.setScale(2.0);
        wheel.setSelectedSector(3);
        wheel.setHighligtedSector(4);
        wheel.setDefaultTitle("Issues");
        wheel.setBorderBackgroundColor(colors[0]);
        wheel.setBorderSelectedColor(colors[1]);
        wheel.setBorderHighlightedColor(colors[2]);
        wheel.setSectorForegroundColor(colors[3]);
        wheel.setSectorLineColor(colors[4]);
        wheel.setWheelBackgroundColor(colors[5]);
        wheel.setTrackLineColor(colors[6]);
        wheel.setSelectedSectorColor(colors[7]);
        wheel.setHighlightedSectorColor(colors[8]);

        // Assert
        assertThat(wheel.getDataset()).isSameAs(other);
        assertThat(wheel.getInnerRadius()).isEqualTo(0.1);
        assertThat(wheel.getOuterRadius()).isEqualTo(0.8);
        assertThat(wheel.getBorderWidth()).isEqualTo(0.05);
        assertThat(wheel.getAproximationSteps()).isEqualTo(80.0);
        assertThat(wheel.getPosition().z()).isEqualTo(3.0);
        assertThat(wheel.getScale()).isEqualTo(2.0);
        assertThat(wheel.getSelectedSector()).isEqualTo(3);
        assertThat(wheel.getHighligtedSector()).isEqualTo(4);
        assertThat(wheel.getDefaultTitle()).isEqualTo("Issues");
        assertThat(wheel.getBorderBackgroundColor()).isSameAs(colors[0]);
        assertThat(wheel.getBorderSelectedColor()).isSameAs(colors[1]);
        assertThat(wheel.getBorderHighlightedColor()).isSameAs(colors[2]);
        assertThat(wheel.getSectorForegroundColor()).isSameAs(colors[3]);
        assertThat(wheel.getSectorLineColor()).isSameAs(colors[4]);
        assertThat(wheel.getWheelBackgroundColor()).isSameAs(colors[5]);
        assertThat(wheel.getTrackLineColor()).isSameAs(colors[6]);
        assertThat(wheel.getSelectedSectorColor()).isSameAs(colors[7]);
        assertThat(wheel.getHighlightedSectorColor()).isSameAs(colors[8]);
    }
}
