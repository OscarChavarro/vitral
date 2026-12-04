package vsdk.toolkit.animation;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

class AnimationListenerTest
{
    @Test
    void given_listenerWithoutPauseSupport_when_setPaused_then_itKeepsRunning()
    {
        // 1. Arrange
        final AnimationListener listener = new AnimationListener() {
            @Override
            public void tick(AnimationEvent e)
            {
            }
        };

        // Action
        listener.setPaused(true);

        // Assert
        assertThat(listener.isPaused()).isFalse();
    }
}
