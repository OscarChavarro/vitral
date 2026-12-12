#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"

DoomDemoPlayback::DoomDemoPlayback(const DoomDemo *inDemo)
    : demo(inDemo), playerIndex(inDemo->getPlayerIndex(inDemo->getConsolePlayer())), tic(0)
{
}

const WalkCommand *DoomDemoPlayback::nextCommand()
{
    if (tic >= demo->getTicCount())
    {
        return NULL;
    }
    return &demo->getCommand(tic++, playerIndex);
}

BOOLEAN DoomDemoPlayback::isFinished() const
{
    return tic >= demo->getTicCount();
}
