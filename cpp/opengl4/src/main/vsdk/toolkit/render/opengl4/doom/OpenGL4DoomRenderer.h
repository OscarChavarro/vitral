#ifndef __OPENGL4_DOOM_RENDERER__
#define __OPENGL4_DOOM_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomBspLeafPolygons.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomCeilingRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomFloorRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallOutlineRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomWallRenderer.h"

class DoomMap;
class DoomMapMedia;
class DoomMapDynamicState;

/**
Draws a map of the Doom engine with the OpenGL 4 renderers of VITRAL: the
surfaces of DoomMapSurfaces (floors, ceilings and the parts of the walls,
with the images placed as the engine places them), as a state of the map
(DoomMapDynamicState) says they are now. The x and y of the map are those of the
world and its heights are z, in map units.

It is a link of a chain of renderers (OpenGL4ChainedRenderer) that is a
chain itself: the walls (OpenGL4DoomWallRenderer), then the floors
(OpenGL4DoomFloorRenderer), the ceilings (OpenGL4DoomCeilingRenderer), which
share the images of the map (OpenGL4DoomImageRenderer), and last the outlines
of the walls of some lines (OpenGL4DoomWallOutlineRenderer), always drawn. From above, the
floors show through the ceilings, as the backs of the surfaces are not drawn.
Release its GPU copies (release, through the chain) with the OpenGL context
current before deleting it.
*/
class OpenGL4DoomRenderer : public OpenGL4ChainedRenderer
{
  private:
    DoomBspLeafPolygons polygons;
    OpenGL4DoomImageRenderer images;
    // The links, from the last one
    OpenGL4DoomWallOutlineRenderer outlines;
    OpenGL4DoomCeilingRenderer ceilings;
    OpenGL4DoomFloorRenderer floors;
    OpenGL4DoomWallRenderer walls;
    Vector3Dd minimum;
    Vector3Dd maximum;

    void measure(const DoomMap &map);

  protected:
    void drawElements(Camera *camera, const RendererConfiguration *quality) override;
    void releaseElements() override;

  public:
    // The color of the outlines of the walls
    static const ColorRgb OUTLINE_COLOR;

    /**
    The renderer of a map, its media and a state of it, which must outlive
    it, with a mesh group of its own for each sector that may move
    (the flags of movable, as the specials of a game say) and the outlines of
    the walls of the lines whose flag is true (as the secret doors of a game), followed by
    a next link (or null)
    */
    OpenGL4DoomRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                        const java::ArrayList<bool> &movable, const java::ArrayList<bool> &outlined,
                        OpenGL4ChainedRenderer *inNext);

    const Vector3Dd &getMinimum() const;
    const Vector3Dd &getMaximum() const;
    /**
    Draws the animated images and the walls that scroll as they are at a tic, from 0
    */
    void setAnimationTic(int tic);
    /**
    Whether some wall scrolls, so that each tic is drawn in another way
    */
    bool hasScrollingWalls() const;
    OpenGL4DoomImageRenderer &getImages();
    int getTriangleCount() const;
    /**
    Releases the GPU copies of the images, the meshes kept by VITRAL (as the ones of the sky) and the programs
    shared by all the renderers. PRE: the OpenGL context that drew them is current.
    */
    static void dispose();
};

/**
The corners of the box of the vertices of the map, from the lowest floor to the highest ceiling, as it started
*/
inline const Vector3Dd &OpenGL4DoomRenderer::getMinimum() const
{
    return minimum;
}

inline const Vector3Dd &OpenGL4DoomRenderer::getMaximum() const
{
    return maximum;
}

inline OpenGL4DoomImageRenderer &OpenGL4DoomRenderer::getImages()
{
    return images;
}

#endif
