package vsdk.toolkit.render.stereo;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
Exercises the alternation of the wiggle stereo strategy.
*/
class StereoWiggleScheduleTest
{
    @Test
    void given_frame_when_channelsAsked_then_onlyTheScheduledOneOnce()
    {
        // 1. Arrange
        StereoWiggleSchedule schedule = new StereoWiggleSchedule(1.0e9);

        // Action
        schedule.beginFrame();
        boolean right = schedule.showChannel(StereoWiggleSchedule.RIGHT_CHANNEL);
        boolean left = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);
        boolean leftAgain = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);

        // Assert
        assertThat(right).isFalse();
        assertThat(left).isTrue();
        assertThat(leftAgain).isFalse();
        assertThat(schedule.isInFrame()).isFalse();
        assertThat(schedule.getChannelToShow()).isEqualTo(StereoWiggleSchedule.LEFT_CHANNEL);
    }

    @Test
    void given_expiredTime_when_channelShown_then_nextFrameShowsTheOther()
    {
        // 1. Arrange
        StereoWiggleSchedule schedule = new StereoWiggleSchedule(-1.0);

        // Action
        schedule.beginFrame();
        boolean first = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);
        schedule.endFrame();
        schedule.beginFrame();
        boolean second = schedule.showChannel(StereoWiggleSchedule.RIGHT_CHANNEL);

        // Assert
        assertThat(first).isTrue();
        assertThat(second).isTrue();
        assertThat(schedule.getChannelToShow()).isEqualTo(StereoWiggleSchedule.LEFT_CHANNEL);
    }

    @Test
    void given_noFrame_when_channelAsked_then_notShown()
    {
        // 1. Arrange
        StereoWiggleSchedule schedule = new StereoWiggleSchedule(1.0);

        // Action
        boolean shown = schedule.showChannel(StereoWiggleSchedule.LEFT_CHANNEL);

        // Assert
        assertThat(shown).isFalse();
    }
}
