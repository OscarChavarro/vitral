package vsdk.toolkit.gui.media;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.environment.camera.Camera;

import static org.assertj.core.api.Assertions.assertThat;

/**
The control bar of a media player in a surface of 800x600 pixels: its panel, the parts found with the ray of the
pointer, the buttons clicked, the button that plays and pauses, and the knob dragged along the timeline.
*/
class MediaPlayerBarTest
{
    private static MediaPlayerBar bar()
    {
        MediaPlayerBar bar = new MediaPlayerBar();
        bar.reshape(800, 600);
        bar.setDuration(10.0);
        return bar;
    }

    /**
    @return the point of the surface where a point of the scene is seen: the inverse of `MediaPlayerBar.rayAt`
    */
    private static double[] surfacePointOf(MediaPlayerBar bar, Vector3Dd point)
    {
        final Camera camera = bar.getCamera();
        final double width = bar.getPanelWidth();
        final double height = bar.getPanelHeight();
        final Vector3Dd d = point.subtract(camera.getPosition());
        final double u = -d.dotProduct(camera.getLeft()) * camera.getOrthogonalZoom() / (2.0 * width / height);
        final double v = d.dotProduct(camera.getUp()) * camera.getOrthogonalZoom() / 2.0;
        return new double[] {bar.getPanelX() + u * width + width / 2.0,
            bar.getPanelY() + height / 2.0 - v * height};
    }

    /**
    @return the point of the surface where the middle of the top of a part is seen
    */
    private static double[] pointOf(MediaPlayerBar bar, int part)
    {
        switch ( part ) {
            case MediaPlayerBar.PLAY_PAUSE:
                return surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER - 0.3, 0.0,
                    MediaPlayerBar.BUTTON_HEIGHT));
            case MediaPlayerBar.STOP:
                return surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.STOP_CENTER, 0.0,
                    MediaPlayerBar.BUTTON_HEIGHT));
            case MediaPlayerBar.TRACK:
                return surfacePointOf(bar, new Vector3Dd(10.0, 0.0, MediaPlayerBar.TRACK_HEIGHT));
            case MediaPlayerBar.KNOB:
                return surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.TRACK_START, 0.0,
                    MediaPlayerBar.KNOB_HEIGHT));
            default:
                return surfacePointOf(bar, new Vector3Dd(16.2, 0.9, 0.0));
        }
    }

    @Test
    void placesTheViewAtTheBottomOfTheSurfaceWithTheTextsAtItsRight()
    {
        MediaPlayerBar bar = bar();

        assertThat(bar.getPanelHeight()).isEqualTo(MediaPlayerBar.PANEL_HEIGHT);
        assertThat(bar.getPanelWidth()).isEqualTo(800 - 2 * MediaPlayerBar.MARGIN - MediaPlayerBar.TEXT_SPACE);
        bar.reshape(1600, 600);
        assertThat(bar.getPanelWidth()).isGreaterThan(7 * bar.getPanelHeight())
            .isLessThan(9 * bar.getPanelHeight());
        bar.reshape(800, 600);
        assertThat(bar.getPanelX()).isEqualTo((800 - bar.getPanelWidth() - MediaPlayerBar.TEXT_SPACE) / 2);
        assertThat(bar.getPanelY()).isEqualTo(600 - MediaPlayerBar.MARGIN - MediaPlayerBar.PANEL_HEIGHT);
        assertThat(bar.getViewportY()).isEqualTo(MediaPlayerBar.MARGIN);
        assertThat(bar.contains(bar.getPanelX() + 1, 550)).isTrue();
        assertThat(bar.contains(400, 100)).isFalse();
        assertThat(bar.pickPart(400, 100)).isEqualTo(MediaPlayerBar.NONE);
    }

    @Test
    void outOfItsBodiesThePointerIsNotForTheBar()
    {
        MediaPlayerBar bar = bar();
        final double top = bar.getPanelY() + 1.0;
        final double x = bar.getPanelX() + bar.getPanelWidth() / 2.0;

        assertThat(bar.contains(x, top)).isTrue();
        assertThat(bar.pickPart(x, top)).isEqualTo(MediaPlayerBar.NONE);
        assertThat(bar.press(x, top)).isEqualTo(MediaPlayerBar.NONE);
        assertThat(bar.release(x, top)).isEqualTo(MediaPlayerBar.NONE);
    }

    @Test
    void findsEveryPartWithTheRayOfThePointer()
    {
        MediaPlayerBar bar = bar();

        for ( int part = MediaPlayerBar.PLAY_PAUSE; part <= MediaPlayerBar.BASE; part++ ) {
            final double[] point = pointOf(bar, part);
            assertThat(bar.pickPart(point[0], point[1])).as("part " + part).isEqualTo(part);
        }
        final double[] play = pointOf(bar, MediaPlayerBar.PLAY_PAUSE);
        final double[] track = pointOf(bar, MediaPlayerBar.TRACK);
        final double[] stop = pointOf(bar, MediaPlayerBar.STOP);
        assertThat(play[0]).isLessThan(track[0]);
        assertThat(track[0]).isLessThan(stop[0]);
    }

    @Test
    void clicksAButtonReleasedWhereItWasPressed()
    {
        MediaPlayerBar bar = bar();
        final double[] play = pointOf(bar, MediaPlayerBar.PLAY_PAUSE);
        final double[] stop = pointOf(bar, MediaPlayerBar.STOP);

        assertThat(bar.press(play[0], play[1])).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        assertThat(bar.getPressedPart()).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        assertThat(bar.release(play[0], play[1])).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        assertThat(bar.getPressedPart()).isEqualTo(MediaPlayerBar.NONE);

        bar.press(play[0], play[1]);
        assertThat(bar.release(stop[0], stop[1])).isEqualTo(MediaPlayerBar.NONE);
        assertThat(bar.press(stop[0], stop[1])).isEqualTo(MediaPlayerBar.STOP);
        assertThat(bar.release(stop[0], stop[1])).isEqualTo(MediaPlayerBar.STOP);
    }

    @Test
    void theButtonThatPlaysPausesWhileThePlayerPlays()
    {
        MediaPlayerBar bar = bar();
        final double[] pause = surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER - 0.425, 0.0,
            MediaPlayerBar.BUTTON_HEIGHT));

        assertThat(visibleBodies(bar)).isEqualTo(6);
        bar.setState(MediaPlayerBar.PLAYING);
        assertThat(visibleBodies(bar)).isEqualTo(7);
        assertThat(bar.pickPart(pause[0], pause[1])).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        final double[] gap = surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.PLAY_PAUSE_CENTER, 0.0, 0.0));
        assertThat(bar.pickPart(gap[0], gap[1])).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        final double[] belowTheTrack = surfacePointOf(bar, new Vector3Dd(10.0, -1.0, 0.0));
        assertThat(bar.pickPart(belowTheTrack[0], belowTheTrack[1])).isEqualTo(MediaPlayerBar.TRACK);
        final double[] frontOfStop = surfacePointOf(bar, new Vector3Dd(MediaPlayerBar.STOP_CENTER,
            -MediaPlayerBar.PLATE_DEPTH / 2.0, -MediaPlayerBar.PLATE_THICKNESS / 2.0));
        assertThat(bar.pickPart(frontOfStop[0], frontOfStop[1])).isEqualTo(MediaPlayerBar.STOP);
        bar.setState(MediaPlayerBar.PAUSED);
        assertThat(visibleBodies(bar)).isEqualTo(6);
        assertThat(bar.getColor(MediaPlayerBar.PLAY_PAUSE).r()).isEqualTo(1.0);
    }

    private static int visibleBodies(MediaPlayerBar bar)
    {
        int count = 0;
        for ( int i = 0; i < bar.getBodyCount(); i++ ) {
            if ( bar.isBodyVisible(i) ) {
                count++;
            }
        }
        return count;
    }

    @Test
    void dragsTheKnobAlongTheTimeline()
    {
        MediaPlayerBar bar = bar();
        final double[] track = pointOf(bar, MediaPlayerBar.TRACK);

        assertThat(bar.press(track[0], track[1])).isEqualTo(MediaPlayerBar.TRACK);
        assertThat(bar.isScrubbing()).isTrue();
        assertThat(bar.getPosition()).isGreaterThanOrEqualTo(0.0).isLessThan(10.0);
        assertThat(bar.drag(bar.getPanelX() + bar.getPanelWidth() - 1, track[1])).isTrue();
        assertThat(bar.getPosition()).isEqualTo(10.0);
        bar.drag(bar.getPanelX(), track[1]);
        assertThat(bar.getPosition()).isEqualTo(0.0);
        assertThat(bar.release(bar.getPanelX(), track[1])).isEqualTo(MediaPlayerBar.TRACK);
        assertThat(bar.isScrubbing()).isFalse();
    }

    @Test
    void thePlateTakesThePointerAndDoesNothing()
    {
        MediaPlayerBar bar = bar();
        final double[] base = pointOf(bar, MediaPlayerBar.BASE);

        assertThat(bar.press(base[0], base[1])).isEqualTo(MediaPlayerBar.BASE);
        assertThat(bar.drag(base[0] + 10.0, base[1] - 10.0)).isFalse();
        assertThat(bar.release(base[0], base[1])).isEqualTo(MediaPlayerBar.NONE);
        assertThat(bar.getPosition()).isEqualTo(0.0);
    }

    @Test
    void keepsThePositionInsideTheDuration()
    {
        MediaPlayerBar bar = bar();

        bar.setPosition(12.0);
        assertThat(bar.getPosition()).isEqualTo(10.0);
        bar.setPosition(-1.0);
        assertThat(bar.getPosition()).isEqualTo(0.0);
        bar.setPosition(8.0);
        bar.setDuration(4.0);
        assertThat(bar.getPosition()).isEqualTo(4.0);
    }

    @Test
    void formatsTheTimes()
    {
        assertThat(MediaPlayerBar.formatTime(0.0)).isEqualTo("0:00.00");
        assertThat(MediaPlayerBar.formatTime(61.257)).isEqualTo("1:01.26");
        assertThat(MediaPlayerBar.formatTime(9.999)).isEqualTo("0:10.00");
    }
}
