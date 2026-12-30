#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <cmath>
#include <cstdio>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/surface/OpenGL4InfinitePlaneRenderer.h"

void OpenGL4InfinitePlaneRenderer::draw(InfinitePlane* plane, Camera* camera,
    const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
    const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
    RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform)
{
    OpenGL4GeometryRenderer::draw(plane, camera, lights, material, quality,
        textureMap, normalMap, localTransform);
}

void OpenGL4InfinitePlaneRenderer::drawMesh(OpenGL4MeshRenderer::Mesh* mesh,
    InfinitePlane* plane, Camera* camera, const java::ArrayList<Light*>* lights,
    const SimpleMaterial* material, const RendererConfiguration* quality,
    RGBImageUncompressed* textureMap, RGBImageUncompressed* normalMap,
    const Matrix4x4d& localTransform)
{
    RendererConfiguration meshQuality = quality->clone();

    meshQuality.setBoundingVolume(false);
    meshQuality.setSelectionCorners(false);
    OpenGL4MeshRenderer::draw(mesh, plane, camera, lights, material,
        &meshQuality, textureMap, normalMap, localTransform);

    double shown[6];
    calculateShownMinMax(*plane, shown);
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL4MinMaxRenderer::draw(shown, camera, localTransform);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL4SelectionCornersRenderer::draw(shown, camera, localTransform);
    }
}

void OpenGL4InfinitePlaneRenderer::calculateShownMinMax(
    const InfinitePlane& plane, double outMinMax[6])
{
    GeometryTessellator::calculateInfinitePlaneShownMinMax(&plane, outMinMax);
}
