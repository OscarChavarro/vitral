#ifndef __VSDK_WALK_COMMAND__
#define __VSDK_WALK_COMMAND__

/**
What the one who walks in a scene asks for in a tic (SceneWalker::tic): the move forward and to the right, from
-MAXIMUM_MOVE to MAXIMUM_MOVE (the units of Doom: 0x19 walking and 0x32 running), and the turn to the left, in
1/65536 of a turn. Only the walk: what the one who walks does to the things of the scene is not a part of it.
*/
class WalkCommand
{
  public:
    /// The largest move of a command, forward and sideways
    enum { MAXIMUM_MOVE = 0x32 };

  private:
    long forwardMove;
    long sideMove;
    long turn;

  public:
    WalkCommand();
    WalkCommand(long inForwardMove, long inSideMove, long inTurn);

    long getForwardMove() const;
    long getSideMove() const;
    long getTurn() const;
};

/**
A command that asks for nothing
*/
inline WalkCommand::WalkCommand()
    : forwardMove(0), sideMove(0), turn(0)
{
}

inline WalkCommand::WalkCommand(long inForwardMove, long inSideMove, long inTurn)
    : forwardMove(inForwardMove), sideMove(inSideMove), turn(inTurn)
{
}

inline long WalkCommand::getForwardMove() const
{
    return forwardMove;
}

inline long WalkCommand::getSideMove() const
{
    return sideMove;
}

inline long WalkCommand::getTurn() const
{
    return turn;
}

#endif
