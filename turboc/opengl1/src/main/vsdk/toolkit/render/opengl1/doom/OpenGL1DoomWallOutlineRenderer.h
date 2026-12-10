#ifndef __OPENGL1_DOOM_OUTLINE_RENDER__
#define __OPENGL1_DOOM_OUTLINE_RENDER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.h"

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
class OpenGL1DoomWallOutlineRenderer : public OpenGL1ChainedRenderer
{
  public:
    // The width of the outlines, in pixels
    static const float LINE_WIDTH;
    // How much nearer than the walls the outlines are drawn, in normalized device coordinates
    static const float DEPTH_BIAS;

  private:
    const DoomMap &map;
    const DoomMapMedia &media;
    const DoomMapDynamicState &state;
    const DoomBspLeafPolygons &polygons;
    ColorRgb color;
    // The segs of the lines, and the sectors on their sides with their versions when the outlines were made
    ArrayList<long> segs;
    ArrayList<long> sectors;
    ArrayList<long> versions;
    BOOLEAN built;
    // x, y and z of the ends of each edge, and r, g and b of each end
    ArrayList<float> positions;
    ArrayList<float> colors;

    void addSector(long sector);
    BOOLEAN changed() const;
    /**
    Makes the outlines of the walls as the state says they are now
    */
    void build();

  protected:
    void drawElements(Camera *camera, const RendererConfiguration *quality);
    /**
    Nothing: OpenGL1LineRenderer keeps no copy of the outlines, and its buffers go with
    OpenGL1DoomRenderer::dispose
    */
    void releaseElements();

  public:
    /**
    The outlines of the lines whose flag is true (an element for each line of the map). The map, its media,
    its state and its polygons must outlive it.
    */
    OpenGL1DoomWallOutlineRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                   const DoomMapDynamicState &inState, const DoomBspLeafPolygons &inPolygons,
                                   const ArrayList<BOOLEAN> &outlined, const ColorRgb &inColor,
                                   OpenGL1ChainedRenderer *inNext);
};

#endif
