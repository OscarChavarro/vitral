#include <glad/gl.h>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingType.h"
#include "vsdk/toolkit/numericalAnalysis/fixedPointArithmetic/FixedPointDefs.h"
#include "vsdk/toolkit/physics/doom/DoomBody.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4DoomMapThingRenderer.h"
#include "viewer/DoomMapThingViewer.h"

constexpr double DoomMapThingViewer::PLAYER_SIZE;
constexpr double DoomMapThingViewer::THING_SIZE;

DoomMapThingViewer::DoomMapThingViewer()
    : playerPainter(PLAYER_SIZE), thingPainter(THING_SIZE), things(), floors(), selected()
{
}

void DoomMapThingViewer::setMap(const DoomMap &map, const java::ArrayList<DoomMapThing> &inThings)
{
    things = inThings;
    floors.clear();
    for ( long i = 0; i < inThings.size(); i++ ) {
        floors.add(floorHeightAt(map, inThings.get(i).getPosition()));
    }
    selected.clear();
}

int DoomMapThingViewer::floorHeightAt(const DoomMap &map, const Vector2Di &point)
{
    const int sector = map.getLeafSector(map.leafAt(point));
    if ( sector < 0 || sector >= map.getSectors().size() ) {
        return 0;
    }
    return map.getSectors().get(sector).getFloorHeight();
}

void DoomMapThingViewer::selectAllThings()
{
    selected.clear();
    for ( long i = 0; i < things.size(); i++ ) {
        selected.add(static_cast<int>(i));
    }
}

void DoomMapThingViewer::selectThing(int index)
{
    selected.clear();
    if ( index >= 0 && index < things.size() ) {
        selected.add(index);
    }
}

void DoomMapThingViewer::unselectAllThings()
{
    selected.clear();
}

int DoomMapThingViewer::getSelectedThingCount() const
{
    return static_cast<int>(selected.size());
}

void DoomMapThingViewer::draw(Camera *camera, const DoomPlayerMotion *player, bool overTheScene)
{
    if ( selected.isEmpty() && player == nullptr ) {
        return;
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    for ( long k = 0; k < selected.size(); k++ ) {
        const int index = selected.get(k);
        const DoomMapThing &thing = things.get(index);
        OpenGL4DoomMapThingRenderer::draw(camera, thingPainter,
            DoomMapThingTypeUtil::getCategory(thing.getThingType()),
            thing.getPosition().x(), thing.getPosition().y(), floors.get(index),
            thing.getAngle() * java::Math::PI / 180.0);
    }
    if ( player != nullptr ) {
        const DoomBody &body = player->getBody();
        const double unit = static_cast<double>(FixedPointDefs::FRACUNIT);
        // angle_t is unsigned, and a turn is 2^32 of its units
        const double angle = static_cast<double>(body.getAngle()) * 2.0 * java::Math::PI / 4294967296.0;
        OpenGL4DoomMapThingRenderer::draw(camera, playerPainter, DoomMapThingCategory::PLAYER_START,
            body.getX() / unit, body.getY() / unit, body.getZ() / unit, angle);
    }
}

void DoomMapThingViewer::dispose()
{
    OpenGL4DoomMapThingRenderer::release();
}
