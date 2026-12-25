package vsdk.toolkit.media.image;

public final class IndexedColorImageHDRUncompressed
{
    /// OWN: array released with this object, and in `allocate` when it is replaced.
    private byte[] data;
    private int xSize;
    private int ySize;
    private int colorMapSize;
    /// OWN: array released with this object and when `setColorTable` replaces it.
    private RGBAPixelHDR[] colorTable;

    public IndexedColorImageHDRUncompressed()
    {
        xSize = 0;
        ySize = 0;
        data = null;
        colorMapSize = 0;
        colorTable = null;
    }

    public int getXSize() { return xSize; }
    public int getYSize() { return ySize; }
    public void setXSize(int w) { xSize = w; }
    public void setYSize(int h) { ySize = h; }
    public int getColorMapSize() { return colorMapSize; }
    public void setColorMapSize(int n) { colorMapSize = n; }
    /// BORROW (return): table owned by this image; valid until `setColorTable` or its end.
    public RGBAPixelHDR[] getColorTable() { return colorTable; }
    /// OWN: `ct`: array whose ownership passes to this image; released with it; the previous one is
    /// not released.
    public void setColorTable(RGBAPixelHDR[] ct) { colorTable = ct; }

    public void allocate(int w, int h)
    {
        xSize = w;
        ySize = h;
        data = new byte[w * h];
    }

    public int getPixel(int x, int y)
    {
        return data[y * xSize + x] & 0xff;
    }

    public void setPixel(int x, int y, int value)
    {
        data[y * xSize + x] = (byte)(value & 0xff);
    }
}
