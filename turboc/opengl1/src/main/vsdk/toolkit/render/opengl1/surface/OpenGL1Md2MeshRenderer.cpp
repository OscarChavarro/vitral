#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/render/Md2FrameBuilder.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RendererConfigurationStateSelector.h"
#include "vsdk/toolkit/render/opengl1/surface/OpenGL1Md2MeshRenderer.h"

static const float SURFACE_POLYGON_OFFSET_FACTOR = 1.0f;
static const float SURFACE_POLYGON_OFFSET_UNITS = 1.0f;
static const float LINE_POLYGON_OFFSET_FACTOR = -1.0f;
static const float LINE_POLYGON_OFFSET_UNITS = -1.0f;

/// The skin whose texture is loaded (not owned), and its texture
static Image *textureOwner = NULL;
static int textureId = 0;

static int
updateTexture(Md2Mesh *md2Mesh)
{
    Image *current;

    if ( md2Mesh->getSkins().size() == 0 || md2Mesh->getSkins().get(0) == NULL ) {
        textureOwner = NULL;
        textureId = 0;
        return 0;
    }
    current = md2Mesh->getSkins().get(0);
    if ( current != textureOwner ) {
        textureOwner = current;
        textureId = OpenGL1ImageRenderer::activate(current);
    }
    return textureId;
}

static void
enableArrays(const Md2FrameBuilder::Frame *frame, BOOLEAN withNormalsAndUvs)
{
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, ArrayListStorage<float>::data(frame->getPositions()));
    if ( withNormalsAndUvs ) {
        glEnableClientState(GL_NORMAL_ARRAY);
        glNormalPointer(GL_FLOAT, 0, ArrayListStorage<float>::data(frame->getNormals()));
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
        glTexCoordPointer(2, GL_FLOAT, 0, ArrayListStorage<float>::data(frame->getUvs()));
    }
}

static void
disableArrays()
{
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
}

void
OpenGL1Md2MeshRenderer::draw(Md2Mesh *md2Mesh, Camera *camera, Light *light,
                             const RendererConfiguration *quality, double xTranslation)
{
    Md2FrameBuilder::Frame *frame;
    ArrayList<Light*> lights;
    SimpleMaterial material;
    Matrix4x4d model;
    Matrix4x4d viewProjection;
    Matrix4x4d modelViewProjection;
    int texture;

    if ( md2Mesh == NULL || camera == NULL || light == NULL || quality == NULL ) {
        return;
    }
    frame = Md2FrameBuilder::buildFrame(md2Mesh);
    if ( frame == NULL ) {
        return;
    }
    if ( frame->getVertexCount() == 0 ) {
        delete frame;
        return;
    }
    texture = updateTexture(md2Mesh);
    lights.add(light);
    material = material.withAmbient(ColorRgb(0.2, 0.2, 0.2));
    material = material.withDiffuse(ColorRgb(0.8, 0.8, 0.8));
    material = material.withSpecular(ColorRgb(1.0, 1.0, 1.0));
    material = material.withPhongExponent(32.0);
    model = model.translation(xTranslation, 0.0, 0.0);
    viewProjection = camera->calculateProjectionMatrix();
    modelViewProjection = viewProjection.multiply(model);

    if ( quality->isSurfacesSet() ) {
        OpenGL1RendererConfigurationStateSelector::activateState(
            camera, viewProjection, model, lights, material, quality, texture);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glDepthFunc(GL_LESS);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(SURFACE_POLYGON_OFFSET_FACTOR, SURFACE_POLYGON_OFFSET_UNITS);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        enableArrays(frame, TRUE);
        glDrawArrays(GL_TRIANGLES, 0, frame->getVertexCount());
        disableArrays();
        glDisable(GL_POLYGON_OFFSET_FILL);
        OpenGL1RendererConfigurationStateSelector::deactivateState();
    }

    if ( quality->isWiresSet() ) {
        OpenGL1RendererConfigurationStateSelector::activateConstantState(
            modelViewProjection, 1.0f, 1.0f, 1.0f);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_POLYGON_OFFSET_LINE);
        glPolygonOffset(LINE_POLYGON_OFFSET_FACTOR, LINE_POLYGON_OFFSET_UNITS);
        glDisable(GL_CULL_FACE);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(1.0f);
        enableArrays(frame, FALSE);
        glDrawArrays(GL_TRIANGLES, 0, frame->getVertexCount());
        disableArrays();
        glDisable(GL_POLYGON_OFFSET_LINE);
        OpenGL1RendererConfigurationStateSelector::deactivateState();
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    if ( quality->isPointsSet() ) {
        OpenGL1RendererConfigurationStateSelector::activateConstantState(
            modelViewProjection, 1.0f, 0.0f, 0.0f);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_LEQUAL);
        glDisable(GL_CULL_FACE);
        glPointSize(4.0f);
        enableArrays(frame, FALSE);
        glDrawArrays(GL_POINTS, 0, frame->getVertexCount());
        disableArrays();
        OpenGL1RendererConfigurationStateSelector::deactivateState();
    }

    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glBindTexture(GL_TEXTURE_2D, 0);
    delete frame;
}

void
OpenGL1Md2MeshRenderer::dispose()
{
    if ( textureOwner != NULL ) {
        OpenGL1ImageRenderer::unload(textureOwner);
        textureOwner = NULL;
        textureId = 0;
    }
}
