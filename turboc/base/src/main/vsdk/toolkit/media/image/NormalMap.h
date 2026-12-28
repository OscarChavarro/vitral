#ifndef __NORMAL_MAP__
#define __NORMAL_MAP__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/MediaEntity.h"
class ArrayAllocator;
class Vector3Dd;
class IndexedColorImageUncompressed;
class RGBImageUncompressed;
class RGBAImageUncompressed;

/**
This class represents a normal map, containing normal vectors for each
pixel position.
*/
class NormalMap : public MediaEntity {

private:
    int xSize;
    int ySize;
    // Three values (x, y, z) per texel, row by row
    ArrayList<double> data;
    // Allocates `data` (not owned)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this map; never deleted.
    ArrayAllocator *arrayAllocatorRef;

    /// OWN: deleted in the destructor, and in `setBumpMapScale` when it is replaced.
    Vector3Dd* bumpMapScale;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    NormalMap();
    NormalMap(const NormalMap& other);
    virtual ~NormalMap();

    /**
    The allocator of the normal array (not owned): the normals the map holds
    move to an array of the given allocator now, and the next `init` uses it
    too
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this map; never deleted
    /// here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /** @return the allocator, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the
    /// setter; never deleted here.
    ArrayAllocator *getArrayAllocator() const;
    virtual int getSizeInBytes() const;

    BOOLEAN init(int width, int height);

    int getXSize() const;

    int getYSize() const;

    /// OWN (return): new object; the caller deletes it.
    Vector3Dd* getBumpMapScale() const;

    void setBumpMapScale(const Vector3Dd& scale);

    void putNormal(int i, int j, const Vector3Dd& n);

    /// OWN (return): new object; the caller deletes it.
    Vector3Dd* getNormal(int u, int v) const;

    /**
    Provide a bilinear interpolation scheme for normal vectors.
    @param u u coordinate in [0, 1]
    @param v v coordinate in [0, 1]
    @return interpolated normal
    */
    /// OWN (return): new object; the caller deletes it.
    Vector3Dd* getNormalBiLinear(double u, double v) const;

    /// OWN (return): new object; the caller deletes it.
    enum ColorEncoding { FULL_RANGE, CENTERED };
    RGBImageUncompressed* exportToRgbImage(ColorEncoding encoding = FULL_RANGE) const;

    /**
    Similar to exportToRgbImage, but each pixel is equivalent to a magnitude
    of displacement from <0, 0, 1> normal
    @return a new gray level image owned by the caller, or null if it could
    not be allocated
    */
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* exportToRgbImageGradient() const;

    /**
    Similar to exportToRgbImageGradient, but as a translucent (alpha 128)
    RGBA image
    @return a new image owned by the caller, or null if it could not be
    allocated
    */
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* exportToRgbaImageGradient() const;
    /// BORROW: `inBumpmapRef`: valid during the call; never deleted here.
    Vector3Dd importBumpMap(IndexedColorImageUncompressed* inBumpmapRef, const Vector3Dd& inScale, BOOLEAN repeated = FALSE);
    /// OWN (return): new object; the caller deletes it.
    NormalMap* clone() const;
};

#endif
