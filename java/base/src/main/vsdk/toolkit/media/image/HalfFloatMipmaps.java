package vsdk.toolkit.media.image;

/**
The smaller versions of the images whose components are half precision
floating point numbers (`RGBAImageHDRUncompressed`), and those numbers.
*/
public final class HalfFloatMipmaps
{
    /// The bits of a 1
    public static final char ONE = 0x3c00;

    private HalfFloatMipmaps()
    {
    }

    /**
    The exponent and the mantissa go to their places in a number of 32 bits. The exponents of both kinds start at
    different numbers, and a product corrects it.
    */
    public static float decode(char bits)
    {
        final int wide = (bits & 0x7fff) << 13 | (bits & 0x8000) << 16;
        // 2 to the 112th
        return Float.intBitsToFloat(wide) * 5192296858534827628530496329220096.0f;
    }

    /// The closest one, or an infinite if it is too large
    public static char encode(float value)
    {
        final int sign = (Float.floatToRawIntBits(value) & 0x80000000) != 0 ? 0x8000 : 0;
        final float size = Math.abs(value);
        if ( !(size < 65520.0f) ) {
            return (char)(sign | (Float.isNaN(value) ? 0x7e00 : 0x7c00));
        }
        if ( size < 1.0f / 16384.0f ) {
            // The smallest ones have no exponent
            return (char)(sign | (int)Math.rint(size * 16777216.0f));
        }
        final int wide = Float.floatToRawIntBits(size) - (112 << 23);
        final int rest = wide & 0x1fff;
        int bits = wide >> 13;
        // To the closest one, and from the middle to the even one
        if ( rest > 0x1000 || (rest == 0x1000 && (bits & 1) != 0) ) {
            bits++;
        }
        return (char)(sign | bits);
    }

    /// @return the half in each side that has more than a pixel: the average of each four points
    /// BORROW: `imageRef`: valid during the call.
    /// OWN (return): new object; the caller holds it.
    public static RGBAImageHDRUncompressed createHalf(RGBAImageHDRUncompressed imageRef)
    {
        final int width = imageRef.getXSize();
        final int height = imageRef.getYSize();
        /// OWN: returned to the caller.
        RGBAImageHDRUncompressed half = new RGBAImageHDRUncompressed();
        half.allocate(width > 1 ? width / 2 : 1, height > 1 ? height / 2 : 1);
        final int sideStep = width > 1 ? RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL : 0;
        final int rowSize = width * RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL;
        final int rowStep = height > 1 ? rowSize : 0;
        final char[] sourceRef = imageRef.getRawImageDirectBuffer();
        final char[] targetRef = half.getRawImageDirectBuffer();
        int target = 0;
        for ( int y = 0; y < half.getYSize(); y++ ) {
            int source = 2 * y * rowSize;
            for ( int x = 0; x < half.getXSize(); x++ ) {
                for ( int i = 0; i < RGBAImageHDRUncompressed.COMPONENTS_PER_PIXEL; i++ ) {
                    targetRef[target++] = encode(0.25f *
                        (decode(sourceRef[source]) + decode(sourceRef[source + sideStep]) +
                            decode(sourceRef[source + rowStep]) + decode(sourceRef[source + rowStep + sideStep])));
                    source++;
                }
                source += sideStep;
            }
        }
        return half;
    }
}
