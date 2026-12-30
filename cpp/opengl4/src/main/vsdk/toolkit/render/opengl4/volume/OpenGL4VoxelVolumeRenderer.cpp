#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include <cstdio>

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/volume/VoxelVolume.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/volume/OpenGL4VoxelVolumeRenderer.h"

void OpenGL4VoxelVolumeRenderer::draw(VoxelVolume* volume, Camera* camera,
    const java::ArrayList<Light*>* lights, const SimpleMaterial* material,
    const RendererConfiguration* quality, RGBImageUncompressed* textureMap,
    RGBImageUncompressed* normalMap, const Matrix4x4d& localTransform)
{
    OpenGL4GeometryRenderer::draw(volume, camera, lights, material, quality,
        textureMap, normalMap, localTransform);
}
