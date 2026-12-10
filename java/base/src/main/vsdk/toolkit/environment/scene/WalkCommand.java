package vsdk.toolkit.environment.scene;

/**
What the one who walks in a scene asks for in a tic (SceneWalker.tic): the move forward and to the right, from
-MAXIMUM_MOVE to MAXIMUM_MOVE (the units of Doom: 0x19 walking and 0x32 running), and the turn to the left, in
1/65536 of a turn. Only the walk: what the one who walks does to the things of the scene is not a part of it.
*/
public class WalkCommand
{
    /// The largest move of a command, forward and sideways
    public static final int MAXIMUM_MOVE = 0x32;

    private final int forwardMove;
    private final int sideMove;
    private final int turn;

    /**
    A command that asks for nothing
    */
    public WalkCommand()
    {
        this(0, 0, 0);
    }

    public WalkCommand(int inForwardMove, int inSideMove, int inTurn)
    {
        forwardMove = inForwardMove;
        sideMove = inSideMove;
        turn = inTurn;
    }

    public int getForwardMove()
    {
        return forwardMove;
    }

    public int getSideMove()
    {
        return sideMove;
    }

    public int getTurn()
    {
        return turn;
    }
}
