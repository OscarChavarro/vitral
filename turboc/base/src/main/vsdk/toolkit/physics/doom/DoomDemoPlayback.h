#ifndef __VSDK_DOOM_DEMO_PLAYBACK__
#define __VSDK_DOOM_DEMO_PLAYBACK__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"

class DoomDemo;

/**
The commands of a demo for the player of its view (getConsolePlayer), one
for each tic, from the first one: what makes the player walk on the map as
in the demo (CameraControllerWalker::setCommandSource). Only the walk of that
player: the other players, the things of the map and the buttons of the
commands are not played.

C++ port note: the demo is not owned, and must outlive the playback.
*/
class DoomDemoPlayback : public WalkCommandSource
{
  private:
    const DoomDemo *demo;
    long playerIndex;
    long tic;

  public:
    explicit DoomDemoPlayback(const DoomDemo *inDemo);

    virtual const WalkCommand *nextCommand();
    const DoomDemo *getDemo() const;
    long getTic() const;
    BOOLEAN isFinished() const;
};

inline const DoomDemo *DoomDemoPlayback::getDemo() const
{
    return demo;
}

/**
The tic of the next command: the tics played
*/
inline long DoomDemoPlayback::getTic() const
{
    return tic;
}

#endif
