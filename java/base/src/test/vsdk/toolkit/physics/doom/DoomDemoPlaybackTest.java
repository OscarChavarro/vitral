package vsdk.toolkit.physics.doom;

import java.util.ArrayList;

import org.junit.jupiter.api.Test;

import vsdk.toolkit.environment.scene.WalkCommand;

import static org.assertj.core.api.Assertions.assertThat;

/**
The playback of a demo of two players (1 and 2) with the view of the player 2,
2 tics: the commands of the player 2 move forward 1 and 2.
*/
class DoomDemoPlaybackTest
{
    private static DoomDemo createDemo()
    {
        ArrayList<DoomTicCommand> commands = new ArrayList<DoomTicCommand>();
        for ( int tic = 1; tic <= 2; tic++ ) {
            commands.add(new DoomTicCommand(-tic, 0, 0, 0));
            commands.add(new DoomTicCommand(tic, 0, 0, 0));
        }
        return new DoomDemo(109, 3, 1, 1, 0, false, false, false, 1, new boolean[] { true, true, false, false },
            commands);
    }

    @Test
    void given_demo_when_played_then_commandsOfThePlayerOfTheViewThenNone()
    {
        // Arrange
        DoomDemoPlayback playback = new DoomDemoPlayback(createDemo());

        // Action
        WalkCommand first = playback.nextCommand();
        WalkCommand second = playback.nextCommand();
        WalkCommand none = playback.nextCommand();

        // Assert
        assertThat(first.getForwardMove()).isEqualTo(1);
        assertThat(second.getForwardMove()).isEqualTo(2);
        assertThat(none).isNull();
        assertThat(playback.getTic()).isEqualTo(2);
        assertThat(playback.isFinished()).isTrue();
    }
}
