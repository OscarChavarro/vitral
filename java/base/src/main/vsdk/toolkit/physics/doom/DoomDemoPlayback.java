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
    /// BORROW: demo of the caller; must outlive this playback.
    private final DoomDemo demoRef;
    private final int playerIndex;
    private int tic;

    /// BORROW: `inDemoRef`: demo of the caller; must outlive this playback.
    public DoomDemoPlayback(DoomDemo inDemoRef)
    {
        demoRef = inDemoRef;
        playerIndex = inDemoRef.getPlayerIndex(inDemoRef.getConsolePlayer());
        tic = 0;
    }

    /// BORROW (return): command kept by the source, or null at the end; valid while the source
    /// lives.
    @Override
    public WalkCommand nextCommand()
    {
        if ( tic >= demoRef.getTicCount() ) {
            return null;
        }
        return demoRef.getCommand(tic++, playerIndex);
    }

    /// BORROW (return): demo of the caller of the constructor.
    public DoomDemo getDemo()
    {
        return demoRef;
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
        return tic >= demoRef.getTicCount();
    }
}
