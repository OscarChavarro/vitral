#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LightRenderer.h"
#include "vsdk/toolkit/render/opengl4/surface/OpenGL4Md2MeshRenderer.h"
#include "model/DebuggerModel.h"
#include "render/Jogl4DebuggerRenderer.h"
#include "render/Jogl4Md2ViewerSelectionRenderer.h"

Jogl4DebuggerRenderer::Jogl4DebuggerRenderer(DebuggerModel* model,
    LabelImageProvider* labels)
    : model(model), hudRenderer(model, labels)
{
}

void Jogl4DebuggerRenderer::init()
{
    OpenGL4Md2MeshRenderer::initGL(model->md2Mesh);
    hudRenderer.init();
}

void Jogl4DebuggerRenderer::display()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(0.5f, 0.5f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glClear(GL_DEPTH_BUFFER_BIT);
    Md2ViewerSelection* selection = model->selection;
    Md2ViewerSelectionGeometry* geometry = selection == nullptr ? nullptr :
        Md2ViewerSelectionGeometry::build(model->md2Mesh, *selection);
    if ( !model->lights.isEmpty() && model->md2Mesh->getNumFrames() > 0 ) {
        if ( geometry != nullptr ) {
            Jogl4Md2ViewerSelectionRenderer::drawUnderlay(&model->camera,
                *geometry);
            Jogl4Md2ViewerSelectionRenderer::beginTranslucentSurface();
        }
        OpenGL4Md2MeshRenderer::draw(
            model->md2Mesh,
            &model->camera,
            model->lights.get(0),
            &model->qualitySelection,
            model->x);
        if ( geometry != nullptr ) {
            Jogl4Md2ViewerSelectionRenderer::endTranslucentSurface();
            Jogl4Md2ViewerSelectionRenderer::draw(&model->camera, *geometry);
        }

        for ( long i = 0; i < model->lights.size(); i++ ) {
            Light* light = model->lights.get(i);
            if ( light != nullptr ) {
                OpenGL4LightRenderer::draw(light, &model->camera,
                    LightGizmoStyle::OMNI_BILLBOARD);
            }
        }
    }
    hudRenderer.draw(geometry);
    delete geometry;
}

void Jogl4DebuggerRenderer::reshape(int width, int height)
{
    glViewport(0, 0, width, height);
    model->camera.updateViewportResize(width, height);
    hudRenderer.updateViewportSize(width, height);
}

void Jogl4DebuggerRenderer::dispose()
{
    OpenGL4Md2MeshRenderer::dispose();
    hudRenderer.dispose();
}
