#ifndef __DOOM_EXAMPLE_DOOM_MAP_SCENE__
#define __DOOM_EXAMPLE_DOOM_MAP_SCENE__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapThing.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/media/doom/DoomMapMedia.h"
#include "vsdk/toolkit/media/doom/DoomSkyFaces.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4CubemapBackgroundRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomRenderer.h"

class Camera;
class RendererConfiguration;

/**
A map that the viewer shows: the map and its things, its state, which does
not change (the doors stay closed and the lifts up: there is no game), and
what is drawn of it, as a chain of renderers: its sky, a `CubemapBackground`
made from the sky texture (`DoomSkyFaces`), and then its surfaces with their
images (`OpenGL4DoomRenderer`, a chain of the walls, the floors and the
ceilings, none of them movable nor outlined).
*/
class DoomMapScene {
  private:
    /**
    A list of flags, all of them false
    */
    static java::ArrayList<bool> noneOf(long count);

  public:
    /// The size of each face of the sky, in texels: a quarter of a turn of the sky texture
    static const int SKY_FACE_SIZE = 256;

    /**
    @param media the images of the map, taken by the scene
    @param camera the camera of the background, not owned
    */
    DoomMapScene(const DoomMap &map, const java::ArrayList<DoomMapThing> &things, DoomMapMedia *media,
                 Camera *camera);
    ~DoomMapScene();

    const DoomMap &getMap() const;
    const java::ArrayList<DoomMapThing> &getThings() const;
    const DoomMapMedia &getMedia() const;
    const OpenGL4DoomRenderer &getRenderer() const;
    OpenGL4DoomRenderer &getRenderer();

    /**
    Draws the sky and then the map. PRE: an OpenGL 4 context is current.
    */
    void draw(Camera *camera, const RendererConfiguration *quality);
    /**
    The surfaces that the renderer draws, made again each time
    */
    DoomMapSurfaces createSurfaces() const;
    /**
    Draws the map alone, over what is behind it. PRE: an OpenGL 4 context is current.
    */
    void drawWithoutSky(Camera *camera, const RendererConfiguration *quality);
    /**
    Releases the GPU copies of what was drawn. PRE: the OpenGL context that drew it is current.
    */
    void dispose();

  private:
    DoomMap map;
    java::ArrayList<DoomMapThing> things;
    DoomMapMedia* media;
    DoomMapDynamicState state;
    OpenGL4DoomRenderer renderer;
    DoomSkyFaces skyFaces;
    CubemapBackground background;
    OpenGL4CubemapBackgroundRenderer backgroundRenderer;

    DoomMapScene(const DoomMapScene& other);
    DoomMapScene& operator=(const DoomMapScene& other);
};

inline const DoomMap &DoomMapScene::getMap() const
{
    return map;
}

inline const java::ArrayList<DoomMapThing> &DoomMapScene::getThings() const
{
    return things;
}

inline const DoomMapMedia &DoomMapScene::getMedia() const
{
    return *media;
}

inline const OpenGL4DoomRenderer &DoomMapScene::getRenderer() const
{
    return renderer;
}

inline OpenGL4DoomRenderer &DoomMapScene::getRenderer()
{
    return renderer;
}

#endif
