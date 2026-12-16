#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomRenderer.h"

const ColorRgb OpenGL4DoomRenderer::OUTLINE_COLOR(1.0, 0.8, 0.0);

OpenGL4DoomRenderer::OpenGL4DoomRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                         const DoomMapDynamicState &inState, const java::ArrayList<bool> &movable,
                                         const java::ArrayList<bool> &outlined, OpenGL4ChainedRenderer *inNext)
    : OpenGL4ChainedRenderer(inNext), polygons(inMap), images(inMedia),
      outlines(inMap, inMedia, inState, polygons, outlined, OUTLINE_COLOR, nullptr),
      ceilings(inMap, inMedia, inState, polygons, images, movable, &outlines),
      floors(inMap, inMedia, inState, polygons, images, movable, &ceilings),
      walls(inMap, inMedia, inState, polygons, images, movable, &floors), minimum(), maximum()
{
    measure(inMap);
}

void OpenGL4DoomRenderer::measure(const DoomMap &map)
{
    const java::ArrayList<Vector2Di> &vertices = map.getVertices();
    const java::ArrayList<DoomSector> &sectors = map.getSectors();
    if (vertices.size() == 0 || sectors.size() == 0)
    {
        return;
    }
    double low = sectors.get(0).getFloorHeight();
    double high = sectors.get(0).getCeilingHeight();
    for (int i = 1; i < sectors.size(); i++)
    {
        low = sectors.get(i).getFloorHeight() < low ? sectors.get(i).getFloorHeight() : low;
        high = sectors.get(i).getCeilingHeight() > high ? sectors.get(i).getCeilingHeight() : high;
    }
    minimum = Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), low);
    maximum = Vector3Dd(vertices.get(0).x(), vertices.get(0).y(), high);
    for (int i = 1; i < vertices.size(); i++)
    {
        const Vector2Di &vertex = vertices.get(i);
        minimum = Vector3Dd(vertex.x() < minimum.x() ? vertex.x() : minimum.x(),
                            vertex.y() < minimum.y() ? vertex.y() : minimum.y(), low);
        maximum = Vector3Dd(vertex.x() > maximum.x() ? vertex.x() : maximum.x(),
                            vertex.y() > maximum.y() ? vertex.y() : maximum.y(), high);
    }
}

void OpenGL4DoomRenderer::setAnimationTic(int tic)
{
    walls.setAnimationTic(tic);
    floors.setAnimationTic(tic);
    ceilings.setAnimationTic(tic);
}

bool OpenGL4DoomRenderer::hasScrollingWalls() const
{
    return walls.hasScrollingSurfaces();
}

int OpenGL4DoomRenderer::getTriangleCount() const
{
    return walls.getTriangleCount() + floors.getTriangleCount() + ceilings.getTriangleCount();
}

/**
The walls pass the request to the floors, these to the ceilings, and these to the outlines
*/
void OpenGL4DoomRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    walls.draw(camera, quality);
}

void OpenGL4DoomRenderer::releaseElements()
{
    walls.release();
}

void OpenGL4DoomRenderer::dispose()
{
    // The meshes of the sky and the programs shared with them
    OpenGL4GeometryRenderer::dispose();
    OpenGL4ImageRenderer::dispose();
}
