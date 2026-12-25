package vsdk.toolkit.media.image;

/**
HDR version of {@link RGBAPixel} with 16-bit unsigned channel storage.
*/
public final class RGBAPixelHDR
{
    private char r;
    private char g;
    private char b;
    private char a;

    public RGBAPixelHDR()
    {
    }

    public RGBAPixelHDR(char r, char g, char b, char a)
    {
        this.r = r;
        this.g = g;
        this.b = b;
        this.a = a;
    }

    public void setR(char r)
    {
        this.r = r;
    }

    public char getR()
    {
        return r;
    }

    public void setG(char g)
    {
        this.g = g;
    }

    public char getG()
    {
        return g;
    }

    public void setB(char b)
    {
        this.b = b;
    }

    public char getB()
    {
        return b;
    }

    public void setA(char a)
    {
        this.a = a;
    }

    public char getA()
    {
        return a;
    }
}
