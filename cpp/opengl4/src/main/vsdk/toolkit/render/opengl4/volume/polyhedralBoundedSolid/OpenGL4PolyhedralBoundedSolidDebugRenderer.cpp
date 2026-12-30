#include <glad/gl.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.h"
#include "vsdk/toolkit/render/gizmo/Gizmo3DDrawList.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4LineRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RendererConfigurationShaderSelector.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4SimpleMaterialRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidDebugRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/polyhedralBoundedSolid/OpenGL4PolyhedralBoundedSolidRenderer.h"

/**
Draws the overlays asked for by a configuration (see
`PolyhedralBoundedSolidDebugPainter::paint`).
*/
void OpenGL4PolyhedralBoundedSolidDebugRenderer::drawDebugOverlays(
    PolyhedralBoundedSolid* solid, Camera* /*camera*/,
    const RendererConfiguration* quality,
    const Matrix4x4d& modelViewProjection)
{
    if ( solid == nullptr || quality == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    PolyhedralBoundedSolidDebugPainter::paint(&list, solid, quality);
    OpenGL4LineRenderer::drawLineList(modelViewProjection, list);
}

/**
Draws the half edges of a face, or of all of them (see
`PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries`).
*/
void OpenGL4PolyhedralBoundedSolidDebugRenderer::drawDebugFaceBoundary(
    PolyhedralBoundedSolid* solid, int faceIndex,
    const Matrix4x4d& modelViewProjection)
{
    if ( solid == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    PolyhedralBoundedSolidDebugPainter::paintFaceBoundaries(&list, solid,
        faceIndex);
    OpenGL4LineRenderer::drawLineList(modelViewProjection, list);
}

void OpenGL4PolyhedralBoundedSolidDebugRenderer::drawDebugFace(
    PolyhedralBoundedSolid* solid, int faceIndex,
    const Matrix4x4d& modelMatrix, const Matrix4x4d& modelViewProjection,
    Camera* camera)
{
    if ( solid == nullptr || faceIndex < 0 ) {
        return;
    }

    OpenGL4PolyhedralBoundedSolidRenderer::ensureInitialized();

    Matrix4x4d modelViewITLocal = modelMatrix.invert().transpose();
    SimpleMaterial material = OpenGL4SimpleMaterialRenderer::getActiveMaterial()
        .withDiffuse(ColorRgb(1.0, 0.0, 0.0))
        .withAmbient(ColorRgb(1.0, 0.0, 0.0))
        .withSpecular(ColorRgb(0.0, 0.0, 0.0));

    OpenGL4PolyhedralBoundedSolidRenderer::MeshData mesh;
    OpenGL4PolyhedralBoundedSolidRenderer::buildFaceMesh(solid, faceIndex,
                                                         mesh);
    if ( mesh.vertexCount == 0 ) {
        return;
    }

    RendererConfiguration quality;
    quality.setTexture(false);
    quality.setUseVertexColors(false);
    quality.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);

    unsigned int programId = OpenGL4RendererConfigurationShaderSelector
        ::selectSurfaceShaderProgram(&quality, false, false);
    OpenGL4PolyhedralBoundedSolidRenderer::configureSurfaceProgram(
        programId, modelViewProjection, modelMatrix, modelViewITLocal,
        material, nullptr, &quality,
        camera != nullptr ? camera->getPosition() : Vector3Dd(0, 0, 0));
    OpenGL4PolyhedralBoundedSolidRenderer::renderMesh(mesh, GL_TRIANGLES);
    OpenGL4RendererConfigurationShaderSelector::deactivateShader();
}

/**
Draws the edges classified as seen from a camera (see
`PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility`).
*/
void OpenGL4PolyhedralBoundedSolidDebugRenderer::drawDebugEdges(
    PolyhedralBoundedSolid* solid, Camera* camera, int edgeIndex,
    const Matrix4x4d& modelViewProjection)
{
    if ( solid == nullptr ) {
        return;
    }
    Gizmo3DDrawList list;

    PolyhedralBoundedSolidDebugPainter::paintEdgeVisibility(&list, solid,
        camera, edgeIndex);
    OpenGL4LineRenderer::drawLineList(modelViewProjection, list);
}
