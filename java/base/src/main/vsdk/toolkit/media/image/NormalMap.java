//= References:                                                             =
//= [BLIN1978b] Blinn, James F. "Simulation of wrinkled surfaces", SIGGRAPH =
//=          proceedings, 1978.                                             =

package vsdk.toolkit.media.image;
import java.io.Serial;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.memoryManagement.ArrayAllocator;
import vsdk.toolkit.common.memoryManagement.HeapArrayAllocator;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.MediaEntity;

public class NormalMap extends MediaEntity
{
    @Serial private static final long serialVersionUID = 20061220L;

    /// How a component of a normal, from -1 to 1, is kept in a byte
    public enum ColorEncoding {
        /// From 0 to 255, rounded down: 0 is 127, a little less than its place
        FULL_RANGE,
        /// From 1 to 255, around 128: 0 is 128, as in the maps of normals for the register
        /// combiners and the texture combiners (`GL_DOT3_RGB`) of the first graphics cards
        CENTERED
    }

    private int xSize;
    private int ySize;
    // Three values (x, y, z) per texel, row by row
    private double[] data;
    // Allocates `data` (null: the heap)
    /// BORROW: the `HeapArrayAllocator` singleton, or the allocator of the caller, which must
    /// outlive this map.
    private transient ArrayAllocator arrayAllocatorRef;
    // Scale used when converting a bump height map into derivative-like normals.
    // Stored to allow later reconstruction of Fu/Fv-style terms from the sampled
    // vector field.
    /// OWN: part of this object; released with it, or when it is replaced.
    private Vector3Dd bumpMapScale;

    public NormalMap()
    {
        xSize = 0;
        ySize = 0;
        data = null;
        bumpMapScale = new Vector3Dd(1, 1, 1);
    }

    public boolean init(int width, int height)
    {
        try {
            data = getArrayAllocator().allocateFloat64(3 * width * height);
        }
        catch ( Exception e ) {
            data = null;
            return false;
        }
        xSize = width;
        ySize = height;
        return true;
    }

    /**
    The allocator of the normal array: the normals the map holds move to an
    array of the given allocator now, and the next `init` uses it too
    */
    /// BORROW: `inArrayAllocatorRef`: allocator of the caller; must outlive this map.
    public void setArrayAllocator(ArrayAllocator inArrayAllocatorRef)
    {
        arrayAllocatorRef = inArrayAllocatorRef;
        if ( data != null ) {
            double[] moved = getArrayAllocator().allocateFloat64(data.length);
            System.arraycopy(data, 0, moved, 0, data.length);
            data = moved;
        }
    }

    /** @return the allocator of the map, `HeapArrayAllocator` by default */
    /// BORROW (return): the `HeapArrayAllocator` singleton, or the allocator of the caller of the
    /// setter.
    public ArrayAllocator getArrayAllocator()
    {
        return arrayAllocatorRef != null ? arrayAllocatorRef : HeapArrayAllocator.getInstance();
    }

    @Override
    public int getSizeInBytes()
    {
        return 3 * xSize * ySize * DOUBLE_SIZE_IN_BYTES + 2 * INT_SIZE_IN_BYTES +
            2 * POINTER_SIZE_IN_BYTES + VECTOR3D_SIZE_IN_BYTES;
    }

    public int getXSize()
    {
        return xSize;
    }

    public int getYSize()
    {
        return ySize;
    }

    /// OWN (return): new object; the caller holds it.
    public Vector3Dd getBumpMapScale()
    {
        return Vector3Dd.copyOf(bumpMapScale);
    }

    public void putNormal(int i, int j, Vector3Dd n)
    {
        if ( i < 0 || j < 0 || i >= xSize || j >= ySize ) return;
        int index = j * xSize + i;
        data[3 * index] = n.x();
        data[3 * index + 1] = n.y();
        data[3 * index + 2] = n.z();
    }

    /// OWN (return): new object; the caller holds it.
    public Vector3Dd getNormal(int u, int v)
    {
        if ( u < 0 || v < 0 || u >= xSize || v >= ySize ) return null;
        int index = v * xSize + u;
        return new Vector3Dd(data[3 * index], data[3 * index + 1], data[3 * index + 2]);
    }

    /**
    Provide a bilinear interpolation scheme as proposed in [BLIN1978b].
    */
    /// OWN (return): new object; the caller holds it.
    public Vector3Dd getNormal(double x, double y)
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

        //-----------------------------------------------------------------
        Vector3Dd F00, F10, F01, F11, FU0, FU1, FVAL;

        F00 = getNormal(i0, j0);
        F01 = getNormal(i0, j1);
        F10 = getNormal(i1, j0);
        F11 = getNormal(i1, j1);

        FU0 = F00.add(F10.subtract(F00).multiply(du));
        FU1 = F01.add(F11.subtract(F01).multiply(du));
        FVAL = FU0.add(FU1.subtract(FU0).multiply(dv));
        return FVAL;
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
    Warning: This method converts double values to signed bytes. However,
    it is interesting to note that java language aparently makes a weird
    conversion from double to int when casting directly (sometimes
    produces negative integers from positive floats). Note that this
    method checkes this explicity.  Is there a better/clearer way to
    assure the correctness of this conversion?
    */
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportToRgbImage()
    {
        return exportToRgbImage(ColorEncoding.FULL_RANGE);
    }

    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportToRgbImage(ColorEncoding encoding)
    {
        /// OWN: used only in this method, returned to the caller.
        RGBImageUncompressed output = new RGBImageUncompressed();

        if ( !output.init(xSize, ySize) ) {
            return null;
        }

        int x, y;
        /// OWN: used only in this method; released at its end.
        Vector3Dd n;
        byte r, g, b;
        int rr, gg, bb;

        for ( y = 0; y < ySize; y++ ) {
            for ( x = 0; x < xSize; x++ ) {
                n = getNormal(x, y);
                n = n.normalized();
                if ( encoding == ColorEncoding.CENTERED ) {
                    output.putPixel(x, y,
                        (byte)(int)(n.x() * 127.0 + 128.0),
                        (byte)(int)(n.y() * 127.0 + 128.0),
                        (byte)(int)(n.z() * 127.0 + 128.0));
                    continue;
                }
                Vector3Dd mapped = new Vector3Dd((n.x()+1)/2, (n.y()+1)/2, (n.z()+1)/2);

                rr = (int)(mapped.x() * 255.0);
                gg = (int)(mapped.y() * 255.0);
                bb = (int)(mapped.z() * 255.0);
                if ( rr < 0 ) rr += 256;
                if ( gg < 0 ) gg += 256;
                if ( bb < 0 ) bb += 256;
                r = VSDK.unsigned8BitInteger2signedByte(rr);
                g = VSDK.unsigned8BitInteger2signedByte(gg);
                b = VSDK.unsigned8BitInteger2signedByte(bb);

                output.putPixel(x, y, r, g, b);
            }
        }
        return output;
    }

    /**
    Warning: This method converts double values to signed bytes. However,
    it is interesting to note that java language aparently makes a weird
    conversion from double to int when casting directly (sometimes
    produces negative integers from positive floats). Note that this
    method checkes this explicity.  Is there a better/clearer way to
    assure the correctness of this conversion?
    */
    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed exportToRgbaImage()
    {
        /// OWN: returned to the caller.
        RGBAImageUncompressed output = new RGBAImageUncompressed();

        if ( !output.init(xSize, ySize) ) {
            return null;
        }

        int x, y;
        Vector3Dd n;
        byte r, g, b, a;
        int rr, gg, bb;

        a = VSDK.unsigned8BitInteger2signedByte(255);

        for ( y = 0; y < ySize; y++ ) {
            for ( x = 0; x < xSize; x++ ) {
                n = getNormal(x, y);
                n = n.normalized();
                Vector3Dd mapped = new Vector3Dd((n.x()+1)/2, (n.y()+1)/2, (n.z()+1)/2);

                rr = (int)(mapped.x() * 255.0);
                gg = (int)(mapped.y() * 255.0);
                bb = (int)(mapped.z() * 255.0);
                if ( rr < 0 ) rr += 256;
                if ( gg < 0 ) gg += 256;
                if ( bb < 0 ) bb += 256;
                r = VSDK.unsigned8BitInteger2signedByte(rr);
                g = VSDK.unsigned8BitInteger2signedByte(gg);
                b = VSDK.unsigned8BitInteger2signedByte(bb);

                output.putPixel(x, y, r, g, b, a);
            }
        }
        return output;
    }

    /**
    Similar to exportToRgbImage, but each pixel is equivalent to a magnitude
    of displacement from <0, 0, 1> normal
    */
    /// OWN (return): new object; the caller holds it.
    public RGBImageUncompressed exportToRgbImageGradient()
    {
        /// OWN: used only in this method, returned to the caller.
        RGBImageUncompressed output = new RGBImageUncompressed();

        if ( !output.init(xSize, ySize) ) {
            return null;
        }

        int x, y;
        Vector3Dd n;
        int val;
        byte col;
        Vector3Dd k = new Vector3Dd(0, 0, 1);

        for ( y = 0; y < ySize; y++ ) {
            for ( x = 0; x < xSize; x++ ) {
                n = getNormal(x, y);
                n = n.normalized();

                val = (int)((1.0-k.dotProduct(n)) * 255.0);
                col = VSDK.unsigned8BitInteger2signedByte(val);
                output.putPixel(x, y, col, col, col);
            }
        }
        return output;
    }

    /**
    Similar to exportToRgbaImage, but each pixel is equivalent to a magnitude
    of displacement from <0, 0, 1> normal
    */
    /// OWN (return): new object; the caller holds it.
    public RGBAImageUncompressed exportToRgbaImageGradient()
    {
        /// OWN: used only in this method, returned to the caller.
        RGBAImageUncompressed output = new RGBAImageUncompressed();

        if ( !output.init(xSize, ySize) ) {
            return null;
        }

        int x, y;
        Vector3Dd n;
        int val;
        byte col;
        Vector3Dd k = new Vector3Dd(0, 0, 1);

        for ( y = 0; y < ySize; y++ ) {
            for ( x = 0; x < xSize; x++ ) {
                n = getNormal(x, y);
                n = n.normalized();

                val = (int)((1.0-k.dotProduct(n)) * 255.0);
                col = VSDK.unsigned8BitInteger2signedByte(val);
                output.putPixel(x, y, col, col, col, 
                      VSDK.unsigned8BitInteger2signedByte(128));
/*
                if ( val > 250 ) {
                    output.putPixel(x, y, (byte)0, (byte)0, (byte)0, (byte)0);
                }
                else {
                    output.putPixel(x, y, (byte)0, (byte)0, (byte)0, (byte)255);                }
*/
            }
        }
        return output;
    }

    /// The normal of a pixel, from the heights of its two neighbors in each direction
    /// BORROW: `heightsRef`: valid during the call.
    private static Vector3Dd computeBumpNormal(IndexedColorImageUncompressed heightsRef,
        int left, int right, int above, int below, int u, int v, Vector3Dd scale)
    {
        int a = heightsRef.getPixel(right, v);
        int b = heightsRef.getPixel(left, v);
        int c = heightsRef.getPixel(u, below);
        int d = heightsRef.getPixel(u, above);

        Vector3Dd df_du = new Vector3Dd(2, 0, ((double)(a - b)) / 255.0);
        Vector3Dd df_dv = new Vector3Dd(0, 2, ((double)(d - c)) / 255.0);

        Vector3Dd normal = df_du.crossProduct(df_dv);

        // Scale the `normal` vector relative to the `scale` vector
        return new Vector3Dd(
            normal.x() * scale.x(),
            normal.y() * scale.y(),
            normal.z() * scale.z()
        ).normalized();
    }

    /// BORROW: `inBumpmapRef`: valid during the call.
    public Vector3Dd importBumpMap(IndexedColorImageUncompressed inBumpmapRef, Vector3Dd inScale)
    {
        return importBumpMap(inBumpmapRef, inScale, false);
    }

    /**
    The normals of an image of heights, from the difference between the two
    neighbors of each pixel: with a scale of (2s, 2s, 1), a difference of 1
    (0 to 255) gives a slope of s
    @param inScale one with a component that is not positive is replaced by
    the proportions of the image
    @param repeated true for heights that repeat without a seam, as the ones
    of a texture with `GL_REPEAT`: the neighbors of the last column (or row)
    are in the first one. If false, the borders copy the normals beside them
    @return the scale used
    */
    /// BORROW: `inBumpmapRef`: valid during the call.
    public Vector3Dd importBumpMap(IndexedColorImageUncompressed inBumpmapRef, Vector3Dd inScale,
        boolean repeated)
    {
        //-------------------------------------------------------------------
        int xxSize = inBumpmapRef.getXSize();
        int yySize = inBumpmapRef.getYSize();
        Vector3Dd scale = inScale;

        //- 1. If the given scale vector is invalid, create a default one ----
        if( scale.x() < VSDK.EPSILON || scale.y() < VSDK.EPSILON ||
            scale.z() < VSDK.EPSILON ) {
            double val = ((double)xxSize) / ((double)yySize);
            if( val < 1.0 ) {
                scale = new Vector3Dd(1.0, 1.0 / val, 1.0);
            }
            else {
                scale = new Vector3Dd(val, 1.0, 1.0);
            }
        }
        bumpMapScale = Vector3Dd.copyOf(scale);
        init(xxSize, yySize);

        if ( repeated ) {
            for ( int v = 0; v < yySize; v++ ) {
                for ( int u = 0; u < xxSize; u++ ) {
                    putNormal(u, v, computeBumpNormal(inBumpmapRef,
                        positiveMod(u - 1, xxSize), positiveMod(u + 1, xxSize),
                        positiveMod(v - 1, yySize), positiveMod(v + 1, yySize), u, v, scale));
                }
            }
            return scale;
        }

        if ( xxSize < 3 || yySize < 3 ) {
            // There are no inner pixels with derivatives: the map is flat
            for ( int i = 0; i < xxSize; i++ ) {
                for ( int j = 0; j < yySize; j++ ) {
                    putNormal(i, j, new Vector3Dd(0, 0, 1));
                }
            }
            return scale;
        }

        //- 2. Calculate the partial derivatives inside the image ----------
        int u, v;

        for( u = 1; u < xxSize - 1; u++ ) {
            for( v = 1; v < yySize - 1; v++ ) {
                putNormal(u, v, computeBumpNormal(inBumpmapRef, u - 1, u + 1, v - 1, v + 1, u, v, scale));
            }
        }

        //- 3. Copy the derivatives to the image borders -------------------
        // \todo : check why are two pixels down and left needed!
        for( u = 0; u < xxSize; u++ ) {
            putNormal(u, 0, getNormal(u, 1));
            putNormal(u, yySize-2, getNormal(u, yySize-3));
            putNormal(u, yySize-1, getNormal(u, yySize-2));
        }
        for( v = 0; v < yySize; v++ ) {
            putNormal(1, v, getNormal(2, v));
            putNormal(0, v, getNormal(1, v));
            putNormal(xxSize-1, v, getNormal(xxSize-2, v));
        }
        return scale;
    }
}
