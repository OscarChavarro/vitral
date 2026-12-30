#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LineRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomWallOutlineRenderer.h"

const float OpenGL1DoomWallOutlineRenderer::LINE_WIDTH = 2.0f;
const float OpenGL1DoomWallOutlineRenderer::DEPTH_BIAS = -1.0e-4f;


OpenGL1DoomWallOutlineRenderer::OpenGL1DoomWallOutlineRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                               const DoomMapDynamicState &inState,
                                                               const DoomBspLeafPolygons &inPolygons,
                                                               const ArrayList<BOOLEAN> &outlined,
                                                               const ColorRgb &inColor,
                                                               OpenGL1ChainedRenderer *inNext)
    : OpenGL1ChainedRenderer(inNext), map(inMap), media(inMedia), state(inState), polygons(inPolygons),
      color(inColor), segs(), sectors(), versions(), built(FALSE), positions(), colors()
{
    const ArrayList<DoomBspLineSegment> &all = map.getLineSegments();
    for (long seg = 0; seg < all.size(); seg++)
    {
        const long line = all.get(seg).getLine();
        if (line < 0 || line >= outlined.size() || !outlined.get(line))
        {
            continue;
        }
        segs.add(seg);
        addSector(map.getLineSegmentFrontSector(seg));
        addSector(map.getLineSegmentBackSector(seg));
    }
}

void OpenGL1DoomWallOutlineRenderer::addSector(long sector)
{
    if (sector < 0)
    {
        return;
    }
    for (long i = 0; i < sectors.size(); i++)
    {
        if (sectors.get(i) == sector)
        {
            return;
        }
    }
    sectors.add(sector);
    versions.add(-1);
}

BOOLEAN OpenGL1DoomWallOutlineRenderer::changed() const
{
    for (long i = 0; i < sectors.size(); i++)
    {
        if (state.getVersion(sectors.get(i)) != versions.get(i))
        {
            return TRUE;
        }
    }
    return FALSE;
}

void OpenGL1DoomWallOutlineRenderer::build()
{
    long i;
    for (i = 0; i < sectors.size(); i++)
    {
        versions.set(i, state.getVersion(sectors.get(i)));
    }
    positions.clear();
    colors.clear();
    const DoomMapSurfaces surfaces(map, media, state, polygons, ArrayList<long>(), segs);
    for (i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        const ArrayList<Vector3Dd> &vertices = surfaces.getSurface(i).getVertices();
        for (long j = 0; j < vertices.size(); j++)
        {
            const Vector3Dd ends[] = { vertices.get(j), vertices.get((j + 1) % vertices.size()) };
            for (long k = 0; k < 2; k++)
            {
                positions.add(((float)(ends[k].x())));
                positions.add(((float)(ends[k].y())));
                positions.add(((float)(ends[k].z())));
                colors.add(((float)(color.r())));
                colors.add(((float)(color.g())));
                colors.add(((float)(color.b())));
            }
        }
    }
    built = TRUE;
}

void OpenGL1DoomWallOutlineRenderer::drawElements(Camera *camera, const RendererConfiguration *)
{
    if (camera == NULL || segs.size() == 0)
    {
        return;
    }
    if (!built || changed())
    {
        build();
    }
    if (positions.size() > 0)
    {
        OpenGL1LineRenderer::drawLines(camera->calculateProjectionMatrix(), positions, colors, LINE_WIDTH,
                                       DEPTH_BIAS);
    }
}

void OpenGL1DoomWallOutlineRenderer::releaseElements()
{
}
