#ifndef __OPENGL1_DOOM_SURFACE_RENDER__
#define __OPENGL1_DOOM_SURFACE_RENDER__

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/SimpleMaterial.h"
#include "vsdk/toolkit/render/doom/DoomSectorMeshGroups.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1ChainedRenderer.h"
#include "vsdk/toolkit/render/opengl1/OpenGL1MeshRenderer.h"

class DoomMap;
class DoomMapMedia;
class DoomMapDynamicState;
class DoomMapSurfaces;
class DoomBspLeafPolygons;
class DoomSurface;
class OpenGL1DoomImageRenderer;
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

The images that are frames of an animation, and the surfaces that scroll
(DoomSurface::isScrolling), are drawn as they are at a tic (setAnimationTic).

The elements are split in the groups of DoomSectorMeshGroups: an element
goes with the group of the first sector it depends on that has a group of
its own, or else with the static group 0. When a sector changes, the meshes
of the groups that depend on it are built again, and when a sector gets a
group of its own, every group is. The renderer keeps the GPU copies of its meshes: release them
with the OpenGL context current before deleting it.
*/
class OpenGL1DoomSurfaceRenderer : public OpenGL1ChainedRenderer
{
  public:
    // Batch and Piece are shared with OpenGL1DoomSurfaceListRenderer (the TypeScript port has them in files of their
    // own, _WebGLDoomSurfaceRendererBatch and _WebGLDoomSurfaceRendererPiece)

    /**
    The surfaces of one image and one light level, all of them scrolling or none, while their mesh is built
    */
    class Batch
    {
      private:
        long image;
        long lightLevel;
        BOOLEAN scrolling;
        ArrayList<double> positions;
        ArrayList<double> uvs;
        ArrayList<long> triangles;

      public:
        // Only used by ArrayList
        Batch();
        Batch(long inImage, long inLightLevel, BOOLEAN inScrolling);
        long getImage() const;
        long getLightLevel() const;
        BOOLEAN isScrolling() const;
        /**
        A convex polygon, as a fan of triangles from its first vertex, its texels divided by the size of its image
        */
        void addSurface(const DoomSurface &surface, long width, long height);
        TriangleMesh *toMesh() const;
    };

    /**
    A built mesh, with its GPU copy (null until it is drawn) and its materials. The texture coordinates of a
    scrolling piece move with the tics (scrollTo)
    */
    class Piece
    {
      private:
        TriangleMesh *geometry;
        OpenGL1MeshRenderer::Mesh *gpuMesh;
        long image;
        SimpleMaterial texturedMaterial;
        SimpleMaterial plainMaterial;
        // The width of the image of a scrolling piece, or 0
        long scrollWidth;
        long scroll;

      public:
        // Only used by ArrayList
        Piece();
        Piece(TriangleMesh *inGeometry, long inImage, const SimpleMaterial &inTextured, const SimpleMaterial &inPlain,
              long inScrollWidth);
        TriangleMesh *getGeometry() const;
        OpenGL1MeshRenderer::Mesh *getGpuMesh() const;
        void setGpuMesh(OpenGL1MeshRenderer::Mesh *mesh);
        BOOLEAN isScrolling() const;
        /**
        Moves the image of a scrolling piece to its place at a tic, one column further for each one
        @return whether the mesh changed, and then its GPU copy is old
        */
        BOOLEAN scrollTo(long tic);
        long getImage() const;
        const SimpleMaterial &getTexturedMaterial() const;
        const SimpleMaterial &getPlainMaterial() const;
    };

  private:
    const DoomMap &map;
    const DoomMapMedia &media;
    const DoomMapDynamicState &state;
    const DoomBspLeafPolygons &polygons;
    OpenGL1DoomImageRenderer &images;
    long kind;
    ColorRgb tint;
    DoomSectorMeshGroups meshGroups;
    // The pieces of each group
    ArrayList<ArrayList<Piece> > groups;
    // The groups whose elements depend on each sector
    ArrayList<ArrayList<long> > touching;
    long triangleCount;
    long animationTic;

    long groupOf(long element) const;
    void findTouching();
    /**
    Builds the meshes of a group again, releasing its GPU copies
    */
    void build(long group);
    void releaseGroup(long group);
    void deleteGroup(long group);
    /**
    Builds again what changed in the state
    */
    void update();
    SimpleMaterial plainMaterialOf(long light) const;
    static SimpleMaterial texturedMaterialOf(long light);

  protected:
    /**
    The renderer of the surfaces of a kind, drawn with a tint when they have no image, with a group for each
    sector that may move (the flags of movable, as the specials of a game say). The map, its media, its state,
    its polygons and the images must outlive it.
    */
    OpenGL1DoomSurfaceRenderer(const DoomMap &inMap, const DoomMapMedia &inMedia, const DoomMapDynamicState &inState,
                               const DoomBspLeafPolygons &inPolygons, OpenGL1DoomImageRenderer &inImages,
                               const ArrayList<BOOLEAN> &movable, long inKind, const ColorRgb &inTint,
                               OpenGL1ChainedRenderer *inNext);

    const DoomMap &getMap() const;
    /**
    Builds the meshes of every group: the constructor of each concrete renderer calls it
    */
    void buildAll();
    /**
    The surfaces of some sub sectors and segs, as the state says they are now, owned by the caller
    */
    DoomMapSurfaces *buildSurfaces(const ArrayList<long> &subSectors, const ArrayList<long> &segs) const;

    /**
    The number of the elements of the map that this renderer draws
    */
    virtual long getElementCount() const = 0;
    /**
    Adds the sectors whose changes move the surfaces of an element, the one that decides its group first
    */
    virtual void addSectorsOf(long element, ArrayList<long> &sectors) const = 0;
    /**
    The surfaces of some elements, owned by the caller
    */
    virtual DoomMapSurfaces *surfacesOf(const ArrayList<long> &elements) const = 0;

    void drawElements(Camera *camera, const RendererConfiguration *quality);
    void releaseElements();

  public:
    ~OpenGL1DoomSurfaceRenderer();

    /**
    The tic, from 0, of the animations of the images
    */
    void setAnimationTic(long tic);
    /**
    Whether some surface scrolls
    */
    BOOLEAN hasScrollingSurfaces() const;
    long getTriangleCount() const;
};

inline OpenGL1DoomSurfaceRenderer::Batch::Batch()
    : image(-1), lightLevel(0), scrolling(FALSE), positions(), uvs(), triangles()
{
}

inline OpenGL1DoomSurfaceRenderer::Batch::Batch(long inImage, long inLightLevel, BOOLEAN inScrolling)
    : image(inImage), lightLevel(inLightLevel), scrolling(inScrolling), positions(), uvs(), triangles()
{
}

inline long OpenGL1DoomSurfaceRenderer::Batch::getImage() const
{
    return image;
}

inline long OpenGL1DoomSurfaceRenderer::Batch::getLightLevel() const
{
    return lightLevel;
}

inline BOOLEAN OpenGL1DoomSurfaceRenderer::Batch::isScrolling() const
{
    return scrolling;
}

inline OpenGL1DoomSurfaceRenderer::Piece::Piece()
    : geometry(NULL), gpuMesh(NULL), image(-1), texturedMaterial(), plainMaterial(), scrollWidth(0), scroll(0)
{
}

inline OpenGL1DoomSurfaceRenderer::Piece::Piece(TriangleMesh *inGeometry, long inImage, const SimpleMaterial &inTextured,
                                                const SimpleMaterial &inPlain, long inScrollWidth)
    : geometry(inGeometry), gpuMesh(NULL), image(inImage), texturedMaterial(inTextured), plainMaterial(inPlain),
      scrollWidth(inScrollWidth), scroll(0)
{
}

inline TriangleMesh *OpenGL1DoomSurfaceRenderer::Piece::getGeometry() const
{
    return geometry;
}

inline OpenGL1MeshRenderer::Mesh *OpenGL1DoomSurfaceRenderer::Piece::getGpuMesh() const
{
    return gpuMesh;
}

inline void OpenGL1DoomSurfaceRenderer::Piece::setGpuMesh(OpenGL1MeshRenderer::Mesh *mesh)
{
    gpuMesh = mesh;
}

inline BOOLEAN OpenGL1DoomSurfaceRenderer::Piece::isScrolling() const
{
    return scrollWidth > 0;
}

inline long OpenGL1DoomSurfaceRenderer::Piece::getImage() const
{
    return image;
}

inline const SimpleMaterial &OpenGL1DoomSurfaceRenderer::Piece::getTexturedMaterial() const
{
    return texturedMaterial;
}

inline const SimpleMaterial &OpenGL1DoomSurfaceRenderer::Piece::getPlainMaterial() const
{
    return plainMaterial;
}

inline const DoomMap &OpenGL1DoomSurfaceRenderer::getMap() const
{
    return map;
}

inline void OpenGL1DoomSurfaceRenderer::setAnimationTic(long tic)
{
    animationTic = tic;
}

inline long OpenGL1DoomSurfaceRenderer::getTriangleCount() const
{
    return triangleCount;
}

#endif
