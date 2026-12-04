package vsdk.toolkit.animation;

import java.util.ArrayList;
import java.util.List;

import org.junit.jupiter.api.AfterEach;
import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import vsdk.toolkit.common.VSDKFatalException;

import static org.assertj.core.api.Assertions.assertThat;
import static org.assertj.core.api.Assertions.assertThatThrownBy;
import static org.assertj.core.api.Assertions.within;

/**
`run` loops until something is thrown: an interruption or an exception of a
listener.
*/
class AnimationEventGeneratorTest
{
    private static final class RecordingListener extends AnimationListener
    {
        private final String name;
        private final List<String> calls;
        private final int lastTick;
        private int ticks;
        private double lastTime = Double.NaN;

        private RecordingListener(String name, List<String> calls, int lastTick)
        {
            this.name = name;
            this.calls = calls;
            this.lastTick = lastTick;
        }

        @Override
        public void tick(AnimationEvent e)
        {
            calls.add(name);
            lastTime = e.getTime();
            ticks++;
            if ( ticks == lastTick ) {
                throw new IllegalStateException("stop after " + lastTick + " ticks");
            }
        }
    }

    private String previousThreadName;

    @BeforeEach
    void saveThreadName()
    {
        previousThreadName = Thread.currentThread().getName();
    }

    @AfterEach
    void restoreThread()
    {
        Thread.interrupted();
        Thread.currentThread().setName(previousThreadName);
    }

    @Test
    void given_listeners_when_run_then_eachTickReachesThemInSubscriptionOrder()
    {
        // 1. Arrange
        final List<String> calls = new ArrayList<String>();
        final AnimationEventGenerator generator = new AnimationEventGenerator();
        generator.addAnimationListener(new RecordingListener("first", calls, -1));
        final RecordingListener second = new RecordingListener("second", calls, 2);
        generator.addAnimationListener(second);

        // Action / Assert
        assertThatThrownBy(generator::run)
            .isInstanceOf(IllegalStateException.class)
            .hasMessage("stop after 2 ticks");
        assertThat(calls).containsExactly("first", "second", "first", "second");
        // Seconds since the start of the animation, not since an epoch
        assertThat(second.lastTime).isCloseTo(0.0, within(3600.0));
    }

    @Test
    void given_interruptedThread_when_run_then_fatalErrorIsRaisedBeforeAnyTick()
    {
        // 1. Arrange
        final List<String> calls = new ArrayList<String>();
        final AnimationEventGenerator generator = new AnimationEventGenerator();
        generator.addAnimationListener(new RecordingListener("only", calls, 1));
        Thread.currentThread().interrupt();

        // Action / Assert
        assertThatThrownBy(generator::run)
            .isInstanceOf(VSDKFatalException.class)
            .hasCauseInstanceOf(InterruptedException.class);
        assertThat(calls).isEmpty();
    }
}
