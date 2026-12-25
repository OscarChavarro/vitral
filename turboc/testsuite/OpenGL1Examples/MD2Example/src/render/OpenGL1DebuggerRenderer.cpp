#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1LightRenderer.h"
#include "vsdk/toolkit/render/opengl1/surface/OpenGL1Md2MeshRenderer.h"
#include "model/DebuggerModel.h"
#include "render/OpenGL1DebuggerRenderer.h"
#include "render/OpenGL1Md2ViewerSelectionRenderer.h"

OpenGL1DebuggerRenderer::OpenGL1DebuggerRenderer(DebuggerModel *inModel,
                                                 LabelImageProvider *provider):
    model(inModel), hudRenderer(inModel, provider)
{
}

void
OpenGL1DebuggerRenderer::display()
{
    Md2Mesh *mesh = model->getMd2Mesh();
    Md2ViewerSelectionGeometry *geometry = NULL;
    long i;

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.5f, 0.5f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if ( model->getSelection() != NULL ) {
        geometry = Md2ViewerSelectionGeometry::build(mesh, *model->getSelection());
    }
    if ( model->lights.size() > 0 && mesh->getNumFrames() > 0 ) {
        if ( geometry != NULL ) {
            OpenGL1Md2ViewerSelectionRenderer::drawUnderlay(&model->camera, geometry);
            OpenGL1Md2ViewerSelectionRenderer::beginTranslucentSurface();
        }
        OpenGL1Md2MeshRenderer::draw(mesh, &model->camera, model->lights.get(0),
                                     &model->qualitySelection, model->x);
        if ( geometry != NULL ) {
            OpenGL1Md2ViewerSelectionRenderer::endTranslucentSurface();
            OpenGL1Md2ViewerSelectionRenderer::draw(&model->camera, geometry);
        }
        for ( i = 0; i < model->lights.size(); i++ ) {
            if ( model->lights.get(i) != NULL ) {
                OpenGL1LightRenderer::draw(model->lights.get(i), &model->camera,
                                           LightGizmoStyle::OMNI_BILLBOARD);
            }
        }
    }
    hudRenderer.draw(geometry);
    delete geometry;
}

void
OpenGL1DebuggerRenderer::reshape(int width, int height)
{
    glViewport(0, 0, width, height);
    model->camera.updateViewportResize(width, height);
    hudRenderer.updateViewportSize(width, height);
}

void
OpenGL1DebuggerRenderer::dispose()
{
    OpenGL1Md2MeshRenderer::dispose();
    OpenGL1LightRenderer::dispose();
    hudRenderer.dispose();
}
