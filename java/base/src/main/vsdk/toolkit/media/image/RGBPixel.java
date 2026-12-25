package vsdk.toolkit.media.image;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.MediaEntity;

/**
Respect to data representation:

The `r`, `g`, and `b` class attributes represent red, green and blue
components in a color specification, with values in the range 
[0, 255], for use in color raster systems.

The attributes are private. The getters and setters are trivial, so the just in time
compiler expands them inline and the algorithms that visit all the pixels of an image
do not pay for the encapsulation.
*/

public class RGBPixel extends MediaEntity {
    @Serial private static final long serialVersionUID = 20060502L;

    /// The red component of this RGBAPixel
    private byte r;

    /// The green component of this RGBAPixel
    private byte g;

    /// The blue component of this RGBAPixel
    private byte b;

    public RGBPixel()
    {
    }

    public RGBPixel(byte r, byte g, byte b)
    {
        this.r = r;
        this.g = g;
        this.b = b;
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

    public void importFromColorRgb(ColorRgb c)
    {
        double ir = c.r();
        double ig = c.g();
        double ib = c.b();

        if ( ir < 0 ) ir = 0;
        if ( ig < 0 ) ig = 0;
        if ( ib < 0 ) ib = 0;
        if ( ir > 1.0 ) ir = 1.0;
        if ( ig > 1.0 ) ig = 1.0;
        if ( ib > 1.0 ) ib = 1.0;
        this.r = VSDK.unsigned8BitInteger2signedByte((int)(ir * 255.0));
        this.g = VSDK.unsigned8BitInteger2signedByte((int)(ig * 255.0));
        this.b = VSDK.unsigned8BitInteger2signedByte((int)(ib * 255.0));
    }

    public boolean isBlack()
    {
        if ( r == 0 && g == 0 && b == 0 ) {
            return true;
        }
        return false;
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
            VSDK.signedByte2unsignedInteger(b) + ">";
    }
}
