#ifndef __TRIANGLE_MESH__
#define __TRIANGLE_MESH__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.h"
#include "vsdk/toolkit/environment/geometry/surface/Surface.h"
class ArrayAllocator;
class Vertex;
class Triangle;
class SimpleMaterial;
class Image;
class Ray;
class RayHit;
class TriangleMeshGroup;
class InfinitePlane;

class TriangleMesh : public Surface {
private:
    java::String name;
    // Whether raster renderers must draw both windings of this surface. MIT
    // .ray scenes use two-sided triangle intersection, so their imported
    // meshes set this flag to keep the GPU result consistent with raytracing.
    bool doubleSided;

    java::ArrayList<double> vertexPositions;
    java::ArrayList<double> vertexNormals;
    java::ArrayList<double> vertexBinormals;
    java::ArrayList<double> vertexTangents;
    java::ArrayList<double> vertexColors;
    java::ArrayList<bool> vertexSelections;
    java::ArrayList<double> vertexUvs;

    java::ArrayList< java::ArrayList<int> > incidentTrianglesPerVertexArray;

    java::ArrayList<int> triangleIndexes;
    java::ArrayList<double> triangleNormals;

    /// The materials that `materialRanges` index.
    /// BORROW: materials of the caller, of `ownedMaterials` or of
    /// `TriangleMeshGroup::ownedMaterials`; never deleted through this list.
    java::ArrayList<SimpleMaterial*> materials;
    /// The materials this mesh deletes, each one once (see `setOwnsMaterials`); a copy of the mesh
    /// does not own them.
    /// OWN: elements deleted in `TriangleMesh::deleteOwnedMaterials`.
    java::ArrayList<SimpleMaterial*> ownedMaterials;
    /// BORROW: images of the scene or of `TriangleMeshGroup::ownedTextures`; never deleted by this
    /// mesh.
    java::ArrayList<Image*> textures;

    java::ArrayList< java::ArrayList<int> > textureRanges;
    java::ArrayList< java::ArrayList<int> > materialRanges;

    // Optional ray acceleration structure, see prepareAccelerationStructure
    TriangleAccelerationStructureSlot accelerationStructure;
    // Allocates the vertex and triangle arrays and, through the structures
    // built by prepareAccelerationStructure, their arrays (not owned)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object; never deleted here.
    ArrayAllocator *arrayAllocatorRef;

    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void interpolateTriangleData(int triangleIndex, double u, double v, RayHit* outHitRef, const Vector3Dd& rayDirection) const;
    Vector3Dd faceNormal(int triangleIndex) const;
    /// BORROW: `outHitRef`, `outTriangleIndexRef`, `workspaceRef`: valid during the call; never
    /// deleted here.
    bool doIntersectionInternal(const Ray& inRay, RayHit* outHitRef, int* outTriangleIndexRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    void fillTriangleHit(const Ray& inRay, int triangle, double t, double u, double v, RayHit* outHitRef) const;
    bool getTrianglePoints(int index, Vector3Dd& p0, Vector3Dd& p1, Vector3Dd& p2) const;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    void fillTypedDetail(const Ray& ray, double t, int face, double u, double v,
        const Vector3Dd& p0, const Vector3Dd& p1, const Vector3Dd& p2,
        bool normalReversed, RayHit* hitRef) const;

    /// OWN (return): new object; the caller deletes it.
    double* calculateMinMaxPositions() const;

    void compactVertexArray(java::ArrayList<double>& values, int size, const java::ArrayList<bool>& used, int n);
    /// Deletes the owned materials that `keptRef` does not list; null deletes all of them
    /// BORROW: `keptRef`: valid during the call; never deleted here.
    void deleteOwnedMaterials(const java::ArrayList<SimpleMaterial*>* keptRef);
    static void moveRanges(java::ArrayList< java::ArrayList<int> >& ranges, const java::ArrayList<int>& triangleMap);
    void appendCutVertices(java::ArrayList<double>& values, int size, int n, const java::ArrayList<int>& cutEdges,
                           const java::ArrayList<double>& cutParameters);

public:
    TriangleMesh();
    TriangleMesh(const TriangleMesh& other);
    /** As the copy constructor, this mesh borrows the materials of `other` */
    TriangleMesh& operator=(const TriangleMesh& other);
    ~TriangleMesh();

    /// OWN (return): new object; the caller deletes it.
    TriangleMesh* clone() const;
    // Mathematical copy; scene-owned materials and textures are not copied.
    /// OWN (return): new object; the caller deletes it.
    Geometry* copyGeometry() const override;
    /// BORROW: `hitRef`, `boundaryRef`: valid during the call; never deleted here.
    RayFirstHitStatus queryFirstHit(const Ray& ray, const RayCrossingQuery& query,
        RayHit* hitRef, RayBoundary* boundaryRef = nullptr) const override;
    /// BORROW: `hitRef`: valid during the call; never deleted here.
    RayFirstHitStatus querySurfaceDetail(const Ray& ray, const RayBoundary& boundary,
        RayHit* hitRef) const override;
    RayCrossingSupport emitRayCrossings(const Ray& ray, const RayCrossingQuery& query,
        RayCrossingSink& sink) const override;

    java::String getName() const;
    void setName(const java::String& name);
    bool isDoubleSided() const;
    void setDoubleSided(bool doubleSided);

    void getVertexAt(int i, Vertex& vertex) const;

    void initVertexPositionsArray(int n);
    void initVertexNormalsArray();
    void initVertexBinormalsArray();
    void initVertexTangentsArray();
    void initVertexColorsArray();
    void initVertexUvsArray();
    void initIncidentTrianglesPerVertexArray();

    void detachColors();
    void detachNormals();
    void detachUvs();

    void setVertexes(const java::ArrayList<Vertex>& vertexes, bool withNormals, bool withBinormals, bool withTangents, bool withUvs);

    void initTriangleArrays(int n);
    void setTriangles(const java::ArrayList<Triangle>& triangles);

    void setTextures(const java::ArrayList<Image*>& textures);
    /**
    Replaces the materials; the new ones are borrowed. Owned materials that
    are not in the new list are deleted.
    */
    /// BORROW: elements of `materials`: must outlive this mesh, unless `setOwnsMaterials(true)`
    /// gives them to it.
    void setMaterials(const java::ArrayList<SimpleMaterial*>& materials);
    /**
    @param owns true gives the current materials to this mesh, which deletes
    them; false gives the owned ones back to the caller
    */
    void setOwnsMaterials(bool owns);

    void setVertexAt(int i, const Vertex& vertex);
    void setTriangleAt(int i, const Triangle& triangle);

    int getNumVertices() const;
    int getNumTriangles() const;

    java::ArrayList<bool>& getVertexSelections();

    java::ArrayList<double>& getVertexPositions();
    const java::ArrayList<double>& getVertexPositionsView() const { return vertexPositions; }
    java::ArrayList<double>& getVertexNormals();
    java::ArrayList<double>& getVertexBinormals();
    java::ArrayList<double>& getVertexTangents();
    java::ArrayList<double>& getVertexColors();
    java::ArrayList<double>& getVertexUvs();
    java::ArrayList<int>& getTriangleIndexes();
    java::ArrayList<double>& getTriangleNormals();
    const java::ArrayList<int>& getTriangleIndexesView() const { return triangleIndexes; }
    const java::ArrayList<double>& getTriangleNormalsView() const { return triangleNormals; }

    java::ArrayList<SimpleMaterial*>& getMaterials();
    java::ArrayList<Image*>& getTextures();
    /// BORROW (return): element of `textures`; never deleted by the caller.
    Image* getTextureAt(int index) const;
    /// BORROW: `imageRef`: image of the caller; must outlive this mesh; never deleted here.
    void setTextureAt(int index, Image* imageRef);

    java::ArrayList< java::ArrayList<int> >& getTextureRanges();
    java::ArrayList<int> getTextureRangeAt(int spanRange) const;
    void setTextureRanges(const java::ArrayList< java::ArrayList<int> >& ranges);

    java::ArrayList< java::ArrayList<int> >& getMaterialRanges();
    java::ArrayList<int> getMaterialRangeAt(int spanRange) const;
    void setMaterialRanges(const java::ArrayList< java::ArrayList<int> >& ranges);

    /**
    @return the index in `getMaterials` of the material of a triangle, by the
    material ranges (0 for a triangle outside them), or -1 without materials
    */
    int getMaterialIndexOfTriangle(int triangleIndex) const;
    /** @return the texture of a triangle, by the texture ranges, or null */
    /// BORROW (return): element of `textures`; never deleted by the caller.
    Image* getTextureOfTriangle(int triangleIndex) const;

    void calculateNormals();
    void reorientateNormals();

    /**
    Makes `doIntersectionFirstHit` use the given method: builds its
    acceleration structure (single threaded) unless one of the same method
    is already built for the current sizes; `BRUTE_FORCE` releases it. Also
    computes missing triangle normals. Call it before tracing from several
    threads: afterwards, calls with the same method only read. The result of
    the intersection does not depend on the method.

    The structure is a snapshot: the mutators of this class release it, but
    writes through the non const array getters (`getVertexPositions`,
    `getTriangleIndexes`) do not, so call `releaseAccelerationStructure` or
    this method again after them.
    */
    void prepareAccelerationStructure(TriangleMeshAccelerationMethod method);
    void releaseAccelerationStructure();

    /**
    The allocator of the arrays of the mesh (not owned): the vertex and
    triangle arrays it holds move to arrays of the given allocator now (as
    `ZBuffer` and `HeightFieldSolid` do), and the ones it creates from now on
    (vertex and triangle arrays and the arrays of the acceleration structures
    it builds) use it too. An acceleration structure already built keeps its
    arrays: set the allocator before preparing the mesh. Vertex selections are
    not numeric arrays, and stay where they are.
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner); never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /** @return the allocator of the mesh, `HeapArrayAllocator` by default */
    /// BORROW (return): attribute `arrayAllocatorRef`; never deleted by the caller.
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the mesh: its vertex and triangle arrays and its acceleration
    structure; materials, textures and ranges count as references only
    @return size in bytes
    */
    virtual int getSizeInBytes() const override;
    /** True when the triangle normals are computed and the acceleration
    structure, if any, matches the current sizes: the queries then only
    read prepared data. An unprepared mesh still answers (brute force loop,
    normals evaluated per hit), and its queries never complete it. */
    bool isPrepared() const;
    /** Current structure, null when the brute force loop is used */
    /// BORROW (return): result of `TriangleAccelerationStructureSlot::get`; never deleted by the
    /// caller.
    const TriangleAccelerationStructure* getAccelerationStructure() const;
    /** When a structure built for the current sizes exists: writes what
    `getMinMax` would return, without walking the vertices, and returns
    true */
    /// BORROW: `outMinMaxRef`: valid during the call; never deleted here.
    bool getPreparedMinMax(double* outMinMaxRef) const;

    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOut_Ray) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const override;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    /// BORROW: `workspaceRef`: kept in attribute `workspaceRef` (see its owner); never deleted
    /// here.
    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef,
        RayQueryWorkspace* workspaceRef) const override;
    /// BORROW: `outHitRef`, `outTriangleIndexRef`, `workspaceRef`: valid during the call; never
    /// deleted here.
    bool doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef, int* outTriangleIndexRef,
        RayQueryWorkspace* workspaceRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const override;

    int doContainmentTest(const Vector3Dd& p, double distanceTolerance) override;
    void getBounds(GeometryBounds& result) const override;
    /// OWN (return): new object; the caller deletes it.
    double* getMinMax() const override;

    /// OWN (return): new object; the caller deletes it.
    TriangleMeshGroup* exportToTriangleMeshGroup();

    void compact();
    java::String toString() const;

    void removeSelectedVertices();
    void slice(InfinitePlane& p);
};

#endif
