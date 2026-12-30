#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMap.h"
#include "vsdk/toolkit/environment/geometry/doom/DoomMapDynamicState.h"
#include "vsdk/toolkit/environment/geometry/surface/TriangleMesh.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/environment/scene/doom/DoomMapSurfaces.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/render/GeometryTessellator.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshBuilder.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomImageRenderer.h"
#include "vsdk/toolkit/render/opengl4/doom/OpenGL4DoomSurfaceRenderer.h"

void OpenGL4DoomSurfaceRenderer::Batch::addSurface(const DoomSurface &surface, int width, int height)
{
    const java::ArrayList<Vector3Dd> &polygon = surface.getVertices();
    const java::ArrayList<Vector2Dd> &texels = surface.getTexels();
    const int first = static_cast<int>(positions.size() / 3);
    for (int i = 0; i < polygon.size(); i++)
    {
        positions.add(polygon.get(i).x());
        positions.add(polygon.get(i).y());
        positions.add(polygon.get(i).z());
        uvs.add(width > 0 ? texels.get(i).x() / width : 0.0);
        // The rows of the images of VITRAL go up from t = 0
        uvs.add(height > 0 ? 1.0 - texels.get(i).y() / height : 0.0);
    }
    for (int i = 1; i + 1 < polygon.size(); i++)
    {
        triangles.add(first);
        triangles.add(first + i);
        triangles.add(first + i + 1);
    }
}

TriangleMesh *OpenGL4DoomSurfaceRenderer::Batch::toMesh() const
{
    TriangleMesh *mesh = new TriangleMesh();
    mesh->initVertexPositionsArray(static_cast<int>(positions.size() / 3));
    java::ArrayList<double> &meshPositions = mesh->getVertexPositions();
    for (int i = 0; i < positions.size(); i++)
    {
        meshPositions.set(i, positions.get(i));
    }
    mesh->initVertexUvsArray();
    java::ArrayList<double> &meshUvs = mesh->getVertexUvs();
    for (int i = 0; i < uvs.size(); i++)
    {
        meshUvs.set(i, uvs.get(i));
    }
    mesh->initTriangleArrays(static_cast<int>(triangles.size() / 3));
    java::ArrayList<int> &meshTriangles = mesh->getTriangleIndexes();
    for (int i = 0; i < triangles.size(); i++)
    {
        meshTriangles.set(i, triangles.get(i));
    }
    mesh->calculateNormals();
    return mesh;
}

bool OpenGL4DoomSurfaceRenderer::Piece::scrollTo(int tic)
{
    if (scrollWidth <= 0 || geometry == nullptr)
    {
        return false;
    }
    const int next = tic % scrollWidth;
    if (next == scroll)
    {
        return false;
    }
    java::ArrayList<double> &uvs = geometry->getVertexUvs();
    const double step = (next - scroll) / (double)scrollWidth;
    for (int i = 0; i < uvs.size(); i += 2)
    {
        uvs.set(i, uvs.get(i) + step);
    }
    scroll = next;
    return true;
}

OpenGL4DoomSurfaceRenderer::OpenGL4DoomSurfaceRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia,
                                                       const DoomMapDynamicState &inState,
                                                       const DoomBspLeafPolygons &inPolygons,
                                                       OpenGL4DoomImageRenderer &inImages,
                                                       const java::ArrayList<bool> &movable, int inKind,
                                                       const ColorRgb &inTint, OpenGL4ChainedRenderer *inNext)
    : OpenGL4ChainedRenderer(inNext), map(inMap), media(inMedia), state(inState), polygons(inPolygons),
      images(inImages), kind(inKind), tint(inTint), meshGroups(inState, movable), groups(), touching(),
      triangleCount(0), animationTic(0)
{
}

OpenGL4DoomSurfaceRenderer::~OpenGL4DoomSurfaceRenderer()
{
    for (int i = 0; i < groups.size(); i++)
    {
        deleteGroup(i);
    }
}

bool OpenGL4DoomSurfaceRenderer::hasScrollingSurfaces() const
{
    for (int i = 0; i < groups.size(); i++)
    {
        for (int j = 0; j < groups.get(i).size(); j++)
        {
            if (groups.get(i).get(j).isScrolling())
            {
                return true;
            }
        }
    }
    return false;
}

void OpenGL4DoomSurfaceRenderer::buildAll()
{
    for (int i = 0; i < groups.size(); i++)
    {
        releaseGroup(i);
        deleteGroup(i);
    }
    groups.clear();
    triangleCount = 0;
    for (int i = 0; i < meshGroups.getGroupCount(); i++)
    {
        groups.add(java::ArrayList<Piece>());
    }
    findTouching();
    for (int i = 0; i < groups.size(); i++)
    {
        build(i);
    }
}

DoomMapSurfaces *OpenGL4DoomSurfaceRenderer::buildSurfaces(const java::ArrayList<int> &subSectors,
                                                           const java::ArrayList<int> &segs) const
{
    return new DoomMapSurfaces(map, media, state, polygons, subSectors, segs);
}

int OpenGL4DoomSurfaceRenderer::groupOf(int element) const
{
    java::ArrayList<int> sectors;
    addSectorsOf(element, sectors);
    for (int i = 0; i < sectors.size(); i++)
    {
        if (sectors.get(i) != DoomMap::NO_SECTOR && meshGroups.getGroupOf(sectors.get(i)) != 0)
        {
            return meshGroups.getGroupOf(sectors.get(i));
        }
    }
    return 0;
}

void OpenGL4DoomSurfaceRenderer::findTouching()
{
    touching.clear();
    for (int i = 0; i < state.getSectorCount(); i++)
    {
        touching.add(java::ArrayList<int>());
    }
    for (int element = 0; element < getElementCount(); element++)
    {
        const int group = groupOf(element);
        if (group == 0)
        {
            continue;
        }
        java::ArrayList<int> sectors;
        addSectorsOf(element, sectors);
        for (int k = 0; k < sectors.size(); k++)
        {
            if (sectors.get(k) == DoomMap::NO_SECTOR)
            {
                continue;
            }
            java::ArrayList<int> &along = touching.get(sectors.get(k));
            bool known = false;
            for (int j = 0; j < along.size() && !known; j++)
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

void OpenGL4DoomSurfaceRenderer::releaseGroup(int group)
{
    java::ArrayList<Piece> &pieces = groups.get(group);
    for (int i = 0; i < pieces.size(); i++)
    {
        if (pieces.get(i).getGpuMesh() != nullptr)
        {
            OpenGL4MeshRenderer::release(pieces.get(i).getGpuMesh());
            delete pieces.get(i).getGpuMesh();
            pieces.get(i).setGpuMesh(nullptr);
        }
    }
}

void OpenGL4DoomSurfaceRenderer::deleteGroup(int group)
{
    java::ArrayList<Piece> &pieces = groups.get(group);
    for (int i = 0; i < pieces.size(); i++)
    {
        triangleCount -= pieces.get(i).getGeometry()->getNumTriangles();
        delete pieces.get(i).getGpuMesh();
        delete pieces.get(i).getGeometry();
    }
    pieces.clear();
}

void OpenGL4DoomSurfaceRenderer::build(int group)
{
    releaseGroup(group);
    deleteGroup(group);
    java::ArrayList<int> elements;
    for (int i = 0; i < getElementCount(); i++)
    {
        if (groupOf(i) == group)
        {
            elements.add(i);
        }
    }
    const DoomMapSurfaces *surfaces = surfacesOf(elements);

    // The batch of each image (the first one for no image), light level and scroll, or -1
    const int levels = DoomMapSurfaces::LIGHT_LEVELS;
    java::ArrayList<int> batchOf;
    for (int i = 0; i < 2 * (images.getImageCount() + 1) * levels; i++)
    {
        batchOf.add(-1);
    }
    java::ArrayList<Batch> batches;
    for (int i = 0; i < surfaces->getSurfaceCount(); i++)
    {
        const DoomSurface &surface = surfaces->getSurface(i);
        if (surface.getKind() != kind)
        {
            continue;
        }
        const int image = images.imageOf(surface);
        const int slot = 2 * ((image + 1) * levels + surface.getLightLevel()) + (surface.isScrolling() ? 1 : 0);
        if (batchOf.get(slot) < 0)
        {
            batchOf.set(slot, static_cast<int>(batches.size()));
            batches.add(Batch(image, surface.getLightLevel(), surface.isScrolling()));
        }
        const RGBImageUncompressed *picture = images.getImage(image);
        batches.get(batchOf.get(slot))
            .addSurface(surface, picture == nullptr ? 0 : picture->getXSize(),
                        picture == nullptr ? 0 : picture->getYSize());
    }
    delete surfaces;
    java::ArrayList<Piece> &pieces = groups.get(group);
    for (int i = 0; i < batches.size(); i++)
    {
        TriangleMesh *mesh = batches.get(i).toMesh();
        const RGBImageUncompressed *picture = images.getImage(batches.get(i).getImage());
        triangleCount += mesh->getNumTriangles();
        pieces.add(Piece(mesh, batches.get(i).getImage(), texturedMaterialOf(batches.get(i).getLightLevel()),
                         plainMaterialOf(batches.get(i).getLightLevel()),
                         batches.get(i).isScrolling() && picture != nullptr ? picture->getXSize() : 0));
    }
}

void OpenGL4DoomSurfaceRenderer::update()
{
    java::ArrayList<int> changed;
    if (meshGroups.update(state, changed))
    {
        buildAll();
        return;
    }
    java::ArrayList<bool> dirty;
    for (int i = 0; i < groups.size(); i++)
    {
        dirty.add(false);
    }
    for (int i = 0; i < changed.size(); i++)
    {
        const java::ArrayList<int> &along = touching.get(changed.get(i));
        for (int j = 0; j < along.size(); j++)
        {
            dirty.set(along.get(j), true);
        }
    }
    for (int i = 0; i < dirty.size(); i++)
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
SimpleMaterial OpenGL4DoomSurfaceRenderer::plainMaterialOf(int light) const
{
    const double level = 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
    const ColorRgb color(tint.r() * level, tint.g() * level, tint.b() * level);
    return SimpleMaterial("doom", ColorRgb(0.4 * color.r(), 0.4 * color.g(), 0.4 * color.b()),
                          ColorRgb(0.7 * color.r(), 0.7 * color.g(), 0.7 * color.b()), ColorRgb(0.0, 0.0, 0.0), false,
                          0.0, 0.0, 1.0, 1.0);
}

SimpleMaterial OpenGL4DoomSurfaceRenderer::texturedMaterialOf(int light)
{
    const double level = 0.1 + 0.9 * light / (DoomMapSurfaces::LIGHT_LEVELS - 1.0);
    return SimpleMaterial("doom", ColorRgb(0.4 * level, 0.4 * level, 0.4 * level), ColorRgb(level, level, level),
                          ColorRgb(0.0, 0.0, 0.0), false, 0.0, 0.0, 1.0, 1.0);
}

void OpenGL4DoomSurfaceRenderer::drawElements(Camera *camera, const RendererConfiguration *quality)
{
    if (camera == nullptr || quality == nullptr)
    {
        return;
    }
    update();
    const Matrix4x4d identity;
    for (int g = 0; g < groups.size(); g++)
    {
        java::ArrayList<Piece> &pieces = groups.get(g);
        for (int i = 0; i < pieces.size(); i++)
        {
            Piece &piece = pieces.get(i);
            if (quality->isTextureSet() && piece.scrollTo(animationTic) && piece.getGpuMesh() != nullptr)
            {
                OpenGL4MeshRenderer::release(piece.getGpuMesh());
                delete piece.getGpuMesh();
                piece.setGpuMesh(nullptr);
            }
            if (piece.getGpuMesh() == nullptr)
            {
                TriangleArrayBuilder::TriangleArrays *arrays =
                    GeometryTessellator::tessellate(piece.getGeometry(), true);
                piece.setGpuMesh(OpenGL4MeshBuilder::toMesh(arrays));
                delete arrays;
                if (piece.getGpuMesh() == nullptr)
                {
                    continue;
                }
            }
            RGBImageUncompressed *texture =
                quality->isTextureSet() ? images.activate(images.frameAt(piece.getImage(), animationTic)) : nullptr;
            OpenGL4MeshRenderer::draw(piece.getGpuMesh(), piece.getGeometry(), camera, nullptr,
                                      texture != nullptr ? &piece.getTexturedMaterial() : &piece.getPlainMaterial(),
                                      quality, texture, nullptr, identity);
        }
    }
}

void OpenGL4DoomSurfaceRenderer::releaseElements()
{
    for (int i = 0; i < groups.size(); i++)
    {
        releaseGroup(i);
    }
}
