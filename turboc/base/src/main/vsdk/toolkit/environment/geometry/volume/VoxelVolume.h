#ifndef __VOXEL_VOLUME__
#define __VOXEL_VOLUME__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/geometry/volume/Solid.h"
class ArrayAllocator;
class IndexedColorImageUncompressed;
class Ray;
class RayHit;
class Matrix4x4d;

class VoxelVolume : public Solid {

    /**
    Index of the voxel which contains the given coordinate of the volume cube
    (from -1 to 1) along an axis with `size` voxels. The end of the cube
    belongs to its last voxel.
    */
    static int getContainingIndex(double coordinate, int size);

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /** Default lowest value of a voxel considered part of the solid */
    enum { DEFAULT_THRESHOLD = 127 };

private:
    /** Smallest ray direction component not considered parallel to an axis */
    static const double PARALLEL_EPSILON;

    /// OWN: deleted in `VoxelVolume::init`, `VoxelVolume::~VoxelVolume`.
    IndexedColorImageUncompressed** data;
    int xSize;
    int ySize;
    int zSize;
    int threshold;
    // Allocates the voxels of the slices (not owned)
    /// BORROW: allocator of the caller or the shared `HeapArrayAllocator`; must outlive this
    /// object; never deleted here.
    ArrayAllocator *arrayAllocatorRef;

    /**
    Face of a voxel entered by a ray.
    */
    struct VoxelFaceHit {
        /** Distance along the ray to the face */
        double t;
        /** Axis perpendicular to the face (0: x, 1: y, 2: z) */
        int axis;
        /** Sign of the outer normal of the face along its axis */
        int side;
    };

    BOOLEAN traceFirstFilledVoxel(const Ray& ray, VoxelFaceHit& outHit) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    static void fillSurfaceData(const Ray& hitRay, const VoxelFaceHit& hit,
                                RayHit* outDataRef);

public:
    VoxelVolume();
    virtual ~VoxelVolume();

    int getXSize() const;
    int getYSize() const;
    int getZSize() const;

    /**
    @return lowest value of a voxel considered part of the solid (by the ray
    intersection and by the renderers)
    */
    int getThreshold() const;

    /**
    @param threshold lowest value of a voxel considered part of the solid
    */
    void setThreshold(int threshold);

    /**
    @param x voxel index along X
    @param y voxel index along Y
    @param z voxel index along Z
    @return true if the voxel is inside the volume and its value reaches the
    threshold
    */
    BOOLEAN isFilled(int x, int y, int z) const;

    /**
    The allocator of the slices (not owned): the slices the volume holds move
    their voxels to it now, and the slices of the next `init` use it too
    */
    /// BORROW: `inArrayAllocatorRef`: kept in attribute `arrayAllocatorRef` (see its owner); never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /** @return the allocator, `HeapArrayAllocator` by default */
    /// BORROW (return): attribute `arrayAllocatorRef`; never deleted by the caller.
    ArrayAllocator *getArrayAllocator() const;
    /**
    Bytes of the volume: its slices and its fixed fields
    @return size in bytes
    */
    virtual int getSizeInBytes() const;

    BOOLEAN init(int xSize, int ySize, int zSize);

    void putVoxel(int x, int y, int z, char val);
    int getVoxel(int x, int y, int z) const;

    Vector3Dd getVoxelPosition(int x, int y, int z) const;
    int getNearestIFromX(double x) const;
    int getNearestJFromY(double y) const;
    int getNearestKFromZ(double z) const;

    int getVoxelAtPosition(double x, double y, double z) const;
    int getVoxelAtPosition(const Vector3Dd& p) const;
    void putVoxelAtPosition(double x, double y, double z, char val);
    void putVoxelAtPosition(const Vector3Dd& p, char val);

    virtual void getBounds(GeometryBounds& result) const;
    /// OWN (return): new object; the caller deletes it.
    virtual double* getMinMax() const;
    /// OWN (return): new object; the caller deletes it.
    Ray* doIntersectionFirstHit(const Ray& inOutRay) const;
    /// BORROW: `outHitRef`: valid during the call; never deleted here.
    virtual BOOLEAN doIntersectionFirstHit(const Ray& inRay, RayHit* outHitRef) const;
    /// BORROW: `outDataRef`: valid during the call; never deleted here.
    virtual void doExtraInformation(const Ray& inRay, double inT, RayHit* outDataRef) const;

    /// BORROW: `minmaxRef`: valid during the call; never deleted here.
    static Matrix4x4d getTransformFromVoxelFrameToMinMax(const double minmaxRef[6]);
    virtual Vector3Dd doCenterOfMass();

    //= Boundary representation =========================================

    /// The default export samples at most this number of voxels along each
    /// axis
    enum { DEFAULT_EXPORT_MAXIMUM_SAMPLES = 32 };

    /**
    Polyhedral approximation sampling at most
    `DEFAULT_EXPORT_MAXIMUM_SAMPLES` voxels along each axis (see
    `exportToPolyhedralBoundedSolid(int)`).
    */
    /// OWN (return): new solid or null; the caller deletes it, except a `PolyhedralBoundedSolid`,
    /// which returns itself.
    virtual PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid();

    /**
    Polyhedral approximation of the voxels that reach the threshold, built
    with Euler operators by `PolyhedralBoundedSolidFieldConstructions`: the
    voxel values are taken as samples at the voxel centers (the field is
    `threshold - 0.5 - value`, negative for the filled voxels), surrounded by
    a layer of empty samples, so the surface is closed and passes half way
    between filled and empty voxel centers.
    @param step sampling step (at least 1): 1 uses every voxel, 2 every other
    one along each axis, and so on, for coarser approximations
    @return a new polyhedral approximation, owned by the caller, or null if
    there are no filled voxels
    */
    /// OWN (return): new solid, null when it can not be built; the caller deletes it.
    PolyhedralBoundedSolid* exportToPolyhedralBoundedSolid(int step);
private:
    // Not copyable: declared and not defined
    VoxelVolume(const VoxelVolume&);
    VoxelVolume& operator=(const VoxelVolume&);
};

#endif
