package vsdk.toolkit.media.image;

/**
Uncompressed HDR RGBA image storage with row-major 16-bit channels.
This mirrors the C++ counterpart as a small data container with direct pixel
access.
*/
public class RGBAImageHDRUncompressed
{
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
        data = new char[w * h * 4];
    }

    /// BORROW: `pixelRef`: valid during the call.
    public void getPixel(int x, int y, RGBAPixelHDR pixelRef)
    {
        int base = ((y * xSize) + x) * 4;

        pixelRef.setR(data[base]);
        pixelRef.setG(data[base + 1]);
        pixelRef.setB(data[base + 2]);
        pixelRef.setA(data[base + 3]);
    }

    public void setPixel(int x, int y, final RGBAPixelHDR pixel)
    {
        int base = ((y * xSize) + x) * 4;

        data[base] = pixel.getR();
        data[base + 1] = pixel.getG();
        data[base + 2] = pixel.getB();
        data[base + 3] = pixel.getA();
    }
}
