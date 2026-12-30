#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceListRenderer.h"

#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/environment/scene/doom/DoomSurface.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"

OpenGL1DoomSurfaceListRenderer::OpenGL1DoomSurfaceListRenderer(const DoomMapSurfaces &surfaces,
                                                               OpenGL1DoomImageRenderer &inImages)
    : images(inImages), pieces(), triangleCount(0)
{
    build(surfaces, DoomSurface::FLOOR);
    build(surfaces, DoomSurface::CEILING);
    build(surfaces, DoomSurface::WALL);
}

OpenGL1DoomSurfaceListRenderer::~OpenGL1DoomSurfaceListRenderer()
{
    long i;
    for (i = 0; i < pieces.size(); i++)
    {
        delete pieces.get(i).getGpuMesh();
        delete pieces.get(i).getGeometry();
    }
}

BOOLEAN OpenGL1DoomSurfaceListRenderer::hasScrollingSurfaces() const
{
    long i;
    for (i = 0; i < pieces.size(); i++)
    {
        if (pieces.get(i).isScrolling())
        {
            return TRUE;
        }
    }
    return FALSE;
}

BOOLEAN OpenGL1DoomSurfaceListRenderer::hasAnimatedImages() const
{
    long i;
    for (i = 0; i < pieces.size(); i++)
    {
        const long image = pieces.get(i).getImage();
        if (images.frameAt(image, DoomPictureAnimationRange::TICS_PER_FRAME) != images.frameAt(image, 0))
        {
            return TRUE;
        }
    }
    return FALSE;
}

void OpenGL1DoomSurfaceListRenderer::build(const DoomMapSurfaces &surfaces, long kind)
{
    long i;
    const long levels = DoomMapSurfaces::LIGHT_LEVELS;
    // The batch of each image (the first one for no image), light level and scroll, or -1
    ArrayList<long> batchOf;
    for (i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++)
    {
        batchOf.add(-1);
    }
    ArrayList<OpenGL1DoomSurfaceRenderer::Batch> batches;
    for (i = 0; i < surfaces.getSurfaceCount(); i++)
    {
        const DoomSurface &surface = surfaces.getSurface(i);
        if (surface.getKind() != kind)
        {
            continue;
        }
        const long image = images.imageOf(surface);
        const long slot =
            2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
        if (batchOf.get(slot) < 0)
        {
            batchOf.set(slot, ((long)(batches.size())));
            batches.add(OpenGL1DoomSurfaceRenderer::Batch(image, surface.getLightLevel(), surface.isScrolling()));
        }
        const RGBImageUncompressed *picture = images.getImage(image);
        batches.get(batchOf.get(slot))
            .addSurface(surface, picture == NULL ? 0 : picture->getXSize(),
                        picture == NULL ? 0 : picture->getYSize());
    }
    const ColorRgb tint = tintOf(kind);
    for (i = 0; i < batches.size(); i++)
    {
        const OpenGL1DoomSurfaceRenderer::Batch &batch = batches.get(i);
        TriangleMesh *mesh = batch.toMesh();
        const RGBImageUncompressed *picture = images.getImage(batch.getImage());
        triangleCount += mesh->getNumTriangles();
        pieces.add(OpenGL1DoomSurfaceRenderer::Piece(mesh, batch.getImage(),
                                                     texturedMaterialOf(batch.getLightLevel()),
                                                     plainMaterialOf(tint, batch.getLightLevel()),
                                                     batch.isScrolling() && picture != NULL ?
                                                         picture->getXSize() : 0));
    }
}

ColorRgb OpenGL1DoomSurfaceListRenderer::tintOf(long kind)
{
    if (kind == DoomSurface::FLOOR)
    {
        return ColorRgb(1.0, 0.85, 0.7);
    }
    if (kind == DoomSurface::CEILING)
    {
        return ColorRgb(0.75, 0.8, 1.0);
    }
    return ColorRgb(0.9, 0.9, 0.9);
}

double OpenGL1DoomSurfaceListRenderer::levelOf(long light)
{
    return 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
}

SimpleMaterial OpenGL1DoomSurfaceListRenderer::plainMaterialOf(const ColorRgb &tint, long light)
{
    const double level = levelOf(light);
    const ColorRgb color(tint.r() * level, tint.g() * level, tint.b() * level);
    return SimpleMaterial("doom", ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
                          ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), ColorRgb(0.0, 0.0, 0.0), FALSE,
                          0.0, 0.0, 1.0, 1.0);
}

SimpleMaterial OpenGL1DoomSurfaceListRenderer::texturedMaterialOf(long light)
{
    const double level = levelOf(light);
    return SimpleMaterial("doom", ColorRgb(0.4 * level, 0.4 * level, 0.4 * level), ColorRgb(level, level, level),
                          ColorRgb(0.0, 0.0, 0.0), FALSE, 0.0, 0.0, 1.0, 1.0);
}

void OpenGL1DoomSurfaceListRenderer::draw(Camera *camera, const RendererConfiguration *quality, long tic)
{
    long i;
    if (camera == NULL || quality == NULL)
    {
        return;
    }
    const Matrix4x4d identity;
    for (i = 0; i < pieces.size(); i++)
    {
        OpenGL1DoomSurfaceRenderer::Piece &piece = pieces.get(i);
        if (quality->isTextureSet() && piece.scrollTo(tic) && piece.getGpuMesh() != NULL)
        {
            OpenGL1MeshRenderer::release(piece.getGpuMesh());
            delete piece.getGpuMesh();
            piece.setGpuMesh(NULL);
        }
        if (piece.getGpuMesh() == NULL)
        {
            TriangleArrayBuilder::TriangleArrays *arrays = GeometryTessellator::tessellate(piece.getGeometry(), TRUE);
            piece.setGpuMesh(OpenGL1MeshBuilder::toMesh(arrays));
            delete arrays;
            if (piece.getGpuMesh() == NULL)
            {
                continue;
            }
        }
        RGBImageUncompressed *texture =
            quality->isTextureSet() ? images.activate(images.frameAt(piece.getImage(), tic)) : NULL;
        OpenGL1MeshRenderer::draw(piece.getGpuMesh(), piece.getGeometry(), camera, NULL,
                                  texture != NULL ? &piece.getTexturedMaterial() : &piece.getPlainMaterial(),
                                  quality, texture, NULL, identity);
    }
}

void OpenGL1DoomSurfaceListRenderer::release()
{
    long i;
    for (i = 0; i < pieces.size(); i++)
    {
        OpenGL1DoomSurfaceRenderer::Piece &piece = pieces.get(i);
        if (piece.getGpuMesh() != NULL)
        {
            OpenGL1MeshRenderer::release(piece.getGpuMesh());
            delete piece.getGpuMesh();
            piece.setGpuMesh(NULL);
        }
    }
}
