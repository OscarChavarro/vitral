package vsdk.toolkit.media.image;
import java.io.IOException;
import java.io.ObjectInputStream;
import java.io.ObjectOutputStream;
import java.io.Serial;
import java.nio.ByteBuffer;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.io.FilePersistenceElement;

/**
Current class is a specific low level implementation of an uncompressed
16 bits per pixel image over a byte array: a gray level and its transparency.
It also holds any other image of two channels of 8 bits by pixel.

Pixel coordinates have their origin on the upper left corner. In memory, as in
`RGBAImageUncompressed`, rows are ordered from the bottom one to the top one,
and from left to right on each row: `getRawImage`, `getRawImageDirectBuffer`
and `setRawImage` use that order.
*/
public class GrayAlphaImageUncompressed extends Image
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20261228L;

    private static final int BYTES_PER_PIXEL = 2;

    transient private ByteBuffer data;
    private int xSize;
    private int ySize;

    public GrayAlphaImageUncompressed()
    {
        data = null;
        xSize = 0;
        ySize = 0;
    }

    @Override
    public int getSizeInBytes()
    {
        return xSize * ySize * BYTES_PER_PIXEL + 2 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
    }

    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image.
    @Override
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        super.setArrayAllocator(inArrayAllocatorRef);
        if ( data != null ) {
            ByteBuffer source = data.duplicate();
            ByteBuffer moved = getArrayAllocator().allocateUint8Buffer(source.capacity());
            source.clear();
            moved.put(source);
            moved.rewind();
            data = moved;
        }
    }

    /// The arrays of the allocators come filled with zeros
    @Override
    public boolean init(int width, int height)
    {
        data = null;
        return initNoFill(width, height);
    }

    @Override
    public boolean initNoFill(int width, int height)
    {
        if ( data != null && width == xSize && height == ySize ) {
            data.rewind();
            return true;
        }
        try {
            data = getArrayAllocator().allocateUint8Buffer(width * height * BYTES_PER_PIXEL);
            data.rewind();
        }
        catch ( Exception e ) {
            data = null;
            return false;
        }
        xSize = width;
        ySize = height;
        return true;
    }

    private int pixelBaseIndex(int x, int y)
    {
        return ((ySize - 1 - y) * xSize + x) * BYTES_PER_PIXEL;
    }

    public void putPixel(int x, int y, byte gray, byte alpha)
    {
        int index = pixelBaseIndex(x, y);
        data.put(index, gray);
        data.put(index + 1, alpha);
    }

    /// The gray is the average of the three components, and the pixel is opaque
    /// BORROW: `pRef`: valid during the call.
    @Override
    public void putPixelRgb(int x, int y, RGBPixel pRef)
    {
        int sum = VSDK.signedByte2unsignedInteger(pRef.getR()) + VSDK.signedByte2unsignedInteger(pRef.getG()) +
            VSDK.signedByte2unsignedInteger(pRef.getB());
        putPixel(x, y, VSDK.unsigned8BitInteger2signedByte(sum / 3), (byte)255);
    }

    public byte getGray(int x, int y)
    {
        return data.get(pixelBaseIndex(x, y));
    }

    public byte getAlpha(int x, int y)
    {
        return data.get(pixelBaseIndex(x, y) + 1);
    }

    /// OWN (return): new object; the caller holds it.
    @Override
    public RGBPixel getPixelRgb(int x, int y)
    {
        /// OWN: returned to the caller.
        RGBPixel p = new RGBPixel();
        getPixelRgb(x, y, p);
        return p;
    }

    /// BORROW: `pRef`: valid during the call.
    @Override
    public void getPixelRgb(int x, int y, RGBPixel pRef)
    {
        byte gray = getGray(x, y);
        pRef.setR(gray);
        pRef.setG(gray);
        pRef.setB(gray);
    }

    @Override
    public int getXSize()
    {
        return xSize;
    }

    @Override
    public int getYSize()
    {
        return ySize;
    }

    @Override
    public int getBytesPerPixel()
    {
        return BYTES_PER_PIXEL;
    }

    /// OWN (return): new array, or null when it is empty; the caller holds it.
    public byte[] getRawImage()
    {
        if ( data == null || data.capacity() == 0 ) {
            return null;
        }
        /// OWN: returned to the caller.
        byte[] copy = new byte[data.capacity()];
        data.get(0, copy);
        return copy;
    }

    /**
    The pixels themselves (no copy), in the order of `getRawImage`: to read
    or modify the image without copying it. Null if not initialized.
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    @Override
    public ByteBuffer getRawImageDirectBuffer()
    {
        if ( data == null ) {
            return null;
        }
        data.rewind();
        return data;
    }

    /**
    Replaces the image with a copy of the given pixels, which must be in the
    order described in the class header.
    @param xSize image width
    @param ySize image height
    @param dataRef xSize*ySize*2 bytes
    */
    /// BORROW: `dataRef`: valid during the call.
    public void setRawImage(int xSize, int ySize, byte[] dataRef)
    {
        if ( dataRef.length != xSize*ySize*BYTES_PER_PIXEL ) {
            throw new IllegalArgumentException("Expected " + xSize*ySize*BYTES_PER_PIXEL +
                " bytes for a " + xSize + "x" + ySize + " gray and alpha image, but got " +
                dataRef.length);
        }
        initNoFill(xSize, ySize);
        data.put(0, dataRef);
    }

    private void writeObject(ObjectOutputStream out) throws IOException
    {
        try {
            FilePersistenceElement.writeSignedShortBE(out, xSize);
            FilePersistenceElement.writeSignedShortBE(out, ySize);
            byte[] copy = getRawImage();
            if ( copy != null ) {
                FilePersistenceElement.writeBytes(out, copy);
            }
        }
        catch ( Exception e ) {
            throw new IOException("Error in custom GrayAlphaImageUncompressed writeObject");
        }
    }

    private void readObject(ObjectInputStream in) throws Exception
    {
        int width = FilePersistenceElement.readSignedShortBE(in);
        int height = FilePersistenceElement.readSignedShortBE(in);

        initNoFill(width, height);
        byte[] copy = new byte[width * height * BYTES_PER_PIXEL];
        FilePersistenceElement.readBytes(in, copy);
        data.put(0, copy);
    }
}
