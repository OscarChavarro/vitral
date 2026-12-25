package vsdk.toolkit.media.image;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.MediaEntity;
import vsdk.toolkit.media.palette.RGBColorPalette;

/**
This class represents a depth map. A depth map can be used to:
<UL>
<LI> Represent how far a pixel in the color buffer is from the camera. This
is useful as part of visualization algorithms like ZBuffer.
<LI> Represent Light maps. Light maps are useful in two pass algorithms for
shadow approximation.
</UL>
*/
public class ZBuffer extends MediaEntity {
    @Serial private static final long serialVersionUID = 20060502L;

    private float[] depth;
    private int xSize;
    private int ySize;
    // Allocates the depth array (null: the heap)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this buffer.
    private transient ArrayAllocator arrayAllocatorRef;

    /**
    Consructs a Z buffer with the specified parameters; the depth data is
    initialized to value 0.0
    @param width The width of the z buffer
    @param height The height of the z buffer
    */
    /**
    The allocator of the depth array: the depths move to an array of the
    given allocator now (the constructors allocate them, with the heap), and
    `setZBuffer` uses it too
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this buffer.
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        arrayAllocatorRef = inArrayAllocatorRef;
        float[] moved = getArrayAllocator().allocateFloat32(depth.length);
        System.arraycopy(depth, 0, moved, 0, depth.length);
        depth = moved;
    }

    /** @return the allocator of the buffer, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the
    /// setter.
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocatorRef != null ? arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    @Override
    public int getSizeInBytes()
    {
        return xSize * ySize * FLOAT_SIZE_IN_BYTES + 2 * INT_SIZE_IN_BYTES +
            2 * POINTER_SIZE_IN_BYTES;
    }

    public ZBuffer(int width, int height) {
        xSize = width;
        ySize = height;
        depth = getArrayAllocator().allocateFloat32(xSize*ySize);
    }

    /**
    Creates a z buffer given the z buffer's raw data. The stored z buffer will have
    an inverse row order than that of the parameter's data
    @param width The width of the z buffer and the parameter input data
    @param height The height of the z buffer and the parameter input data
    @param depRef The z buffer data to store in this z buffer
    */
    /// BORROW: `depRef`: valid during the call.
    public ZBuffer(float[] depRef, int width, int height) {
        xSize = width;
        ySize = height;
        depth = getArrayAllocator().allocateFloat32(width*height);

        int pos = 0;
        for (int y = ySize - 1; y >= 0; y--) {
            for (int x = 0; x < xSize; x++) {
                depth[xSize*y+x] = depRef[pos];
                pos++;
            }
        }
    }

    /**
    Returns the width of this z buffer
    @return The width of this z buffer
    */
    public int getXSize()
    {
        return xSize;
    }

    /**
    Returns the height of this z buffer
    @return The height of this z buffer
    */
    public int getYSize()
    {
        return ySize;
    }

    /**
    This method returns the Z buffer data stored in this depth map
    @return The Z buffer data stored in this depth map
    */
    /// OWN (return): new array, or null when it is empty; the caller holds it.
    public float[] getZBuffer() {
        return depth;
    }

    /**
    Returns the depth value of the Z buffer at the specified position
    @param x the horizontal position of the value to return
    @param y the vertical position of the value to return
    @return The depth value of the z buffer at the specified position
    */
    public float getZ(int x, int y) {
        int pos = (xSize * y) + x;
        return depth[pos];
    }

    /**
    Sets this Z buffer data with that of the input parameter
    @param dep The data to store in this z buffer
    */
    public void setZBuffer(float[] dep) {
        depth = getArrayAllocator().allocateFloat32(dep.length);

        //System.arraycopy(dep, 0, depth, 0, dep.length);
        for (int i = 0; i < dep.length; i++) {
            depth[i] = dep[i];
        }
    }

    /**
    Sets the Z buffer value from the input parameter in a specified position
    @param x the horizontal position of the value to change
    @param y the vertical position of the value to change
    @param v The value to replace in the z buffer
    */
    public void setZ(int x, int y, float v) {
        int pos = (xSize * y) + x;
        depth[pos] = v;
    }

    /**
    This method converts this Z buffer into an RGBImageUncompressed using the specified
    ColorPalette
    */
    /// OWN (return): new object; the caller holds it.
    public IndexedColorImageUncompressed exportIndexedColorImage() {
        /// OWN: returned to the caller.
        IndexedColorImageUncompressed image = new IndexedColorImageUncompressed();
        image.init(xSize, ySize);
        int pos = 0;
        int val;

        for (int y = 0; y <image.getYSize(); y++) {
            for (int x = 0; x < image.getXSize(); x++) {
                float f = depth[pos];
                if ( f < 0.0 ) f = 0.0f;
                if ( f > 1.0 ) f = 1.0f;
                val = (int)(f * 255.0);
                image.putPixel(x, y, VSDK.unsigned8BitInteger2signedByte(val));
                pos++;
            }
        }
        return image;
    }

    private static byte colorByte(double component)
    {
        return VSDK.unsigned8BitInteger2signedByte((int)(component*256));
    }

    /**
    This method converts this Z buffer into an RGBImageUncompressed using the specified
    ColorPalette
    @param pRef The color palete used to convert this z buffer into an RGBImageUncompressed
    @return An RGBAImageUncompressed that represents this z buffer
    */
    /// BORROW: `pRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportRGBImage(RGBColorPalette pRef) {
        /// OWN: returned to the caller.
        RGBImageUncompressed image = new RGBImageUncompressed();
        image.init(xSize, ySize);
        int pos = 0;

        /// OWN: used only in this method; released at its end.
        ColorRgb c;

        for (int y = 0; y <image.getYSize(); y++) {
            for (int x = 0; x < image.getXSize(); x++) {
                float f = depth[pos];
                if ( f < 0.0 ) f = 0.0f;
                if ( f > 1.0 ) f = 1.0f;
                c = pRef.evalLinear(f);
                image.putPixel(x, y,
                    colorByte(c.r()), colorByte(c.g()), colorByte(c.b()));
                pos++;
            }
        }
        return image;
    }

    /**
    This method converts this Z buffer into an RGBAImageUncompressed using the specified
    ColorPalette
    @param pRef The color palete used to convert this Z buffer into an RGBAImageUncompressed
    @return An RGBAImageUncompressed that represents this Z buffer
    */
    /// BORROW: `pRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed exportRGBAImage(RGBColorPalette pRef) {
        /// OWN: returned to the caller.
        RGBAImageUncompressed image = new RGBAImageUncompressed();
        image.init(xSize, ySize);
        int pos = 0;

        /// OWN: used only in this method; released at its end.
        ColorRgb c;

        for (int y = 0; y <image.getYSize(); y++) {
            for (int x = 0; x < image.getXSize(); x++) {
                float f = depth[pos];
                if ( f < 0.0 ) f = 0.0f;
                if ( f > 1.0 ) f = 1.0f;
                c = pRef.evalLinear(f);
                image.putPixel(x, y,
                    colorByte(c.r()), colorByte(c.g()), colorByte(c.b()));
                pos++;
            }
        }
        return image;
    }

}
