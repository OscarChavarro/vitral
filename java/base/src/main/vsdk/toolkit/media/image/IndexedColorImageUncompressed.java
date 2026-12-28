package vsdk.toolkit.media.image;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import java.io.Serial;
import java.nio.ByteBuffer;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.palette.RGBColorPalette;

public class IndexedColorImageUncompressed extends Image
{
    @Serial private static final long serialVersionUID = 20060821L;

    private byte data[];
    private int xSize;
    private int ySize;
    /// OWN: part of this object; released with it and when `setColorTable` replaces it.
    private RGBColorPalette colorTable;


    /**
    Check the general signature contract in superclass method
    Image.init.
    If the recieved colorTable is null, this method creates a 256 level
    grayscale palette.
    */
    /// OWN: `colorTable`: ownership passes to this image; released with it; null for a new gray
    /// palette.
    public IndexedColorImageUncompressed(RGBColorPalette colorTable)
    {
        xSize = 0;
        ySize = 0;
        data = null;
        if ( colorTable != null ) {
            this.colorTable = colorTable;
        }
        else {
            this.colorTable = new RGBColorPalette();
        }
    }

    /**
    Check the general signature contract in superclass method
    Image.init.
    This method creates a 256 level grayscale palette.
    */
    public IndexedColorImageUncompressed()
    {
        xSize = 0;
        ySize = 0;
        data = null;
        this.colorTable = new RGBColorPalette();
    }

    @Override
    public int getSizeInBytes()
    {
        return xSize * ySize + 3 * INT_SIZE_IN_BYTES + POINTER_SIZE_IN_BYTES;
    }

    /** Also moves the pixels the image holds to the new allocator */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image.
    @Override
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        super.setArrayAllocator(inArrayAllocatorRef);
        if ( data != null ) {
            byte[] moved = getArrayAllocator().allocateUint8(data.length);
            System.arraycopy(data, 0, moved, 0, data.length);
            data = moved;
        }
    }

    @Override
    public boolean init(int width, int height)
    {
        try {
          data = getArrayAllocator().allocateUint8(width * height);
          for ( int i = 0; i < width*height; i++ ) {
              data[i] = 0;
          }
        }
        catch ( Exception e ) {
          data = null;
          return false;
        }
        xSize = width;
        ySize = height;
        return true;
    }

    @Override
    public boolean initNoFill(int width, int height)
    {
        try {
          data = getArrayAllocator().allocateUint8(width * height);
          for ( int i = 0; i < width*height; i++ ) {
              data[i] = 0;
          }
        }
        catch ( Exception e ) {
          data = null;
          return false;
        }
        xSize = width;
        ySize = height;
        return true;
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

    /// OWN (return): new array, or null when it is empty; the caller holds it.
    public byte[] getRawImage()
    {
        return data;
    }

    @Override
    public int getBytesPerPixel()
    {
        return 1;
    }

    /// @return true: the first row in memory is the top one
    @Override
    public boolean isRawImageFromTop()
    {
        return true;
    }

    /**
    The pixels themselves (no copy), in the order of `getRawImage`: to read
    or modify the image without copying it. Null if not initialized. Java
    only: it is not a direct buffer, but one over the array of the image.
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    @Override
    public ByteBuffer getRawImageDirectBuffer()
    {
        return data == null ? null : ByteBuffer.wrap(data);
    }

    public void putPixel(int x, int y, byte val)
    {
        int index = xSize*y + x;
        data[index] = val;
    }

    public void putPixel(int x, int y, int val)
    {
        int index = xSize*y + x;
        data[index] = VSDK.unsigned8BitInteger2signedByte(val);
    }

    @Override
    public byte getPixel8bitGrayScale(int x, int y)
    {
        return data[xSize*y + x];
    }

    public int getPixel(int x, int y)
    {
        int index = xSize*y + x;
        return VSDK.signedByte2unsignedInteger(data[index]);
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
        // Indexes beyond the palette take its last color
        int index = Math.min(getPixel(x, y), colorTable.size()-1);
        /// OWN: used only in this method; released at its end.
        ColorRgb color = colorTable.getColorAt(index);

        pRef.setR(VSDK.unsigned8BitInteger2signedByte((int)(color.r()*255.0 + 0.5)));
        pRef.setG(VSDK.unsigned8BitInteger2signedByte((int)(color.g()*255.0 + 0.5)));
        pRef.setB(VSDK.unsigned8BitInteger2signedByte((int)(color.b()*255.0 + 0.5)));
    }

    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end.
    public RGBColorPalette getColorTable()
    {
        return colorTable;
    }

    /// OWN: `p`: ownership passes to this image; released with it; the previous one is not
    /// released.
    public void setColorTable(RGBColorPalette p)
    {
        colorTable = p;
    }

    /// BORROW: `pRef`: valid during the call.
    @Override
    public void putPixelRgb(int x, int y, RGBPixel pRef)
    {
        ColorRgb c = new ColorRgb(
            (double)(VSDK.signedByte2unsignedInteger(pRef.getR())) / 255.0,
            (double)(VSDK.signedByte2unsignedInteger(pRef.getG())) / 255.0,
            (double)(VSDK.signedByte2unsignedInteger(pRef.getB())) / 255.0);

        int index = colorTable.selectNearestIndexToRgb(c);
        putPixel(x, y, index);
    }

    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportToRgbImage()
    {
        /// OWN: returned to the caller.
        RGBImageUncompressed copy;
        int xxSize = getXSize();
        int yySize = getYSize();
        int x, y;
        int source;
        RGBPixel target = new RGBPixel();

        copy = new RGBImageUncompressed();
        copy.init(xxSize, yySize);
        for ( x = 0; x < xxSize; x++ ) {
            for ( y = 0; y < yySize; y++ ) {
                //source = getPixel(x, y);
                //target.r = target.g = target.b = VSDK.unsigned8BitInteger2signedByte(source);
                getPixelRgb(x, y, target);
                copy.putPixel(x, y, target);
            }
        }
        return copy;
    }

    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed exportToRgbaImage()
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed copy;
        int xxSize = getXSize();
        int yySize = getYSize();
        int x, y;
        byte source;
        RGBAPixel target = new RGBAPixel();

        copy = new RGBAImageUncompressed();
        copy.init(xxSize, yySize);
        target.setA(VSDK.unsigned8BitInteger2signedByte(128));
        for ( x = 0; x < xxSize; x++ ) {
            for ( y = 0; y < yySize; y++ ) {
                source = VSDK.unsigned8BitInteger2signedByte(getPixel(x, y));
                target.setR(source);
                target.setG(source);
                target.setB(source);
                copy.putPixel(x, y, target);
            }
        }

        return copy;
    }
}
