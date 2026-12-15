#include "viewer/DoomMapScene.h"


ArrayList<BOOLEAN> DoomMapScene::noneOf(long count)
{
    ArrayList<BOOLEAN> flags;
    for (long i = 0; i < count; i++)
    {
        flags.add(FALSE);
    }
    return flags;
}

DoomMapScene::DoomMapScene(const DoomMap &inMap, const ArrayList<DoomMapThing> &inThings,
                           DoomMapMedia *inMedia, Camera *camera)
    : map(inMap), things(inThings), media(inMedia), state(map),
      renderer(map, *inMedia, state, noneOf(inMap.getSectors().size()), noneOf(inMap.getLines().size()), NULL),
      skyFaces(inMedia->getSky(), inMedia->getPalette(), SKY_FACE_SIZE),
      background(camera, skyFaces.getFace(DoomSkyFaces::FRONT),
                 skyFaces.getFace(DoomSkyFaces::RIGHT), skyFaces.getFace(DoomSkyFaces::BACK),
                 skyFaces.getFace(DoomSkyFaces::LEFT), skyFaces.getFace(DoomSkyFaces::DOWN),
                 skyFaces.getFace(DoomSkyFaces::UP)),
      backgroundRenderer(background, &renderer)
{
}

DoomMapScene::~DoomMapScene()
{
    delete media;
}

/**
The sky is the first link of the chain of renderers, and the map the next one
*/
void DoomMapScene::draw(Camera* camera, const RendererConfiguration* quality)
{
    backgroundRenderer.draw(camera, quality);
}

DoomMapSurfaces DoomMapScene::createSurfaces() const
{
    return DoomMapSurfaces(map, *media);
}

void DoomMapScene::drawWithoutSky(Camera* camera, const RendererConfiguration* quality)
{
    renderer.draw(camera, quality);
}

void DoomMapScene::dispose()
{
    backgroundRenderer.release();
    OpenGL1DoomRenderer::dispose();
}
