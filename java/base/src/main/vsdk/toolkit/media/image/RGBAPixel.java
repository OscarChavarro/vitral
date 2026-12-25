package vsdk.toolkit.media.image;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.media.MediaEntity;

/**
Respect to data representation:

The `r`, `g`, `b` and `a` class attributes represent red, green, blue and
alpha components in a color specification, with values in the range 
[0, 255], for use in color raster systems.

The attributes are private. The getters and setters are trivial, so the just in time
compiler expands them inline and the algorithms that visit all the pixels of an image
do not pay for the encapsulation.
*/

public class RGBAPixel extends MediaEntity {
    @Serial private static final long serialVersionUID = 20060502L;

    /// The red component of this RGBAPixel
    private byte r;

    /// The green component of this RGBAPixel
    private byte g;

    /// The blue component of this RGBAPixel
    private byte b;

    /// The alpha component of this RGBAPixel
    private byte a;

    public RGBAPixel()
    {
    }

    public RGBAPixel(byte r, byte g, byte b, byte a)
    {
        this.r = r;
        this.g = g;
        this.b = b;
        this.a = a;
    }

    public void setR(byte r)
    {
        this.r = r;
    }

    public byte getR()
    {
        return r;
    }

    public void setG(byte g)
    {
        this.g = g;
    }

    public byte getG()
    {
        return g;
    }

    public void setB(byte b)
    {
        this.b = b;
    }

    public byte getB()
    {
        return b;
    }

    public void setA(byte a)
    {
        this.a = a;
    }

    public byte getA()
    {
        return a;
    }

    /**
    Provides an object to text report convertion, optimized for human
    readability and debugging. Do not use for serialization or persistence
    purposes.
    */
    @Override
    public String toString()
    {
        return "<" +
            VSDK.signedByte2unsignedInteger(r) + ", " +
            VSDK.signedByte2unsignedInteger(g) + ", " +
            VSDK.signedByte2unsignedInteger(b) + " / (" +
            VSDK.signedByte2unsignedInteger(a) + ")>";
    }
}
