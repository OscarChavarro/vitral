#include "vsdk/toolkit/common/VSDK.h"
#include <math.h>
#include <stdio.h>

#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/Arrow.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ArrowRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1RendererConfigurationStateSelector.h"
#include "vsdk/toolkit/common/dataStructures/ArrayListStorage.h"

const int OpenGL1ArrowRenderer::SLICES = 16;
unsigned int OpenGL1ArrowRenderer::displayListId = 0;
int OpenGL1ArrowRenderer::vertexCount = 0;
BOOLEAN OpenGL1ArrowRenderer::initialized = FALSE;

void OpenGL1ArrowRenderer::draw(
    const Arrow* arrow,
    const Matrix4x4d& modelMatrix,
    const Matrix4x4d& projection,
    const Camera* camera,
    const ArrayList<Light*>& lights,
    const SimpleMaterial* material,
    const RendererConfiguration* quality)
{
    if ( arrow == 0 || camera == 0 || material == 0 || quality == 0 || lights.size() == 0 ) {
        return;
    }
    if ( !ensureMesh(arrow) ) {
        return;
    }

    // Always Gouraud shaded, as the gouraudTexture GLSL program used by
    // the OpenGL 4 port
    RendererConfiguration gouraud;
    gouraud.setShadingType(RendererConfiguration::SHADING_TYPE_GOURAUD);
    gouraud.setTexture(FALSE);
    gouraud.setBumpMap(FALSE);
    OpenGL1RendererConfigurationStateSelector::activateState(
        camera, projection, modelMatrix, lights, *material, &gouraud, 0);

    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.0f, 1.0f);
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    glCallList(displayListId);

    glDisable(GL_POLYGON_OFFSET_FILL);
    glDisable(GL_CULL_FACE);
    OpenGL1RendererConfigurationStateSelector::deactivateState();
    (void)quality;
}

void OpenGL1ArrowRenderer::dispose()
{
    if ( displayListId != 0 ) { glDeleteLists(displayListId, 1); displayListId = 0; }
    vertexCount = 0;
    initialized = FALSE;
}

BOOLEAN OpenGL1ArrowRenderer::ensureMesh(const Arrow* arrow)
{
    if ( initialized ) {
        return TRUE;
    }
    TriangleArrayBuilder::TriangleArrays* mesh =
        GeometryTessellator::tessellateArrow(arrow, SLICES, FALSE);
    uploadMesh(*mesh);
    delete mesh;
    initialized = TRUE;
    return TRUE;
}

/**
Compiles the arrow in a display list, from client side vertex arrays.
*/
void OpenGL1ArrowRenderer::uploadMesh(
    const TriangleArrayBuilder::TriangleArrays& mesh)
{
    displayListId = glGenLists(1);
    glNewList(displayListId, GL_COMPILE);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glVertexPointer(3, GL_FLOAT, 0, ArrayListStorage<float>::data(mesh.getPositions()));
    glNormalPointer(GL_FLOAT, 0, ArrayListStorage<float>::data(mesh.getNormals()));
    glTexCoordPointer(2, GL_FLOAT, 0, ArrayListStorage<float>::data(mesh.getUvs()));
    glDrawArrays(GL_TRIANGLES, 0, mesh.getVertexCount());
    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glEndList();

    vertexCount = mesh.getVertexCount();
}
