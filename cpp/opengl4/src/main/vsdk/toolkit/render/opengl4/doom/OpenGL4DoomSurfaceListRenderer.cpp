#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceListRenderer.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.h"

OpenGL4DoomSurfaceListRenderer::OpenGL4DoomSurfaceListRenderer(const DoomMapSurfaces &surfaces,
                                                               OpenGL4DoomImageRenderer &inImages)
    : images(inImages), pieces(), triangleCount(0)
{
    build(surfaces, DoomSurface::FLOOR);
    build(surfaces, DoomSurface::CEILING);
    build(surfaces, DoomSurface::WALL);
}

OpenGL4DoomSurfaceListRenderer::~OpenGL4DoomSurfaceListRenderer()
{
    for (int i = 0; i < pieces.size(); i++)
    {
        delete pieces.get(i).getGpuMesh();
        delete pieces.get(i).getGeometry();
    }
}

bool OpenGL4DoomSurfaceListRenderer::hasScrollingSurfaces() const
{
    for (int i = 0; i < pieces.size(); i++)
    {
        if (pieces.get(i).isScrolling())
        {
            return true;
        }
    }
    return false;
}

bool OpenGL4DoomSurfaceListRenderer::hasAnimatedImages() const
{
    for (int i = 0; i < pieces.size(); i++)
    {
        const int image = pieces.get(i).getImage();
        if (images.frameAt(image, DoomPictureAnimationRangeUtil::TICS_PER_FRAME) != images.frameAt(image, 0))
        {
            return true;
        }
    }
    return false;
}

void OpenGL4DoomSurfaceListRenderer::build(const DoomMapSurfaces &surfaces, int kind)
{
    const int levels = DoomMapSurfaces::LIGHT_LEVELS;
    // The batch of each image (the first one for no image), light level and scroll, or -1
    java::ArrayList<int> batchOf;
    for (int i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++)
    {
        batchOf.add(-1);
    }
    java::ArrayList<OpenGL4DoomSurfaceRenderer::Batch> batches;
    for (int i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        const DoomSurface &surface = surfaces.getSurface(i);
        if (surface.getKind() != kind)
        {
            continue;
        }
        const int image = images.imageOf(surface);
        const int slot = 2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
        if (batchOf.get(slot) < 0)
        {
            batchOf.set(slot, static_cast<int>(batches.size()));
            batches.add(OpenGL4DoomSurfaceRenderer::Batch(image, surface.getLightLevel(), surface.isScrolling()));
        }
        const RGBImageUncompressed *picture = images.getImage(image);
        batches.get(batchOf.get(slot))
            .addSurface(surface, picture == nullptr ? 0 : picture->getXSize(),
                        picture == nullptr ? 0 : picture->getYSize());
    }
    const ColorRgb tint = kind == DoomSurface::FLOOR     ? ColorRgb(1.0, 0.85, 0.7)
                          : kind == DoomSurface::CEILING ? ColorRgb(0.75, 0.8, 1.0)
                                                         : ColorRgb(0.9, 0.9, 0.9);
    for (int i = 0; i < batches.size(); i++)
    {
        const OpenGL4DoomSurfaceRenderer::Batch &batch = batches.get(i);
        TriangleMesh *mesh = batch.toMesh();
        const RGBImageUncompressed *picture = images.getImage(batch.getImage());
        triangleCount += mesh->getNumTriangles();
        pieces.add(OpenGL4DoomSurfaceRenderer::Piece(mesh, batch.getImage(),
                                                     texturedMaterialOf(batch.getLightLevel()),
                                                     plainMaterialOf(tint, batch.getLightLevel()),
                                                     batch.isScrolling() && picture != nullptr ?
                                                         picture->getXSize() : 0));
    }
}

double OpenGL4DoomSurfaceListRenderer::levelOf(int light)
{
    return 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
}

SimpleMaterial OpenGL4DoomSurfaceListRenderer::plainMaterialOf(const ColorRgb &tint, int light)
{
    const double level = levelOf(light);
    const ColorRgb color(tint.r() * level, tint.g() * level, tint.b() * level);
    return SimpleMaterial("doom", ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
                          ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), ColorRgb(0.0, 0.0, 0.0), false,
                          0.0, 0.0, 1.0, 1.0);
}

SimpleMaterial OpenGL4DoomSurfaceListRenderer::texturedMaterialOf(int light)
{
    const double level = levelOf(light);
    return SimpleMaterial("doom", ColorRgb(0.4 * level, 0.4 * level, 0.4 * level), ColorRgb(level, level, level),
                          ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
}

void OpenGL4DoomSurfaceListRenderer::draw(Camera *camera, const RendererConfiguration *quality, int tic)
{
    if (camera == nullptr || quality == nullptr)
    {
        return;
    }
    const Matrix4x4d identity;
    for (int i = 0; i < pieces.size(); i++)
    {
        OpenGL4DoomSurfaceRenderer::Piece &piece = pieces.get(i);
        if (quality->isTextureSet() && piece.scrollTo(tic) && piece.getGpuMesh() != nullptr)
        {
            OpenGL4MeshRenderer::release(piece.getGpuMesh());
            delete piece.getGpuMesh();
            piece.setGpuMesh(nullptr);
        }
        if (piece.getGpuMesh() == nullptr)
        {
            TriangleArrayBuilder::TriangleArrays *arrays = GeometryTessellator::tessellate(piece.getGeometry(), true);
            piece.setGpuMesh(OpenGL4MeshBuilder::toMesh(arrays));
            delete arrays;
            if (piece.getGpuMesh() == nullptr)
            {
                continue;
            }
        }
        RGBImageUncompressed *texture =
            quality->isTextureSet() ? images.activate(images.frameAt(piece.getImage(), tic)) : nullptr;
        OpenGL4MeshRenderer::draw(piece.getGpuMesh(), piece.getGeometry(), camera, nullptr,
                                  texture != nullptr ? &piece.getTexturedMaterial() : &piece.getPlainMaterial(),
                                  quality, texture, nullptr, identity);
    }
}

void OpenGL4DoomSurfaceListRenderer::release()
{
    for (int i = 0; i < pieces.size(); i++)
    {
        OpenGL4DoomSurfaceRenderer::Piece &piece = pieces.get(i);
        if (piece.getGpuMesh() != nullptr)
        {
            OpenGL4MeshRenderer::release(piece.getGpuMesh());
            delete piece.getGpuMesh();
            piece.setGpuMesh(nullptr);
        }
    }
}
