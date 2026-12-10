#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/physics/doom/DoomSceneWalker.h"

DoomPlayerMotion DoomSceneWalker::startMotion(const DoomMapCollision &collision, const DoomMap &map,
                                              const ArrayList<DoomMapThing> &things)
{
    long x;
    long y;
    long angle;
    DoomPlayerMotion::startOf(map, things, x, y, angle);
    return DoomPlayerMotion(collision, x, y, angle);
}

DoomSceneWalker::DoomSceneWalker(const DoomMap &map, const ArrayList<DoomMapThing> &things)
    : state(map), collision(map, state, TRUE), motion(startMotion(collision, map, things))
{
}

long DoomSceneWalker::getTicsPerSecond() const
{
    return DoomPlayerMotion::TICS_PER_SECOND;
}

long DoomSceneWalker::getStatus() const
{
    return WALKING;
}

void DoomSceneWalker::tic(const WalkCommand &command)
{
    motion.tic(command);
}

/**
The view of the player, in the units of the map
*/
Vector3Dd DoomSceneWalker::getEyePosition() const
{
    const DoomBody &body = motion.getBody();
    const double unit = ((double)(FixedPointDefs::FRACUNIT));
    return Vector3Dd(body.getX() / unit, body.getY() / unit, motion.getViewZ() / unit);
}

/**
The angle of the player (a binary angle) in radians
*/
double DoomSceneWalker::getYaw() const
{
    return ((double)(motion.getBody().getAngle())) * 2.0 * acos(-1.0) / 4294967296.0;
}
