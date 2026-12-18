#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "vsdk/toolkit/render/opengl1/OpenGL1MediaPlayerBarRenderer.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/gui/media/MediaPlayerBar.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/MediaPlayerBarPainter.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"

OpenGL1MediaPlayerBarRenderer::OpenGL1MediaPlayerBarRenderer(LabelImageProvider* provider)
    : textRenderer(provider), list()
{
}

void OpenGL1MediaPlayerBarRenderer::draw(const MediaPlayerBar& bar, int surfaceWidth, int surfaceHeight)
{
    GLint viewport[4];
    const GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
    const GLboolean depthTestWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const ArrayList<SimpleBody*> bodies = bar.getVisibleBodies();
    ArrayList<Light*> lights;
    long i;

    list.clear();
    MediaPlayerBarPainter::paint(&list, bar, *textRenderer.getLabelImageCache());
    textRenderer.draw(list, 0, 0, surfaceWidth, surfaceHeight, 0, 0);

    glGetIntegerv(GL_VIEWPORT, viewport);
    glViewport(bar.getPanelX(), bar.getViewportY(), bar.getPanelWidth(), bar.getPanelHeight());
    glEnable(GL_SCISSOR_TEST);
    glScissor(bar.getPanelX(), bar.getViewportY(), bar.getPanelWidth(), bar.getPanelHeight());
    glClear(GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    lights.add(bar.getLight());
    for ( i = 0; i < bodies.size(); i++ ) {
        const SimpleBody* body = bodies.get(i);
        OpenGL1GeometryRenderer::draw(body->getGeometry(), bar.getCamera(), &lights, body->getMaterial(),
            &bar.getQuality(), NULL, NULL, body->getTransformationMatrix());
    }

    if ( !depthTestWasEnabled ) {
        glDisable(GL_DEPTH_TEST);
    }
    if ( !scissorWasEnabled ) {
        glDisable(GL_SCISSOR_TEST);
    }
    glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
}

void OpenGL1MediaPlayerBarRenderer::disposeGlResources()
{
    textRenderer.disposeGlResources();
}
