#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshBuilder.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomImageRenderer.h"
#include "vsdk/toolkit/render/opengl1/doom/OpenGL1DoomSurfaceRenderer.h"

void OpenGL1DoomSurfaceRenderer::Batch::addSurface(const DoomSurface &surface, long width, long height)
{
    long i;
    const ArrayList<Vector3Dd> &polygon = surface.getVertices();
    const ArrayList<Vector2Dd> &texels = surface.getTexels();
    const long first = ((long)(positions.size() / 3));
    for (i = 0; i < polygon.size(); i++)
    {
        positions.add(polygon.get(i).x());
        positions.add(polygon.get(i).y());
        positions.add(polygon.get(i).z());
        uvs.add(width > 0 ? texels.get(i).x() / width : 0.0);
        // The rows of the images of VITRAL go up from t = 0
        uvs.add(height > 0 ? 1.0 - texels.get(i).y() / height : 0.0);
    }
    for (i = 1; i + 1 < polygon.size(); i++)
    {
        triangles.add(first);
        triangles.add(first + i);
        triangles.add(first + i + 1);
    }
}

TriangleMesh *OpenGL1DoomSurfaceRenderer::Batch::toMesh() const
{
    long i;
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(((long)(positions.size() / 3)));
    ArrayList<double> &meshPositions = mesh->getVertexPositions();
    for (i = 0; i < positions.size(); i++)
    {
        meshPositions.set(i, positions.get(i));
    }
    mesh->initVertexUvsArray();
    ArrayList<double> &meshUvs = mesh->getVertexUvs();
    for (i = 0; i < uvs.size(); i++)
    {
        meshUvs.set(i, uvs.get(i));
    }
    mesh->initTriangleArrays(((long)(triangles.size() / 3)));
    ArrayList<int> &meshTriangles = mesh->getTriangleIndexes();
    for (i = 0; i < triangles.size(); i++)
    {
        meshTriangles.set(i, (int)triangles.get(i));
    }
    mesh->calculateNormals();
    return mesh;
}

BOOLEAN OpenGL1DoomSurfaceRenderer::Piece::scrollTo(long tic)
{
    long i;
    if (scrollWidth <= 0 || geometry == NULL)
    {
        return FALSE;
    }
    const long next = tic % scrollWidth;
    if (next == scroll)
    {
        return FALSE;
    }
    const double step = (double)(next - scroll) / scrollWidth;
    ArrayList<double> &uvs = geometry->getVertexUvs();
    for (i = 0; i < uvs.size(); i += 2)
    {
        uvs.set(i, uvs.get(i) + step);
    }
    scroll = next;
    return TRUE;
}

OpenGL1DoomSurfaceRenderer::OpenGL1DoomSurfaceRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                       const DoomMapDynamicState &inState,
                                                       const DoomBspLeafPolygons &inPolygons,
                                                       OpenGL1DoomImageRenderer &inImages,
                                                       const ArrayList<BOOLEAN> &movable, long inKind,
                                                       const ColorRgb &inTint, OpenGL1ChainedRenderer *inNext)
    : OpenGL1ChainedRenderer(inNext), map(inMap), media(inMedia), state(inState), polygons(inPolygons),
      images(inImages), kind(inKind), tint(inTint), meshGroups(inState, movable), groups(), touching(),
      triangleCount(0), animationTic(0)
{
}

OpenGL1DoomSurfaceRenderer::~OpenGL1DoomSurfaceRenderer()
{
    for (long i = 0; i < groups.size(); i++)
    {
        deleteGroup(i);
    }
}

BOOLEAN OpenGL1DoomSurfaceRenderer::hasScrollingSurfaces() const
{
    long i;
    long j;
    for (i = 0; i < groups.size(); i++)
    {
        for (j = 0; j < groups.get(i).size(); j++)
        {
            if (groups.get(i).get(j).isScrolling())
            {
                return TRUE;
            }
        }
    }
    return FALSE;
}

void OpenGL1DoomSurfaceRenderer::buildAll()
{
    long i;
    for (i = 0; i < groups.size(); i++)
    {
        releaseGroup(i);
        deleteGroup(i);
    }
    groups.clear();
    triangleCount = 0;
    for (i = 0; i < meshGroups.getGroupCount(); i++)
    {
        groups.add(ArrayList<Piece>());
    }
    findTouching();
    for (i = 0; i < groups.size(); i++)
    {
        build(i);
    }
}

DoomMapSurfaces *OpenGL1DoomSurfaceRenderer::buildSurfaces(const ArrayList<long> &subSectors,
                                                           const ArrayList<long> &segs) const
{
    return new DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

long OpenGL1DoomSurfaceRenderer::groupOf(long element) const
{
    ArrayList<long> sectors;
    addSectorsOf(element, sectors);
    for (long i = 0; i < sectors.size(); i++)
    {
        if (sectors.get(i) != DoomMap::NO_SECTOR && meshGroups.getGroupOf(sectors.get(i)) != 0)
        {
            return meshGroups.getGroupOf(sectors.get(i));
        }
    }
    return 0;
}

void OpenGL1DoomSurfaceRenderer::findTouching()
{
    touching.clear();
    for (long i = 0; i < state.getSectorCount(); i++)
    {
        touching.add(ArrayList<long>());
    }
    for (long element = 0; element < getElementCount(); element++)
    {
        const long group = groupOf(element);
        if (group == 0)
        {
            continue;
        }
        ArrayList<long> sectors;
        addSectorsOf(element, sectors);
        for (long k = 0; k < sectors.size(); k++)
        {
            if (sectors.get(k) == DoomMap::NO_SECTOR)
            {
                continue;
            }
            ArrayList<long> &along = touching.get(sectors.get(k));
            BOOLEAN known = FALSE;
            for (long j = 0; j < along.size() && !known; j++)
            {
                known = along.get(j) == group;
            }
            if (!known)
            {
                along.add(group);
            }
        }
    }
}

void OpenGL1DoomSurfaceRenderer::releaseGroup(long group)
{
    ArrayList<Piece> &pieces = groups.get(group);
    for (long i = 0; i < pieces.size(); i++)
    {
        if (pieces.get(i).getGpuMesh() != NULL)
        {
            OpenGL1MeshRenderer::release(pieces.get(i).getGpuMesh());
            delete pieces.get(i).getGpuMesh();
            pieces.get(i).setGpuMesh(NULL);
        }
    }
}

void OpenGL1DoomSurfaceRenderer::deleteGroup(long group)
{
    ArrayList<Piece> &pieces = groups.get(group);
    for (long i = 0; i < pieces.size(); i++)
    {
        triangleCount -= pieces.get(i).getGeometry()->getNumTriangles();
        delete pieces.get(i).getGpuMesh();
        delete pieces.get(i).getGeometry();
    }
    pieces.clear();
}

void OpenGL1DoomSurfaceRenderer::build(long group)
{
    long i;
    releaseGroup(group);
    deleteGroup(group);
    ArrayList<long> elements;
    for (i = 0; i < getElementCount(); i++)
    {
        if (groupOf(i) == group)
        {
            elements.add(i);
        }
    }
    const DoomMapSurfaces *surfaces = surfacesOf(elements);

    // The batch of each image (the first one for no image), light level and scroll, or -1
    const long levels = DoomMapSurfaces::LIGHT_LEVELS;
    ArrayList<long> batchOf;
    for (i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++)
    {
        batchOf.add(-1);
    }
    ArrayList<Batch> batches;
    for (i = 0; i < surfaces->getSurfaceCount(); i++)
    {
        const DoomSurface &surface = surfaces->getSurface(i);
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
            batches.add(Batch(image, surface.getLightLevel(), surface.isScrolling()));
        }
        const RGBImageUncompressed *picture = images.getImage(image);
        batches.get(batchOf.get(slot))
            .addSurface(surface, picture == NULL ? 0 : picture->getXSize(),
                        picture == NULL ? 0 : picture->getYSize());
    }
    delete surfaces;
    ArrayList<Piece> &pieces = groups.get(group);
    for (i = 0; i < batches.size(); i++)
    {
        TriangleMesh *mesh = batches.get(i).toMesh();
        const RGBImageUncompressed *picture = images.getImage(batches.get(i).getImage());
        triangleCount += mesh->getNumTriangles();
        pieces.add(Piece(mesh, batches.get(i).getImage(), texturedMaterialOf(batches.get(i).getLightLevel()),
                         plainMaterialOf(batches.get(i).getLightLevel()),
                         batches.get(i).isScrolling() && picture != NULL ? picture->getXSize() : 0));
    }
}

void OpenGL1DoomSurfaceRenderer::update()
{
    long i;
    ArrayList<long> changed;
    if (meshGroups.update(state, changed))
    {
        buildAll();
        return;
    }
    ArrayList<BOOLEAN> dirty;
    for (i = 0; i < groups.size(); i++)
    {
        dirty.add(FALSE);
    }
    for (i = 0; i < changed.size(); i++)
    {
        const ArrayList<long> &along = touching.get(changed.get(i));
        for (long j = 0; j < along.size(); j++)
        {
            dirty.set(along.get(j), TRUE);
        }
    }
    for (i = 0; i < dirty.size(); i++)
    {
        if (dirty.get(i))
        {
            build(i);
        }
    }
}

/**
A light level of 0 still shows the surface a little
*/
SimpleMaterial OpenGL1DoomSurfaceRenderer::plainMaterialOf(long light) const
{
    const double level = 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
    const ColorRgb color(tint.r() * level, tint.g() * level, tint.b() * level);
    return SimpleMaterial("doom", ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
                          ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), ColorRgb(0.0, 0.0, 0.0), FALSE,
                          0.0, 0.0, 1.0, 1.0);
}

SimpleMaterial OpenGL1DoomSurfaceRenderer::texturedMaterialOf(long light)
{
    const double level = 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
    return SimpleMaterial("doom", ColorRgb(0.4 * level, 0.4 * level, 0.4 * level), ColorRgb(level, level, level),
                          ColorRgb(0.0, 0.0, 0.0), FALSE, 0.0, 0.0, 1.0, 1.0);
}

void OpenGL1DoomSurfaceRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    if (camera == NULL || quality == NULL)
    {
        return;
    }
    update();
    const Matrix4x4d identity;
    for (long g = 0; g < groups.size(); g++)
    {
        ArrayList<Piece> &pieces = groups.get(g);
        for (long i = 0; i < pieces.size(); i++)
        {
            Piece &piece = pieces.get(i);
            if (quality->isTextureSet() && piece.scrollTo(animationTic) && piece.getGpuMesh() != NULL)
            {
                OpenGL1MeshRenderer::release(piece.getGpuMesh());
                delete piece.getGpuMesh();
                piece.setGpuMesh(NULL);
            }
            if (piece.getGpuMesh() == NULL)
            {
                TriangleArrayBuilder::TriangleArrays *arrays =
                    GeometryTessellator::tessellate(piece.getGeometry(), TRUE);
                piece.setGpuMesh(OpenGL1MeshBuilder::toMesh(arrays));
                delete arrays;
                if (piece.getGpuMesh() == NULL)
                {
                    continue;
                }
            }
            RGBImageUncompressed *texture =
                quality->isTextureSet() ? images.activate(images.frameAt(piece.getImage(), animationTic)) : NULL;
            OpenGL1MeshRenderer::draw(piece.getGpuMesh(), piece.getGeometry(), camera, NULL,
                                      texture != NULL ? &piece.getTexturedMaterial() : &piece.getPlainMaterial(),
                                      quality, texture, NULL, identity);
        }
    }
}

void OpenGL1DoomSurfaceRenderer::releaseElements()
{
    for (long i = 0; i < groups.size(); i++)
    {
        releaseGroup(i);
    }
}
