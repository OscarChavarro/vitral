#include <glad/gl.h>

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4CubeMapBackgroundRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4GeometryRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4RGBImageUncompressedRenderer.h"

Vector3Dd OpenGL4CubeMapBackgroundRenderer::pointOf(int face, double u, double v)
{
    switch (face)
    {
        case 0:
            return Vector3Dd(2.0 * u - 1.0, 1.0, 1.0 - 2.0 * v);
        case 1:
            return Vector3Dd(1.0, 1.0 - 2.0 * u, 1.0 - 2.0 * v);
        case 2:
            return Vector3Dd(1.0 - 2.0 * u, -1.0, 1.0 - 2.0 * v);
        case 3:
            return Vector3Dd(-1.0, 2.0 * u - 1.0, 1.0 - 2.0 * v);
        case 4:
            return Vector3Dd(2.0 * u - 1.0, 1.0 - 2.0 * v, -1.0);
        default:
            return Vector3Dd(2.0 * u - 1.0, 2.0 * v - 1.0, 1.0);
    }
}

TriangleMesh *OpenGL4CubeMapBackgroundRenderer::quadOf(int face)
{
    const double corners[4][2] = { { 0.0, 1.0 }, { 1.0, 1.0 }, { 1.0, 0.0 }, { 0.0, 0.0 } };
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(4);
    mesh->initVertexUvsArray();
    java::ArrayList<double> &positions = mesh->getVertexPositions();
    java::ArrayList<double> &uvs = mesh->getVertexUvs();
    for (int i = 0; i < 4; i++)
    {
        const Vector3Dd point = pointOf(face, corners[i][0], corners[i][1]);
        positions.set(3 * i, point.x());
        positions.set(3 * i + 1, point.y());
        positions.set(3 * i + 2, point.z());
        uvs.set(2 * i, corners[i][0]);
        // The rows of the images of VITRAL go up from t = 0
        uvs.set(2 * i + 1, 1.0 - corners[i][1]);
    }
    mesh->initTriangleArrays(2);
    java::ArrayList<int> &triangles = mesh->getTriangleIndexes();
    const int indexes[6] = { 0, 1, 2, 0, 2, 3 };
    for (int i = 0; i < 6; i++)
    {
        triangles.set(i, indexes[i]);
    }
    mesh->calculateNormals();
    return mesh;
}

RGBImageUncompressed *OpenGL4CubeMapBackgroundRenderer::rgbOf(const RGBAImageUncompressed *image)
{
    if (image == nullptr)
    {
        return nullptr;
    }
    RGBImageUncompressed *copy = new RGBImageUncompressed();
    copy->init(image->getXSize(), image->getYSize());
    for (int y = 0; y < image->getYSize(); y++)
    {
        for (int x = 0; x < image->getXSize(); x++)
        {
            RGBPixel pixel;
            image->getPixelRgb(x, y, &pixel);
            copy->putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB());
        }
    }
    return copy;
}

OpenGL4CubeMapBackgroundRenderer::OpenGL4CubeMapBackgroundRenderer(const CubeMapBackground &background,
    OpenGL4ChainedRenderer *inNext, OpenGL4ImageUploader::Mipmaps mipmaps)
    : OpenGL4ChainedRenderer(inNext), faces(), meshes(), mipmaps(mipmaps)
{
    for (int face = 0; face < FACES; face++)
    {
        faces.add(rgbOf(background.getImages()[face]));
        meshes.add(quadOf(face));
    }
}

OpenGL4CubeMapBackgroundRenderer::~OpenGL4CubeMapBackgroundRenderer()
{
    for (int face = 0; face < FACES; face++)
    {
        delete faces.get(face);
        delete meshes.get(face);
    }
}

void OpenGL4CubeMapBackgroundRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    if (camera == nullptr || quality == nullptr || !quality->isTextureSet())
    {
        return;
    }
    RendererConfiguration plain;
    plain.setSurfaces(true);
    plain.setWires(false);
    plain.setPoints(false);
    plain.setTexture(true);
    plain.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
    const SimpleMaterial white("background", ColorRgb(0.0, 0.0, 0.0), ColorRgb(1.0, 1.0, 1.0),
                               ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
    // Inside the near plane and the far plane, from the center to a corner
    const double half = 2.0 * camera->getNearPlaneDistance();
    const Vector3Dd center = camera->getPosition();
    const Matrix4x4d place =
        Matrix4x4d().translation(center).multiply(Matrix4x4d().scale(half, half, half));
    for (int face = 0; face < FACES; face++)
    {
        if (faces.get(face) != nullptr)
        {
            // The first time, it makes the texture that the renderer of the mesh finds
            OpenGL4RGBImageUncompressedRenderer::activate(faces.get(face), 0, mipmaps);
            OpenGL4GeometryRenderer::draw(meshes.get(face), camera, static_cast<Light *>(nullptr), &white, &plain,
                                          faces.get(face), nullptr, place);
        }
    }
    glClear(GL_DEPTH_BUFFER_BIT);
}

/**
The GPU copies of the faces and of their meshes are kept by VITRAL
*/
void OpenGL4CubeMapBackgroundRenderer::releaseElements()
{
}
