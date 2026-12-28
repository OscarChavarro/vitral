package vsdk.toolkit.media.image;

/**
Image of four components of 16 bits by pixel. The image only stores the bits:
they are unsigned integers for the solid textures, and half precision floating
point numbers (a sign, 5 bits of exponent and 10 of mantissa, as the graphics
cards have them) for the images of `ImagePersistenceExr`.

In memory, rows are ordered from the top one (y = 0) to the bottom one.
*/
public class RGBAImageHDRUncompressed
{
    public static final int COMPONENTS_PER_PIXEL = 4;

    private int xSize;
    private int ySize;
    /// OWN: array released with this object, and in `allocate` when it is replaced.
    private char[] data;

    public RGBAImageHDRUncompressed()
    {
        xSize = 0;
        ySize = 0;
        data = null;
    }

    public int getXSize()
    {
        return xSize;
    }

    public int getYSize()
    {
        return ySize;
    }

    public void allocate(int w, int h)
    {
        xSize = w;
        ySize = h;
        data = new char[w * h * COMPONENTS_PER_PIXEL];
    }

    /// BORROW: `pixelRef`: valid during the call.
    public void getPixel(int x, int y, RGBAPixelHDR pixelRef)
    {
        int base = ((y * xSize) + x) * COMPONENTS_PER_PIXEL;

        pixelRef.setR(data[base]);
        pixelRef.setG(data[base + 1]);
        pixelRef.setB(data[base + 2]);
        pixelRef.setA(data[base + 3]);
    }

    public void setPixel(int x, int y, final RGBAPixelHDR pixel)
    {
        int base = ((y * xSize) + x) * COMPONENTS_PER_PIXEL;

        data[base] = pixel.getR();
        data[base + 1] = pixel.getG();
        data[base + 2] = pixel.getB();
        data[base + 3] = pixel.getA();
    }

    /**
    The components themselves (no copy): `COMPONENTS_PER_PIXEL` numbers by
    pixel, red, green, blue and alpha, from the top row.
    */
    /// BORROW (return): storage of this object, or null before `allocate`; valid until `allocate`
    /// or its end.
    public char[] getRawImageDirectBuffer()
    {
        return data;
    }
}
