#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <cmath>
#include <cstdio>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/InfinitePlane.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MinMaxRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1SelectionCornersRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl1/surface/OpenGL1InfinitePlaneRenderer.h"

void OpenGL1InfinitePlaneRenderer::draw(InfinitePlane* plane, Camera* camera,
    const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
    const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
    RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform)
{
    OpenGL1GeometryRenderer::draw(plane, camera, lights, material, quality,
        textureMap, normalMap, localTransform);
}

void OpenGL1InfinitePlaneRenderer::drawMesh(OpenGL1MeshRenderer::Mesh* mesh,
    InfinitePlane* plane, Camera* camera, const java::ArrayList<Light*>* lights,
    const SimpleMaterial* material, const RendererConfiguration* quality,
    RGBImageUncompressed* textureMap, RGBImageUncompressed* normalMap,
    const Matrix4x4d& localTransform)
{
    RendererConfiguration meshQuality = quality->clone();

    meshQuality.setBoundingVolume(false);
    meshQuality.setSelectionCorners(false);
    OpenGL1MeshRenderer::draw(mesh, plane, camera, lights, material,
        &meshQuality, textureMap, normalMap, localTransform);

    double shown[6];
    calculateShownMinMax(*plane, shown);
    if ( quality->isBoundingVolumeSet() ) {
        OpenGL1MinMaxRenderer::draw(shown, camera, localTransform);
    }
    if ( quality->isSelectionCornersSet() ) {
        OpenGL1SelectionCornersRenderer::draw(shown, camera, localTransform);
    }
}

void OpenGL1InfinitePlaneRenderer::calculateShownMinMax(
    const InfinitePlane& plane, double outMinMax[6])
{
    GeometryTessellator::calculateInfinitePlaneShownMinMax(&plane, outMinMax);
}
