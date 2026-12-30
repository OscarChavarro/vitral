#include "vsdk/toolkit/render/opengl1/OpenGL1Api.h"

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
#include "vsdk/toolkit/render/opengl1/OpenGL1CubeMapBackgroundRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1GeometryRenderer.h"

Vector3Dd OpenGL1CubeMapBackgroundRenderer::pointOf(long face, double u, double v)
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

TriangleMesh *OpenGL1CubeMapBackgroundRenderer::quadOf(long face)
{
    long i;
    const double corners[4][2] = { { 0.0, 1.0 }, { 1.0, 1.0 }, { 1.0, 0.0 }, { 0.0, 0.0 } };
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(4);
    mesh->initVertexUvsArray();
    ArrayList<double> &positions = mesh->getVertexPositions();
    ArrayList<double> &uvs = mesh->getVertexUvs();
    for (i = 0; i < 4; i++)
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
    ArrayList<int> &triangles = mesh->getTriangleIndexes();
    const long indexes[6] = { 0, 1, 2, 0, 2, 3 };
    for (i = 0; i < 6; i++)
    {
        triangles.set(i, indexes[i]);
    }
    mesh->calculateNormals();
    return mesh;
}

RGBImageUncompressed *OpenGL1CubeMapBackgroundRenderer::rgbOf(const RGBAImageUncompressed *image)
{
    if (image == NULL)
    {
        return NULL;
    }
    RGBImageUncompressed *copy = new RGBImageUncompressed();
    copy->init(image->getXSize(), image->getYSize());
    for (long y = 0; y < image->getYSize(); y++)
    {
        for (long x = 0; x < image->getXSize(); x++)
        {
            RGBPixel pixel;
            image->getPixelRgb(x, y, &pixel);
            copy->putPixel(x, y, pixel.getR(), pixel.getG(), pixel.getB());
        }
    }
    return copy;
}

OpenGL1CubeMapBackgroundRenderer::OpenGL1CubeMapBackgroundRenderer(const CubeMapBackground &background,
                                                                   OpenGL1ChainedRenderer *inNext)
    : OpenGL1ChainedRenderer(inNext), faces(), meshes()
{
    for (long face = 0; face < FACES; face++)
    {
        faces.add(rgbOf(background.getImages()[face]));
        meshes.add(quadOf(face));
    }
}

OpenGL1CubeMapBackgroundRenderer::~OpenGL1CubeMapBackgroundRenderer()
{
    for (long face = 0; face < FACES; face++)
    {
        delete faces.get(face);
        delete meshes.get(face);
    }
}

void OpenGL1CubeMapBackgroundRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    if (camera == NULL || quality == NULL || !quality->isTextureSet())
    {
        return;
    }
    RendererConfiguration plain;
    plain.setSurfaces(TRUE);
    plain.setWires(FALSE);
    plain.setPoints(FALSE);
    plain.setTexture(TRUE);
    plain.setShadingType(RendererConfiguration::SHADING_TYPE_NOLIGHT);
    const SimpleMaterial white("background", ColorRgb(0.0, 0.0, 0.0), ColorRgb(1.0, 1.0, 1.0),
                               ColorRgb(0.0, 0.0, 0.0), FALSE, 0.0, 0.0, 1.0, 1.0);
    // Inside the near plane and the far plane, from the center to a corner
    const double half = 2.0 * camera->getNearPlaneDistance();
    const Vector3Dd center = camera->getPosition();
    const Matrix4x4d place =
        Matrix4x4d().translation(center).multiply(Matrix4x4d().scale(half, half, half));
    for (long face = 0; face < FACES; face++)
    {
        if (faces.get(face) != NULL)
        {
            OpenGL1GeometryRenderer::draw(meshes.get(face), camera, (const ArrayList<Light *> *)NULL, &white, &plain,
                                          faces.get(face), NULL, place);
        }
    }
    glClear(GL_DEPTH_BUFFER_BIT);
}

/**
The GPU copies of the faces and of their meshes are kept by VITRAL
*/
void OpenGL1CubeMapBackgroundRenderer::releaseElements()
{
}
