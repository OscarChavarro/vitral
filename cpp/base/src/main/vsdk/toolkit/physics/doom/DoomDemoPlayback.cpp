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
        return nullptr;
    }
    return &demoRef->getCommand(tic++, playerIndex);
}

const DoomDemo *DoomDemoPlayback::getDemo() const
{
    return demoRef;
}

/**
The tic of the next command: the tics played
*/
int DoomDemoPlayback::getTic() const
{
    return tic;
}

bool DoomDemoPlayback::isFinished() const
{
    return tic >= demoRef->getTicCount();
}
