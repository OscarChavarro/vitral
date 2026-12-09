#ifndef __OPENGL4_DOOM_SURFACE_RENDERER__
#define __OPENGL4_DOOM_SURFACE_RENDERER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ChainedRenderer.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4MeshRenderer.h"

class DoomMap;
class DoomMapMedia;
class DoomMapDynamicState;
class DoomMapSurfaces;
class DoomBspLeafPolygons;
class DoomSurface;
class OpenGL4DoomImageRenderer;
class TriangleMesh;

/**
A link of the chain of renderers of a map of the Doom engine that draws the
surfaces of one kind (DoomSurface::FLOOR, CEILING or WALL) of the elements
of the map it is responsible for (sub sectors or segs), as a state of the
map (DoomMapDynamicState) says they are now. A concrete renderer says which are its
elements, the sectors each one depends on and how its surfaces are made.

Each mesh holds the surfaces of one image and one light level. With the
textures of the configuration on, its material is a gray of that level that
the image multiplies, with the textures repeated; with them off (or for a
surface whose image is missing), the tint of the renderer at that level.
Every surface faces the side the player sees it from, and its back is not
drawn.

The elements are split in the groups of DoomSectorMeshGroups: an element
goes with the group of the first sector it depends on that has a group of
its own, or else with the static group 0. When a sector changes, the meshes
of the groups that depend on it are built again, and when a sector gets a
group of its own, every group is. The renderer keeps the GPU copies of its meshes: release them
with the OpenGL context current before deleting it.
*/
class OpenGL4DoomSurfaceRenderer : public OpenGL4ChainedRenderer
{
  private:
    /**
    The surfaces of one image and one light level, while their mesh is built
    */
    class Batch
    {
      private:
        int image;
        int lightLevel;
        java::ArrayList<double> positions;
        java::ArrayList<double> uvs;
        java::ArrayList<int> triangles;

      public:
        Batch();
        Batch(int inImage, int inLightLevel);
        int getImage() const;
        int getLightLevel() const;
        /**
        A convex polygon, as a fan of triangles from its first vertex, its texels divided by the size of its image
        */
        void addSurface(const DoomSurface &surface, int width, int height);
        TriangleMesh *toMesh() const;
    };

    /**
    A built mesh, with its GPU copy (null until it is drawn) and its materials
    */
    class Piece
    {
      private:
        TriangleMesh *geometry;
        OpenGL4MeshRenderer::Mesh *gpuMesh;
        int image;
        SimpleMaterial texturedMaterial;
        SimpleMaterial plainMaterial;

      public:
        Piece();
        Piece(TriangleMesh *inGeometry, int inImage, const SimpleMaterial &inTextured, const SimpleMaterial &inPlain);
        TriangleMesh *getGeometry() const;
        OpenGL4MeshRenderer::Mesh *getGpuMesh() const;
        void setGpuMesh(OpenGL4MeshRenderer::Mesh *mesh);
        int getImage() const;
        const SimpleMaterial &getTexturedMaterial() const;
        const SimpleMaterial &getPlainMaterial() const;
    };

    const DoomMap &map;
    const DoomMapMedia &media;
    const DoomMapDynamicState &state;
    const DoomBspLeafPolygons &polygons;
    OpenGL4DoomImageRenderer &images;
    int kind;
    ColorRgb tint;
    DoomSectorMeshGroups meshGroups;
    // The pieces of each group
    java::ArrayList<java::ArrayList<Piece>> groups;
    // The groups whose elements depend on each sector
    java::ArrayList<java::ArrayList<int>> touching;
    int triangleCount;

    int groupOf(int element) const;
    void findTouching();
    /**
    Builds the meshes of a group again, releasing its GPU copies
    */
    void build(int group);
    void releaseGroup(int group);
    void deleteGroup(int group);
    /**
    Builds again what changed in the state
    */
    void update();
    SimpleMaterial plainMaterialOf(int light) const;
    static SimpleMaterial texturedMaterialOf(int light);

  protected:
    /**
    The renderer of the surfaces of a kind, drawn with a tint when they have no image, with a group for each
    sector that may move (the flags of movable, as the specials of a game say). The map, its media, its state,
    its polygons and the images must outlive it.
    */
    OpenGL4DoomSurfaceRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                               const DoomBspLeafPolygons &inPolygons, OpenGL4DoomImageRenderer &inImages,
                               const java::ArrayList<bool> &movable, int inKind, const ColorRgb &inTint,
                               OpenGL4ChainedRenderer *inNext);

    const DoomMap &getMap() const;
    /**
    Builds the meshes of every group: the constructor of each concrete renderer calls it
    */
    void buildAll();
    /**
    The surfaces of some sub sectors and segs, as the state says they are now, owned by the caller
    */
    DoomMapSurfaces *buildSurfaces(const java::ArrayList<int> &subSectors, const java::ArrayList<int> &segs) const;

    /**
    The number of the elements of the map that this renderer draws
    */
    virtual int getElementCount() const = 0;
    /**
    Adds the sectors whose changes move the surfaces of an element, the one that decides its group first
    */
    virtual void addSectorsOf(int element, java::ArrayList<int> &sectors) const = 0;
    /**
    The surfaces of some elements, owned by the caller
    */
    virtual DoomMapSurfaces *surfacesOf(const java::ArrayList<int> &elements) const = 0;

    void drawElements(Camera *camera, const RendererConfiguration *quality) override;
    void releaseElements() override;

  public:
    ~OpenGL4DoomSurfaceRenderer() override;

    int getTriangleCount() const;
};

inline OpenGL4DoomSurfaceRenderer::Batch::Batch()
    : image(-1), lightLevel(0), positions(), uvs(), triangles()
{
}

inline OpenGL4DoomSurfaceRenderer::Batch::Batch(int inImage, int inLightLevel)
    : image(inImage), lightLevel(inLightLevel), positions(), uvs(), triangles()
{
}

inline int OpenGL4DoomSurfaceRenderer::Batch::getImage() const
{
    return image;
}

inline int OpenGL4DoomSurfaceRenderer::Batch::getLightLevel() const
{
    return lightLevel;
}

inline OpenGL4DoomSurfaceRenderer::Piece::Piece()
    : geometry(nullptr), gpuMesh(nullptr), image(-1), texturedMaterial(), plainMaterial()
{
}

inline OpenGL4DoomSurfaceRenderer::Piece::Piece(TriangleMesh *inGeometry, int inImage, const SimpleMaterial &inTextured,
                                                const SimpleMaterial &inPlain)
    : geometry(inGeometry), gpuMesh(nullptr), image(inImage), texturedMaterial(inTextured), plainMaterial(inPlain)
{
}

inline TriangleMesh *OpenGL4DoomSurfaceRenderer::Piece::getGeometry() const
{
    return geometry;
}

inline OpenGL4MeshRenderer::Mesh *OpenGL4DoomSurfaceRenderer::Piece::getGpuMesh() const
{
    return gpuMesh;
}

inline void OpenGL4DoomSurfaceRenderer::Piece::setGpuMesh(OpenGL4MeshRenderer::Mesh *mesh)
{
    gpuMesh = mesh;
}

inline int OpenGL4DoomSurfaceRenderer::Piece::getImage() const
{
    return image;
}

inline const SimpleMaterial &OpenGL4DoomSurfaceRenderer::Piece::getTexturedMaterial() const
{
    return texturedMaterial;
}

inline const SimpleMaterial &OpenGL4DoomSurfaceRenderer::Piece::getPlainMaterial() const
{
    return plainMaterial;
}

inline const DoomMap &OpenGL4DoomSurfaceRenderer::getMap() const
{
    return map;
}

inline int OpenGL4DoomSurfaceRenderer::getTriangleCount() const
{
    return triangleCount;
}

#endif
