#ifndef __VSDK_DOOM_DEMO_PLAYBACK__
#define __VSDK_DOOM_DEMO_PLAYBACK__

#include "vsdk/toolkit/environment/scene/WalkCommandSource.h"

class DoomDemo;

/**
The commands of a demo for the player of its view (getConsolePlayer), one
for each tic, from the first one: what makes the player walk on the map as
in the demo (CameraControllerWalker::setCommandSource). Only the walk of that
player: the other players, the things of the map and the buttons of the
commands are not played.

C++ port of Java's `vsdk.toolkit.physics.doom.DoomDemoPlayback`. C++ port
note: the demo is not owned, and must outlive the playback.
*/
class DoomDemoPlayback : public WalkCommandSource
{
  private:
    /// BORROW: demo of the caller; must outlive this playback; never deleted here.
    const DoomDemo *demoRef;
    int playerIndex;
    int tic;

  public:
    /// BORROW: `inDemoRef`: demo of the caller; must outlive this playback; never deleted here.
    explicit DoomDemoPlayback(const DoomDemo *inDemoRef);

    /// BORROW (return): command kept by the source, or null at the end; valid while the source
    /// lives; never deleted by the caller.
    const WalkCommand *nextCommand() override;
    /// BORROW (return): demo of the caller of the constructor; never deleted here.
    const DoomDemo *getDemo() const;
    int getTic() const;
    bool isFinished() const;
};

#endif
