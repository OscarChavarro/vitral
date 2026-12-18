package vsdk.toolkit.gui.media;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.gui.MouseEvent;
import vsdk.toolkit.media.sound.FakePcmSoundOutput;
import vsdk.toolkit.media.sound.PcmSound;
import vsdk.toolkit.media.sound.PcmSoundPlayer;

import static org.assertj.core.api.Assertions.assertThat;

/**
The mouse events over the bar of a sound of 10 seconds, in a surface of 800x600 pixels, and what its player does.
*/
class MediaPlayerBarControllerTest
{
    private static final double DURATION = 10.0;

    private static MediaPlayerBarController controllerOf(FakePcmSoundOutput output)
    {
        MediaPlayerBarController controller = new MediaPlayerBarController(new MediaPlayerBar());
        controller.getBar().reshape(800, 600);
        controller.showPlayer(new PcmSoundPlayer(new PcmSound(1, 1, 8, new byte[10]), output), "arpeggio");
        return controller;
    }

    /**
    An event of the button 1 on the middle line of the bar, at a place along it in the units of the scene
    */
    private static MouseEvent eventAt(MediaPlayerBar bar, double along)
    {
        final double pixelsPerUnit = bar.getPanelHeight() * bar.getCamera().getOrthogonalZoom() / 2.0;
        MouseEvent e = new MouseEvent();
        e.setButton(MouseEvent.BUTTON1);
        e.setX((int)Math.round(bar.getPanelX() + bar.getPanelWidth() / 2.0 +
            (along - MediaPlayerBar.PLATE_LENGTH / 2.0) * pixelsPerUnit));
        e.setY(bar.getPanelY() + bar.getPanelHeight() / 2);
        return e;
    }

    private static void click(MediaPlayerBarController controller, double along)
    {
        final MouseEvent e = eventAt(controller.getBar(), along);
        assertThat(controller.processMousePressedEvent(e)).isTrue();
        assertThat(controller.processMouseReleasedEvent(e)).isTrue();
    }

    @Test
    void theSameButtonPlaysAndPausesAndTheOtherStops()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(DURATION);
        MediaPlayerBarController controller = controllerOf(output);
        MediaPlayerBar bar = controller.getBar();

        assertThat(bar.getTitle()).isEqualTo("arpeggio");
        assertThat(bar.getDuration()).isEqualTo(DURATION);
        assertThat(controller.isAnimated()).isFalse();
        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        assertThat(bar.getState()).isEqualTo(MediaPlayerBar.PLAYING);
        assertThat(controller.isAnimated()).isTrue();
        output.advance(3.0);
        controller.update();
        assertThat(bar.getPosition()).isEqualTo(3.0);
        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        assertThat(bar.getState()).isEqualTo(MediaPlayerBar.PAUSED);
        click(controller, MediaPlayerBar.STOP_CENTER);
        assertThat(bar.getState()).isEqualTo(MediaPlayerBar.STOPPED);
        assertThat(bar.getPosition()).isZero();
    }

    @Test
    void theSoundWaitsWhileItsKnobIsDraggedAndGoesOnFromThere()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(DURATION);
        MediaPlayerBarController controller = controllerOf(output);
        MediaPlayerBar bar = controller.getBar();
        final double middle = (MediaPlayerBar.TRACK_START + MediaPlayerBar.TRACK_END) / 2.0;

        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        controller.processMousePressedEvent(eventAt(bar, middle));
        assertThat(controller.getPlayer().getState()).isEqualTo(PcmSoundPlayer.PAUSED);
        assertThat(controller.getPlayer().getPosition()).isBetween(4.8, 5.2);
        assertThat(controller.processMouseDraggedEvent(eventAt(bar, MediaPlayerBar.PLATE_LENGTH + 5.0))).isTrue();
        assertThat(controller.getPlayer().getPosition()).isEqualTo(DURATION);
        controller.processMouseDraggedEvent(eventAt(bar, middle));
        controller.processMouseReleasedEvent(eventAt(bar, middle));
        assertThat(controller.getPlayer().getState()).isEqualTo(PcmSoundPlayer.PLAYING);
        assertThat(bar.getPosition()).isBetween(4.8, 5.2);
        controller.getPlayer().pause();
        click(controller, middle);
        assertThat(controller.getPlayer().getState()).isEqualTo(PcmSoundPlayer.PAUSED);
    }

    @Test
    void thereIsOneMoreFrameAfterTheEndOfTheSound()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(DURATION);
        MediaPlayerBarController controller = controllerOf(output);

        click(controller, MediaPlayerBar.PLAY_PAUSE_CENTER);
        output.advance(DURATION);
        assertThat(controller.isAnimated()).isTrue();
        controller.update();
        assertThat(controller.getBar().getState()).isEqualTo(MediaPlayerBar.STOPPED);
        assertThat(controller.isAnimated()).isFalse();
    }

    @Test
    void theEventsOutOfTheBarAreNotItsOwn()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(DURATION);
        MediaPlayerBarController controller = controllerOf(output);
        MediaPlayerBar bar = controller.getBar();
        final MouseEvent out = eventAt(bar, MediaPlayerBar.PLATE_LENGTH / 2.0);
        out.setY(10);
        final MouseEvent other = eventAt(bar, MediaPlayerBar.PLAY_PAUSE_CENTER);
        other.setButton(MouseEvent.BUTTON3);

        assertThat(controller.processMousePressedEvent(out)).isFalse();
        assertThat(controller.processMousePressedEvent(other)).isFalse();
        assertThat(controller.processMouseDraggedEvent(out)).isFalse();
        assertThat(controller.processMouseReleasedEvent(out)).isFalse();
        assertThat(controller.processMouseMovedEvent(out)).isFalse();
        assertThat(controller.processMouseMovedEvent(other)).isTrue();
        assertThat(bar.getHoveredPart()).isEqualTo(MediaPlayerBar.PLAY_PAUSE);
        controller.showPlayer(null, "");
        assertThat(output.isDisposed()).isTrue();
        assertThat(controller.processMousePressedEvent(eventAt(bar, MediaPlayerBar.STOP_CENTER))).isFalse();
        assertThat(controller.isAnimated()).isFalse();
    }
}
