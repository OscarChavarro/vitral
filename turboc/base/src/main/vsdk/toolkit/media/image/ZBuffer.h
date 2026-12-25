#ifndef __Z_BUFFER__
#define __Z_BUFFER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/media/MediaEntity.h"

class ArrayAllocator;
class IndexedColorImageUncompressed;
class RGBAImageUncompressed;
class RGBColorPalette;
class RGBImageUncompressed;
/**
This class represents a depth map. A depth map can be used to:
  - Represent how far a pixel in the color buffer is from the camera. This
    is useful as part of visualization algorithms like ZBuffer.
  - Represent Light maps. Light maps are useful in two pass algorithms for
    shadow approximation.
*/
class ZBuffer : public MediaEntity {

private:
    ArrayList<float> depth;
    // Allocates the depth array (not owned)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this buffer; never deleted.
    ArrayAllocator *arrayAllocatorRef;
    int xSize;
    int ySize;

public:
    static const Class CLASS;
    /// BORROW (return): address of `CLASS`; never deleted by the caller.
    virtual const Class *getClass() const;

    /**
    Constructs a Z buffer with the specified parameters; the depth data is
    initialized to value 0.0
    @param width The width of the z buffer
    @param height The height of the z buffer
    */
    ZBuffer(int width, int height);

    /**
    Creates a z buffer given the z buffer's raw data. The stored z buffer will have
    an inverse row order than that of the parameter's data
    @param depRef The z buffer data to store in this z buffer
    @param width The width of the z buffer and the parameter input data
    @param height The height of the z buffer and the parameter input data
    */
    /// BORROW: `depRef`: valid during the call; never deleted here.
    ZBuffer(float* depRef, int width, int height);

    virtual ~ZBuffer();

    /**
    The allocator of the depth array: the depths move to an array of the
    given allocator now (the constructors allocate them, with the heap; not
    owned)
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this buffer; never
    /// deleted here.
    void setArrayAllocator(ArrayAllocator *inArrayAllocatorRef);
    /** @return the allocator, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the
    /// setter; never deleted here.
    ArrayAllocator *getArrayAllocator() const;
    virtual int getSizeInBytes() const;

    /**
    Returns the width of this z buffer
    @return The width of this z buffer
    */
    int getXSize() const;

    /**
    Returns the height of this z buffer
    @return The height of this z buffer
    */
    int getYSize() const;

    /**
    This method returns the Z buffer data stored in this depth map
    @return The Z buffer data stored in this depth map
    */
    /// OWN (return): new array, or null when it is empty; the caller releases it with `delete[]`.
    float* getZBuffer() const;

    /**
    The depth values themselves (no copy), in the order of `getZBuffer`: to
    read or modify the depth map without copying it (as `getZBuffer` does in
    the Java version).
    @return the depth values of this map, owned by it
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends;
    /// never deleted by the caller.
    float* getZBufferDirectBuffer();

    /**
    This method returns the depth value at the specified position
    @param x x coordinate
    @param y y coordinate
    @return the depth value at position (x, y)
    */
    float getDepth(int x, int y) const;

    /**
    This method sets the depth value at the specified position
    @param x x coordinate
    @param y y coordinate
    @param value the depth value to set
    */
    void setDepth(int x, int y, float value);

    /**
    Returns a copy of this z buffer
    @return a new copy of this z buffer
    */
    /// OWN (return): new object; the caller deletes it.
    ZBuffer* clone() const;

    /**
    This method converts this Z buffer into a gray level image, with depths
    clamped to [0, 1].
    @return a new image, owned by the caller
    */
    /// OWN (return): new object; the caller deletes it.
    IndexedColorImageUncompressed* exportIndexedColorImage() const;

    /**
    This method converts this Z buffer into an RGBImageUncompressed using the
    specified ColorPalette
    @param pRef The color palete used to convert this z buffer into an
    RGBImageUncompressed
    @return a new image that represents this z buffer, owned by the caller
    */
    /// BORROW: `pRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    RGBImageUncompressed* exportRGBImage(const RGBColorPalette* pRef) const;

    /**
    This method converts this Z buffer into an RGBAImageUncompressed using
    the specified ColorPalette
    @param pRef The color palete used to convert this Z buffer into an
    RGBAImageUncompressed
    @return a new image that represents this Z buffer, owned by the caller
    */
    /// BORROW: `pRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    RGBAImageUncompressed* exportRGBAImage(const RGBColorPalette* pRef) const;
};

#endif
