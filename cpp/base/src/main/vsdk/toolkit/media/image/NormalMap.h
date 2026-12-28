#ifndef __NORMAL_MAP__
#define __NORMAL_MAP__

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

public:
    /// How a component of a normal, from -1 to 1, is kept in a byte
    enum class ColorEncoding {
        /// From 0 to 255, rounded down: 0 is 127, a little less than its place
        FULL_RANGE,
        /// From 1 to 255, around 128: 0 is 128, as in the maps of normals for the register
        /// combiners and the texture combiners (`GL_DOT3_RGB`) of the first graphics cards
        CENTERED
    };

private:
    int xSize;
    int ySize;
    // Three values (x, y, z) per texel, row by row
    java::ArrayList<double> data;
    // Allocates `data` (not owned)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this map; never deleted.
    ArrayAllocator *arrayAllocatorRef;

    /// OWN: deleted in the destructor, and in `setBumpMapScale` when it is replaced.
    Vector3Dd* bumpMapScale;

public:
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
    virtual int getSizeInBytes() const override;

    bool init(int width, int height);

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
    RGBImageUncompressed* exportToRgbImage(ColorEncoding encoding = ColorEncoding::FULL_RANGE) const;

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

    /**
    The normals of an image of heights, from the difference between the two
    neighbors of each pixel: with a scale of (2s, 2s, 1), a difference of 1
    (0 to 255) gives a slope of s
    @param inScale one with a component that is not positive is replaced by
    the proportions of the image
    @param repeated true for heights that repeat without a seam, as the ones
    of a texture with `GL_REPEAT`: the neighbors of the last column (or row)
    are in the first one. If false, the borders copy the normals beside them
    @return the scale used
    */
    /// BORROW: `inBumpmapRef`: valid during the call; never deleted here.
    Vector3Dd importBumpMap(IndexedColorImageUncompressed* inBumpmapRef, const Vector3Dd& inScale,
        bool repeated = false);
    /// OWN (return): new object; the caller deletes it.
    NormalMap* clone() const;
};

#endif
