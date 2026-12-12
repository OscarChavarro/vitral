#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include <math.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThingCategory.h"
#include "vsdk/toolkit/physics/doom/DoomPlayerMotion.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1DoomMapThingRenderer.h"
#include "viewer/DoomMapThingViewer.h"

const double DoomMapThingViewer::PLAYER_SIZE = 192.0;
const double DoomMapThingViewer::THING_SIZE = 64.0;

DoomMapThingViewer::DoomMapThingViewer()
    : playerPainter(PLAYER_SIZE), thingPainter(THING_SIZE), things(NULL), floors(), selected()
{
}

long DoomMapThingViewer::thingCount() const
{
    return things == NULL ? 0 : things->size();
}

void DoomMapThingViewer::setMap(const DoomMap &map, const ArrayList<DoomMapThing> &inThings)
{
    long i;

    things = &inThings;
    floors.clear();
    for ( i = 0; i < inThings.size(); i++ ) {
        floors.add(floorHeightAt(map, inThings.get(i).getPosition()));
    }
    selected.clear();
}

long DoomMapThingViewer::floorHeightAt(const DoomMap &map, const Vector2Di &point)
{
    const long sector = map.getLeafSector(map.leafAt(point));

    if ( sector < 0 || sector >= map.getSectors().size() ) {
        return 0;
    }
    return map.getSectors().get(sector).getFloorHeight();
}

void DoomMapThingViewer::selectAllThings()
{
    long i;

    selected.clear();
    for ( i = 0; i < thingCount(); i++ ) {
        selected.add(i);
    }
}

void DoomMapThingViewer::selectThing(long index)
{
    selected.clear();
    if ( index >= 0 && index < thingCount() ) {
        selected.add(index);
    }
}

void DoomMapThingViewer::unselectAllThings()
{
    selected.clear();
}

long DoomMapThingViewer::getSelectedThingCount() const
{
    return selected.size();
}

void DoomMapThingViewer::draw(Camera *camera, const DoomPlayerMotion *player, BOOLEAN overTheScene)
{
    const double pi = acos(-1.0);
    long i;

    if ( selected.size() == 0 && player == NULL ) {
        return;
    }
    if ( overTheScene ) {
        glClear(GL_DEPTH_BUFFER_BIT);
    }
    for ( i = 0; i < selected.size(); i++ ) {
        const long index = selected.get(i);
        const DoomMapThing &thing = things->get(index);

        OpenGL1DoomMapThingRenderer::draw(camera, &thingPainter, thing.getThingType().getCategory(),
                                          (double)thing.getPosition().x(), (double)thing.getPosition().y(),
                                          (double)floors.get(index), ((double)thing.getAngle()) * pi / 180.0);
    }
    if ( player != NULL ) {
        const DoomBody &body = player->getBody();
        const double unit = ((double)(FixedPointDefs::FRACUNIT));
        // A turn is 2^32 units of angle_t
        const double angle = ((double)(body.getAngle())) * 2.0 * pi / 4294967296.0;

        OpenGL1DoomMapThingRenderer::draw(camera, &playerPainter, DoomMapThingCategory::PLAYER_START,
                                          body.getX() / unit, body.getY() / unit, body.getZ() / unit, angle);
    }
}

void DoomMapThingViewer::dispose()
{
    OpenGL1DoomMapThingRenderer::release();
}
