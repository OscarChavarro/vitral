#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/gui/gizmo/RayGizmo.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSet.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4CameraRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LightRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ViewportWindow.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4Gizmo3DDrawListRenderer.h"
#include "vsdk/toolkit/render/opengl4/gizmo/OpenGL4RayGizmoRenderer.h"
#include "model/SolidTextureModel.h"
#include "render/Jogl4DebuggerRenderer.h"

Jogl4DebuggerRenderer::Jogl4DebuggerRenderer(
    SolidTextureModel* model, LabelImageProvider* labelImageProvider)
    : model(model), solidTextureRenderer("../../../../etc/glslShaders")
{
    viewportSet = new ViewportSet();
    viewport = new Viewport();
    viewport->setBorder(0);
    viewportSet->addViewport(viewport);
    viewportWindow = new OpenGL4ViewportWindow(viewportSet, viewport, labelImageProvider);
}

Jogl4DebuggerRenderer::~Jogl4DebuggerRenderer()
{
    delete viewportWindow;
    delete viewportSet;
}

ViewportSet* Jogl4DebuggerRenderer::getViewportSet()
{
    return viewportSet;
}

bool Jogl4DebuggerRenderer::init()
{
    return true;
}

void Jogl4DebuggerRenderer::display()
{
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glDisable(GL_CULL_FACE);
    glClearColor(0.5f, 0.5f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    acquireGizmoSnapshots();
    InfinitePlane clippingPlane = model->getInfinitePlaneGizmo()->getPlane();
    InfinitePlane* clippingPlanePtr =
        model->getInfinitePlaneGizmo()->isVisible() ? &clippingPlane : 0;
    if ( model->getOperationMode() == OperationMode::MESH_MODEL ) {
        drawMeshModel(clippingPlanePtr);
    }
    else {
        planesRenderer.draw(model->getTexture2DStack(), model->getCamera(),
                            clippingPlanePtr);
    }
    drawGizmos();
}

void Jogl4DebuggerRenderer::reshape(int width, int height)
{
    glViewport(0, 0, width, height);
    model->getCamera()->updateViewportResize(width, height);
    viewportSet->resize(width, height);
}

void Jogl4DebuggerRenderer::dispose()
{
    OpenGL4RendererConfigurationShaderSelector::dispose();
    OpenGL4CameraRenderer::dispose();
    OpenGL4RayGizmoRenderer::dispose();
    OpenGL4Gizmo3DDrawListRenderer::dispose();
    planesRenderer.dispose();
    solidTextureRenderer.dispose();
    viewportWindow->disposeGlResources();
    OpenGL4LightRenderer::dispose();
    OpenGL4ImageRenderer::dispose();
}

void Jogl4DebuggerRenderer::drawMeshModel(InfinitePlane* clippingPlane)
{
    java::ArrayList<Light*>& activeLights = model->getLights();
    if ( activeLights.size() == 0 ) return;
    solidTextureRenderer.draw(
        model->getScene(), model->getCamera(), activeLights,
        model->getSolidTextureVolumeRgb8(), model->getSolidTextureSize(),
        model->getSolidTextureRevision(), clippingPlane,
        model->getQualitySelection());
    for ( long i = 0; i < activeLights.size(); i++ ) {
        if ( activeLights.get(i) != 0 ) {
            OpenGL4LightRenderer::draw(
                activeLights.get(i), model->getCamera(),
                LightGizmoStyle::OMNI_BILLBOARD);
        }
    }
}

void Jogl4DebuggerRenderer::drawGizmos()
{
    java::ArrayList<Light*>& activeLights = model->getLights();
    RayGizmo* rayGizmo = model->getRayGizmo();
    OpenGL4RayGizmoRenderer::draw(rayGizmo, model->getCamera(), activeLights);
    if ( rayGizmo->isVisible() ) {
        viewportWindow->drawInputGizmo(rayGizmo->getInputGizmo());
    }

    OpenGL4Gizmo3DDrawListRenderer::drawInfinitePlaneGizmo(
        model->getInfinitePlaneGizmo(), model->getCamera());
}

void Jogl4DebuggerRenderer::acquireGizmoSnapshots()
{
    model->getRayGizmo()->acquireSnapshot();
    model->getInfinitePlaneGizmo()->acquireSnapshot();
}
