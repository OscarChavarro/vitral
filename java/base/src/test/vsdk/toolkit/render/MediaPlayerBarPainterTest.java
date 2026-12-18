package vsdk.toolkit.render;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.media.MediaPlayerBar;
import vsdk.toolkit.render.gizmo.Gizmo2DDrawList;
import vsdk.toolkit.render.gizmo.InputGizmo2DPainter;

import static org.assertj.core.api.Assertions.assertThat;

/**
The tests of MediaPlayerBarPainter, with a measurer of 10 pixels per character, in a surface of 800x600 pixels.
*/
class MediaPlayerBarPainterTest
{
    private static final InputGizmo2DPainter.TextMeasurer MEASURER = new InputGizmo2DPainter.TextMeasurer()
    {
        @Override
        public int getTextWidth(String text, int fontSize)
        {
            return 10 * text.length();
        }

        @Override
        public int getTextHeight(int fontSize)
        {
            return fontSize;
        }
    };

    /**
    @return the last label with a text, the white one over its shadow
    */
    private static Gizmo2DDrawList.Primitive labelOf(Gizmo2DDrawList list, String text)
    {
        Gizmo2DDrawList.Primitive found = null;
        for ( Gizmo2DDrawList.Primitive primitive : list.getPrimitivesInDrawingOrder() ) {
            if ( text.equals(primitive.getText()) ) {
                found = primitive;
            }
        }
        return found;
    }

    @Test
    void theTextsAtTheRightTellTheTitleThePositionTheDurationAndTheState()
    {
        // Arrange
        MediaPlayerBar bar = new MediaPlayerBar();
        bar.reshape(800, 600);
        bar.setTitle("arpeggio");
        bar.setDuration(1.1);
        bar.setPosition(0.25);
        bar.setState(MediaPlayerBar.PAUSED);
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        // Action
        MediaPlayerBarPainter.paint(list, bar, MEASURER);

        // Assert
        final String time = "0:00.25 / 0:01.10  paused";
        assertThat(MediaPlayerBarPainter.getTimeText(bar)).isEqualTo(time);
        Gizmo2DDrawList.Primitive title = labelOf(list, "arpeggio");
        Gizmo2DDrawList.Primitive timeLabel = labelOf(list, time);
        assertThat(title).isNotNull();
        assertThat(timeLabel).isNotNull();
        final double left = bar.getPanelX() + bar.getPanelWidth() + MediaPlayerBarPainter.PADDING;
        final double middle = bar.getPanelY() + bar.getPanelHeight() / 2.0;
        assertThat(title.getX(0)).isEqualTo(left + 40.0);
        assertThat(title.getY(0)).isEqualTo(middle - MediaPlayerBarPainter.LINE_HEIGHT / 2.0);
        assertThat(timeLabel.getX(0)).isEqualTo(left + 10.0 * time.length() / 2.0);
        assertThat(timeLabel.getY(0)).isEqualTo(middle + MediaPlayerBarPainter.LINE_HEIGHT / 2.0);
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(4);
        final Gizmo2DDrawList.Primitive shadow = list.getPrimitivesInDrawingOrder().get(0);
        assertThat(shadow.getText()).isEqualTo("arpeggio");
        assertThat(shadow.getX(0)).isEqualTo(title.getX(0) + MediaPlayerBarPainter.SHADOW_OFFSET);
    }

    @Test
    void withoutATitleOnlyTheTimeIsTold()
    {
        MediaPlayerBar bar = new MediaPlayerBar();
        Gizmo2DDrawList list = new Gizmo2DDrawList();

        MediaPlayerBarPainter.paint(list, bar, MEASURER);

        Gizmo2DDrawList.Primitive time = labelOf(list, "0:00.00 / 0:00.00  stopped");
        assertThat(time).isNotNull();
        assertThat(time.getY(0)).isEqualTo(bar.getPanelY() + bar.getPanelHeight() / 2.0);
        assertThat(list.getPrimitivesInDrawingOrder()).hasSize(2);
    }
}
