#include "vsdk/toolkit/physics/doom/DoomDemo.h"
#include "vsdk/toolkit/physics/doom/DoomDemoPlayback.h"

DoomDemoPlayback::DoomDemoPlayback(const DoomDemo *inDemoRef)
    : demoRef(inDemoRef), playerIndex(inDemoRef->getPlayerIndex(inDemoRef->getConsolePlayer())), tic(0)
{
}

const WalkCommand *DoomDemoPlayback::nextCommand()
{
    if (tic >= demoRef->getTicCount())
    {
        return NULL;
    }
    return &demoRef->getCommand(tic++, playerIndex);
}

BOOLEAN DoomDemoPlayback::isFinished() const
{
    return tic >= demoRef->getTicCount();
}
