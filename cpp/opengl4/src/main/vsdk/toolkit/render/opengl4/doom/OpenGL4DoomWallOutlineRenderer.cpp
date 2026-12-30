#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallOutlineRenderer.h"

constexpr float OpenGL4DoomWallOutlineRenderer::LINE_WIDTH;
constexpr float OpenGL4DoomWallOutlineRenderer::DEPTH_BIAS;

OpenGL4DoomWallOutlineRenderer::OpenGL4DoomWallOutlineRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                               const DoomMapDynamicState &inState,
                                                               const DoomBspLeafPolygons &inPolygons,
                                                               const java::ArrayList<bool> &outlined,
                                                               const ColorRgb &inColor,
                                                               OpenGL4ChainedRenderer *inNext)
    : OpenGL4ChainedRenderer(inNext), map(inMap), media(inMedia), state(inState), polygons(inPolygons),
      color(inColor), segs(), sectors(), versions(), built(false), positions(), colors()
{
    const java::ArrayList<DoomBspLineSegment> &all = map.getLineSegments();
    for (int seg = 0; seg < all.size(); seg++)
    {
        const int line = all.get(seg).getLine();
        if (line < 0 || line >= outlined.size() || !outlined.get(line))
        {
            continue;
        }
        segs.add(seg);
        addSector(map.getLineSegmentFrontSector(seg));
        addSector(map.getLineSegmentBackSector(seg));
    }
}

void OpenGL4DoomWallOutlineRenderer::addSector(int sector)
{
    if (sector < 0)
    {
        return;
    }
    for (int i = 0; i < sectors.size(); i++)
    {
        if (sectors.get(i) == sector)
        {
            return;
        }
    }
    sectors.add(sector);
    versions.add(-1);
}

bool OpenGL4DoomWallOutlineRenderer::changed() const
{
    for (int i = 0; i < sectors.size(); i++)
    {
        if (state.getVersion(sectors.get(i)) != versions.get(i))
        {
            return true;
        }
    }
    return false;
}

void OpenGL4DoomWallOutlineRenderer::build()
{
    for (int i = 0; i < sectors.size(); i++)
    {
        versions.set(i, state.getVersion(sectors.get(i)));
    }
    positions.clear();
    colors.clear();
    const DoomMapSurfaces surfaces(map, media, state, polygons, java::ArrayList<int>(), segs);
    for (int i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        const java::ArrayList<Vector3Dd> &vertices = surfaces.getSurface(i).getVertices();
        for (int j = 0; j < vertices.size(); j++)
        {
            const Vector3Dd ends[] = { vertices.get(j), vertices.get((j + 1) % vertices.size()) };
            for (int k = 0; k < 2; k++)
            {
                positions.add(static_cast<float>(ends[k].x()));
                positions.add(static_cast<float>(ends[k].y()));
                positions.add(static_cast<float>(ends[k].z()));
                colors.add(static_cast<float>(color.r()));
                colors.add(static_cast<float>(color.g()));
                colors.add(static_cast<float>(color.b()));
            }
        }
    }
    built = true;
}

void OpenGL4DoomWallOutlineRenderer::drawElements(Camera *camera, const RendererConfiguration *)
{
    if (camera == nullptr || segs.size() == 0)
    {
        return;
    }
    if (!built || changed())
    {
        build();
    }
    if (positions.size() > 0)
    {
        OpenGL4LineRenderer::drawLines(camera->calculateProjectionMatrix(), positions, colors, LINE_WIDTH,
                                       DEPTH_BIAS);
    }
}

void OpenGL4DoomWallOutlineRenderer::releaseElements()
{
}
