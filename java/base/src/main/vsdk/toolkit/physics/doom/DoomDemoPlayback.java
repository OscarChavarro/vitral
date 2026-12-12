package vsdk.toolkit.physics.doom;

import vsdk.toolkit.environment.scene.WalkCommand;
import vsdk.toolkit.environment.scene.WalkCommandSource;

/**
The commands of a demo for the player of its view (getConsolePlayer), one
for each tic, from the first one: what makes the player walk on the map as
in the demo (CameraControllerWalker.setCommandSource). Only the walk of that
player: the other players, the things of the map and the buttons of the
commands are not played.
*/
public class DoomDemoPlayback implements WalkCommandSource
{
    private final DoomDemo demo;
    private final int playerIndex;
    private int tic;

    public DoomDemoPlayback(DoomDemo inDemo)
    {
        demo = inDemo;
        playerIndex = inDemo.getPlayerIndex(inDemo.getConsolePlayer());
        tic = 0;
    }

    @Override
    public WalkCommand nextCommand()
    {
        if ( tic >= demo.getTicCount() ) {
            return null;
        }
        return demo.getCommand(tic++, playerIndex);
    }

    public DoomDemo getDemo()
    {
        return demo;
    }

    /**
    The tic of the next command: the tics played
    */
    public int getTic()
    {
        return tic;
    }

    public boolean isFinished()
    {
        return tic >= demo.getTicCount();
    }
}
