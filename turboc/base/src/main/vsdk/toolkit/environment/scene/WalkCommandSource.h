#ifndef __VSDK_WALK_COMMAND_SOURCE__
#define __VSDK_WALK_COMMAND_SOURCE__

#include "vsdk/toolkit/environment/scene/WalkCommand.h"

/**
Where the commands of the tics of the one who walks in a scene come from when
they do not come from the keys and the mouse, such as a recorded walk (the demo
of a game): one command for each tic, in order.

C++ port note: the command is given by its address, which stays valid until
the next call and while the source lives, and NULL stands for Java's null.
*/
class WalkCommandSource
{
  public:
    virtual ~WalkCommandSource();

    /**
    The command of the next tic, or NULL when there are no more
    */
    /// BORROW (return): command kept by the source, or null at the end; valid while the source
    /// lives; never deleted by the caller.
    virtual const WalkCommand *nextCommand() = 0;
};

inline WalkCommandSource::~WalkCommandSource()
{
}

#endif
