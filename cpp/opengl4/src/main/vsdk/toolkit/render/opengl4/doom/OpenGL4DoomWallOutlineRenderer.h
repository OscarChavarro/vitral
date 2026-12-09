#ifndef __OPENGL4_DOOM_WALL_OUTLINE_RENDERER__
#define __OPENGL4_DOOM_WALL_OUTLINE_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.h"

class DoomMap;
class DoomMapMedia;
class DoomMapDynamicState;
class DoomBspLeafPolygons;

/**
A link of the chain of renderers of a map of the Doom engine that draws, in
a color, the outlines of the walls of some lines (the edges of the parts that
DoomMapSurfaces makes of their segs), over the walls and whatever the
configuration says: with or without the textures, the wires or the surfaces.
The outlines follow the state of the map (DoomMapDynamicState): they are made again
when a sector on a side of the lines changes, as a door that opens.
*/
class OpenGL4DoomWallOutlineRenderer : public OpenGL4ChainedRenderer
{
  public:
    // The width of the outlines, in pixels
    static constexpr float LINE_WIDTH = 2.0f;
    // How much nearer than the walls the outlines are drawn, in normalized device coordinates
    static constexpr float DEPTH_BIAS = -1.0e-4f;

  private:
    const DoomMap &map;
    const DoomMapMedia &media;
    const DoomMapDynamicState &state;
    const DoomBspLeafPolygons &polygons;
    ColorRgb color;
    // The segs of the lines, and the sectors on their sides with their versions when the outlines were made
    java::ArrayList<int> segs;
    java::ArrayList<int> sectors;
    java::ArrayList<int> versions;
    bool built;
    // x, y and z of the ends of each edge, and r, g and b of each end
    java::ArrayList<float> positions;
    java::ArrayList<float> colors;

    void addSector(int sector);
    bool changed() const;
    /**
    Makes the outlines of the walls as the state says they are now
    */
    void build();

  protected:
    void drawElements(Camera *camera, const RendererConfiguration *quality) override;
    /**
    Nothing: OpenGL4LineRenderer keeps no copy of the outlines, and its buffers go with
    OpenGL4DoomRenderer::dispose
    */
    void releaseElements() override;

  public:
    /**
    The outlines of the lines whose flag is true (an element for each line of the map). The map, its media,
    its state and its polygons must outlive it.
    */
    OpenGL4DoomWallOutlineRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                   const DoomMapDynamicState &inState, const DoomBspLeafPolygons &inPolygons,
                                   const java::ArrayList<bool> &outlined, const ColorRgb &inColor,
                                   OpenGL4ChainedRenderer *inNext);
};

#endif
