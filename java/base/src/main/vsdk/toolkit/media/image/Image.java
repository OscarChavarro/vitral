//= References:                                                             =
//= [BLIN1978b] Blinn, James F. "Simulation of wrinkled surfaces", SIGGRAPH =
//=          proceedings, 1978.                                             =

package vsdk.toolkit.media.image;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import java.io.Serial;
import java.nio.ByteBuffer;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.media.MediaEntity;

/**
This abstract class establishes the required interface for all Image classes
in the VSDK toolkit, and provides some common utilities for nearest and
bi-linear interpolation evaluation on Rgb space.
*/

public abstract class Image extends MediaEntity
{
    @SuppressWarnings("FieldNameHidesFieldInSuperclass")
    @Serial private static final long serialVersionUID = 20150218L;

    // Allocates the pixel arrays (null: the heap)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this image.
    private transient ArrayAllocator arrayAllocatorRef;

    /**
    The allocator of the pixel arrays: the subclasses that hold their pixels
    in an array move them to the given allocator now, and the arrays the image
    creates from now on (`init`, `initNoFill`, `allocate`) use it too
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this image.
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        arrayAllocatorRef = inArrayAllocatorRef;
    }

    /** @return the allocator of the image, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the
    /// setter.
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocatorRef != null ? arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    /**
    Given the width and height of the desired new size for this image, this
    method is responsable of allocating the necesary memory to keep such
    an image.
    @param width - desired new width in pixels for the image. Must be greater
    than 0.
    @param height - desired new height in pixels for the image. Must be greater
    than 0.
    @return true if image memory could be allocated, false otherwise
    */
    public abstract boolean init(int width, int height);

    /**
    Given the width and height of the desired new size for this image, this
    method is responsable of allocating the necesary memory to keep such
    an image.
    @param width - desired new width in pixels for the image. Must be greater
    than 0.
    @param height - desired new height in pixels for the image. Must be greater
    than 0.
    @return true if image memory could be allocated, false otherwise
    */
    public abstract boolean initNoFill(int width, int height);

    /**
    Returns current image width in pixels
    @return current image width in pixels
    */
    public abstract int getXSize();

    /**
    Returns current image height in pixels
    @return current image height in pixels
    */
    public abstract int getYSize();

    /**
    How many bytes each pixel has in the buffer of `getRawImageDirectBuffer`:
    1 for `IndexedColorImageUncompressed`, 2 for
    `GrayAlphaImageUncompressed`, 3 for `RGBImageUncompressed` and 4 for
    `RGBAImageUncompressed`.
    @return the bytes of a pixel, or 0 if the image does not keep its pixels
    as whole bytes (i.e. the compressed ones)
    */
    public int getBytesPerPixel()
    {
        return 0;
    }

    /**
    Tells the order of the rows in the buffer of `getRawImageDirectBuffer`.
    The images of colors begin with the bottom row, as OpenGL expects, and
    `IndexedColorImageUncompressed` begins with the top one.
    @return true if the first row in memory is the top one (y = 0)
    */
    public boolean isRawImageFromTop()
    {
        return false;
    }

    /**
    The buffer of the image itself, without copying it, to read or modify many
    pixels at once. It is the way to handle an image whose class is not
    known, together with `getBytesPerPixel` and `isRawImageFromTop`.
    @return the buffer, at its first byte, or null if the image is empty or it
    has no array of bytes
    */
    /// BORROW (return): storage of this object, or null; valid until it changes its size or ends.
    public ByteBuffer getRawImageDirectBuffer()
    {
        return null;
    }

    /**
    Given an image position inside its current boundaries and an RGBPixel,
    this method convert the pixel RGB value to its internal colorspace,
    and updates corresponding internal pixel value.
    @param x - x cooordinate of desired pixel, must be between 0 and image
    width minus 1
    @param y - y cooordinate of desired pixel, must be between 0 and image
    height minus 1
    @param pRef
    */
    /// BORROW: `pRef`: valid during the call.
    public abstract void putPixelRgb(int x, int y, RGBPixel pRef);

    /**
    Given an image position inside its current boundaries, an RGBPixel is
    returned from internal color space representation.
    @param x - x cooordinate of desired pixel, must be between 0 and image
    width minus 1
    @param y - y cooordinate of desired pixel, must be between 0 and image
    height minus 1
    @return the RGBPixel corresponding to requested pixel coordinate
    inside the image.
    */
    /// OWN (return): new object; the caller holds it.
    public abstract RGBPixel getPixelRgb(int x, int y);

    /**
    Given an image position inside its current boundaries, an RGBPixel is
    returned from internal color space representation.
    @param x - x cooordinate of desired pixel, must be between 0 and image
    width minus 1
    @param y - y cooordinate of desired pixel, must be between 0 and image
    height minus 1
    Modifies the RGBPixel corresponding to requested pixel coordinate
    inside the image.
    @param pRef
    */
    /// BORROW: `pRef`: valid during the call.
    public abstract void getPixelRgb(int x, int y, RGBPixel pRef);

    /**
    Given an image position inside its current boundaries, an RGBPixel is
    returned from internal color space representation.
    @param x - x cooordinate of desired pixel, must be between 0 and image
    width minus 1
    @param y - y cooordinate of desired pixel, must be between 0 and image
    height minus 1
    @return the RGBPixel corresponding to requested pixel coordinate
    inside the image.
    */
    public byte getPixel8bitGrayScale(int x, int y)
    {
        /// OWN: used only in this method; released at its end.
        RGBPixel rgb = new RGBPixel();
        getPixelRgb(x, y, rgb);

        int sum = VSDK.signedByte2unsignedInteger(rgb.getR()) + VSDK.signedByte2unsignedInteger(rgb.getG()) + VSDK.signedByte2unsignedInteger(rgb.getB());
        return VSDK.unsigned8BitInteger2signedByte(sum / 3);
    }

    /**
    Given a double value inside the integer limits of this image, this
    method returns a rgb color corresponding to the nearest getPixelRgb.

    \todo : implement this method.
    @param x
    @param y
    @return 
    */
    /// OWN (return): new object; the caller holds it.
    public ColorRgb getColorRgbNearest(double x, double y)
    {
        double u = x - Math.floor(x);
        double v = y - Math.floor(y);

        int i = Math.min((int)Math.floor(u * ((double)getXSize())), getXSize()-1);
        int j = Math.min((int)Math.floor(v * ((double)getYSize())), getYSize()-1);

        /// OWN: used only in this method; released at its end.
        RGBPixel p = getPixelRgb(i, j);
        return new ColorRgb(
            ((double)VSDK.signedByte2unsignedInteger(p.getR())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getG())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getB())) / 255.0);
    }

    /**
    Given a double value inside the integer limits of this image, this
    method returns a rgb color corresponding to a bi-linear interpolation
    of the 4 neighboring pixels of the float position.

    Current implementation is based on bilinear interpolation algorithm
    proposed for the bumpmap equivalent in [BLIN1978b].
    @param x
    @param y
    @return 
    */
    /// OWN (return): new object; the caller holds it.
    public ColorRgb getColorRgbBiLinear(double x, double y)
    {
        //-----------------------------------------------------------------
        double u = x - Math.floor(x);
        double v = y - Math.floor(y);
        int width = getXSize();
        int height = getYSize();
        double U = u * ((double)width);
        double V = v * ((double)height);
        int i0 = positiveMod((int)Math.floor(U), width);
        int j0 = positiveMod((int)Math.floor(V), height);
        int i1 = positiveMod(i0 + 1, width);
        int j1 = positiveMod(j0 + 1, height);
        double du = U - Math.floor(U);
        double dv = V - Math.floor(V);
        /// OWN: used only in this method; released at its end.
        RGBPixel p;

        //-----------------------------------------------------------------
        p = getPixelRgb(i0, j0);
        /// OWN: used only in this method; released at its end.
        ColorRgb F00 = new ColorRgb(
            ((double)VSDK.signedByte2unsignedInteger(p.getR())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getG())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getB())) / 255.0);

        p = getPixelRgb(i1, j0);
        /// OWN: used only in this method; released at its end.
        ColorRgb F10 = new ColorRgb(
            ((double)VSDK.signedByte2unsignedInteger(p.getR())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getG())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getB())) / 255.0);

        p = getPixelRgb(i0, j1);
        /// OWN: used only in this method; released at its end.
        ColorRgb F01 = new ColorRgb(
            ((double)VSDK.signedByte2unsignedInteger(p.getR())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getG())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getB())) / 255.0);

        p = getPixelRgb(i1, j1);
        /// OWN: used only in this method; released at its end.
        ColorRgb F11 = new ColorRgb(
            ((double)VSDK.signedByte2unsignedInteger(p.getR())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getG())) / 255.0,
            ((double)VSDK.signedByte2unsignedInteger(p.getB())) / 255.0);

        //-----------------------------------------------------------------
        /// OWN: used only in this method; released at its end.
        ColorRgb FU0 = new ColorRgb(
            F00.r() + du * (F10.r()-F00.r()),
            F00.g() + du * (F10.g()-F00.g()),
            F00.b() + du * (F10.b()-F00.b()));

        /// OWN: used only in this method; released at its end.
        ColorRgb FU1 = new ColorRgb(
            F01.r() + du * (F11.r()-F01.r()),
            F01.g() + du * (F11.g()-F01.g()),
            F01.b() + du * (F11.b()-F01.b()));

        return new ColorRgb(
            FU0.r() + dv * (FU1.r()-FU0.r()),
            FU0.g() + dv * (FU1.g()-FU0.g()),
            FU0.b() + dv * (FU1.b()-FU0.b()));
    }

    private static int positiveMod(int value, int modulus)
    {
        int result = value % modulus;
        if ( result < 0 ) {
            result += modulus;
        }
        return result;
    }

    /**
    This method creates a checker board like visual test pattern with centered
    and colored crossing lines. This is provided as a quick image builder in
    RGB space to test image algorithm.
    */
    public void createTestPattern()
    {
        int i;
        int j;
        RGBPixel p = new RGBPixel();

        for ( i = 0; i < getXSize(); i++ ) {
            for ( j = 0; j < getYSize(); j++ ) {
                if ( ((i % 2 != 0) && (j % 2 == 0)) || 
                     ((j % 2 != 0) && (i % 2 == 0)) ) {
                    p.setR((byte)255);
                    p.setG((byte)255);
                    p.setB((byte)255);
                  }
                  else {
                    p.setR((byte)0);
                    p.setG((byte)0);
                    p.setB((byte)0);
                }
                if ( j == getYSize()/2 ) {
                    p.setR((byte)255);
                    p.setG((byte)0);
                    p.setB((byte)0);
                }
                if ( i == getXSize()/2) {
                    p.setR((byte)0);
                    p.setG((byte)255);
                    p.setB((byte)0);
                }
                putPixelRgb(i, j, p);
            }
        }
    }

    /**
    Just to do not break the inheritance chain.
    @return
    @throws CloneNotSupportedException 
    */
    @Override
    public Object clone() throws CloneNotSupportedException
    {
        return super.clone();
    }

}
