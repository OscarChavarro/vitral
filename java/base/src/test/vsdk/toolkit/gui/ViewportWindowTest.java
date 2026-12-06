package vsdk.toolkit.gui;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
A viewport window: a rectangle of a canvas given in fractions of it, with a
border, a selected mark and an active mark.
*/
class ViewportWindowTest
{
    @Test
    void given_newWindow_when_created_then_coversTheCanvasSelectedAndActive()
    {
        // Action
        ViewportWindow window = new ViewportWindow();

        // Assert
        assertThat(window.getViewportStartXPercent()).isEqualTo(0.0);
        assertThat(window.getViewportStartYPercent()).isEqualTo(0.0);
        assertThat(window.getViewportSizeXPercent()).isEqualTo(1.0);
        assertThat(window.getViewportSizeYPercent()).isEqualTo(1.0);
        assertThat(window.getBorder()).isEqualTo(2);
        assertThat(window.getSelected()).isTrue();
        assertThat(window.isActive()).isTrue();
    }

    @Test
    void given_changedWindow_when_readingIt_then_givesTheNewValues()
    {
        // 1. Arrange
        ViewportWindow window = new ViewportWindow();

        // Action
        window.setViewportStartXPercent(0.25);
        window.setViewportStartYPercent(0.5);
        window.setViewportSizeXPercent(0.5);
        window.setViewportSizeYPercent(0.25);
        window.setBorder(0);
        window.setSelected(false);
        window.setActive(false);

        // Assert
        assertThat(window.getViewportStartXPercent()).isEqualTo(0.25);
        assertThat(window.getViewportStartYPercent()).isEqualTo(0.5);
        assertThat(window.getViewportSizeXPercent()).isEqualTo(0.5);
        assertThat(window.getViewportSizeYPercent()).isEqualTo(0.25);
        assertThat(window.getBorder()).isEqualTo(0);
        assertThat(window.getSelected()).isFalse();
        assertThat(window.isActive()).isFalse();
    }

    @Test
    void given_window_when_testingPoints_then_itsBordersAreInside()
    {
        // 1. Arrange
        ViewportWindow window = new ViewportWindow();
        window.setViewportStartXPercent(0.5);
        window.setViewportStartYPercent(0.25);
        window.setViewportSizeXPercent(0.5);
        window.setViewportSizeYPercent(0.5);

        // Action
        boolean center = window.inside(0.75, 0.5);
        boolean lowerLeftCorner = window.inside(0.5, 0.25);
        boolean upperRightCorner = window.inside(1.0, 0.75);
        boolean left = window.inside(0.49, 0.5);
        boolean above = window.inside(0.75, 0.76);

        // Assert
        assertThat(center).isTrue();
        assertThat(lowerLeftCorner).isTrue();
        assertThat(upperRightCorner).isTrue();
        assertThat(left).isFalse();
        assertThat(above).isFalse();
    }
}
