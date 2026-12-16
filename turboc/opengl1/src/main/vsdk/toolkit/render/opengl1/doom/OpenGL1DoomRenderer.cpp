#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomRenderer.h"

const ColorRgb OpenGL1DoomRenderer::OUTLINE_COLOR(1.0, 0.8, 0.0);

OpenGL1DoomRenderer::OpenGL1DoomRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                         const DoomMapDynamicState &inState, const ArrayList<BOOLEAN> &movable,
                                         const ArrayList<BOOLEAN> &outlined, OpenGL1ChainedRenderer *inNext)
    : OpenGL1ChainedRenderer(inNext), polygons(inMap), images(inMedia),
      outlines(inMap, inMedia, inState, polygons, outlined, OUTLINE_COLOR, NULL),
      ceilings(inMap, inMedia, inState, polygons, images, movable, &outlines),
      floors(inMap, inMedia, inState, polygons, images, movable, &ceilings),
      walls(inMap, inMedia, inState, polygons, images, movable, &floors), minimum(), maximum()
{
    measure(inMap);
}

void OpenGL1DoomRenderer::measure(const DoomMap &map)
{
    long i;
    const ArrayList<Vector2Di> &vertices = map.getVertices();
    const ArrayList<DoomSector> &sectors = map.getSectors();
    if (vertices.size() == 0 || sectors.size() == 0)
    {
        return;
    }
    double low = sectors.get(0).getFloorHeight();
    double high = sectors.get(0).getCeilingHeight();
    for (i = 1; i < sectors.size(); i++)
    {
        low = sectors.get(i).getFloorHeight() < low ? sectors.get(i).getFloorHeight() : low;
        high = sectors.get(i).getCeilingHeight() > high ? sectors.get(i).getCeilingHeight() : high;
    }
    minimum = Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), low);
    maximum = Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), high);
    for (i = 1; i < vertices.size(); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        minimum = Vector3Dd(vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                            vertex.y() < minimum.y() ? vertex.y() : minimum.y(), low);
        maximum = Vector3Dd(vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                            vertex.y() > maximum.y() ? vertex.y() : maximum.y(), high);
    }
}

void OpenGL1DoomRenderer::setAnimationTic(long tic)
{
    walls.setAnimationTic(tic);
    floors.setAnimationTic(tic);
    ceilings.setAnimationTic(tic);
}

BOOLEAN OpenGL1DoomRenderer::hasScrollingWalls() const
{
    return walls.hasScrollingSurfaces();
}

long OpenGL1DoomRenderer::getTriangleCount() const
{
    return walls.getTriangleCount() + floors.getTriangleCount() + ceilings.getTriangleCount();
}

/**
The walls pass the request to the floors, these to the ceilings, and these to the outlines
*/
void OpenGL1DoomRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    walls.draw(camera, quality);
}

void OpenGL1DoomRenderer::releaseElements()
{
    walls.release();
}

void OpenGL1DoomRenderer::dispose()
{
    // The meshes of the sky and the programs shared with them
    OpenGL1GeometryRenderer::dispose();
    OpenGL1ImageRenderer::dispose();
}
