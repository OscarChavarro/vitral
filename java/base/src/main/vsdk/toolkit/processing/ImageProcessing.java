package vsdk.toolkit.processing;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.media.image.Image;
import vsdk.toolkit.media.image.IndexedColorImageUncompressed;
import vsdk.toolkit.media.image.RGBImageUncompressed;
import vsdk.toolkit.media.image.RGBPixel;

/**
\todo  Current implementation is not well designed. This class' design should
be checked to inforce:
  - Interoperability with existing image processing toolkits/frameworks like
    JAI, ITK, Khoros, OpenCV, Matlab+ImageToolbox, ImageMagick+JMagick, GIMP,
    etc.
  - Programmability of image processing operations using GPUs
  - Filter graph approach
*/

public abstract class ImageProcessing extends ProcessingElement {

    private static int
    gammaCorrection8bits(int in, double gamma)
    {
        double a, b;
        int out;

        a = ((double)in) / 255.0;
        b = Math.pow(a, 1.0/gamma);
        out = (int)(b*255.0);

        return out;
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void
    gammaCorrection(IndexedColorImageUncompressed imgRef, double gamma)
    {
        int x, y;
        int val;

        for ( x = 0; x < imgRef.getXSize(); x++ ) {
            for ( y = 0; y < imgRef.getYSize(); y++ ) {
                val = imgRef.getPixel(x, y);
                val = gammaCorrection8bits(val, gamma);
                imgRef.putPixel(x, y, VSDK.unsigned8BitInteger2signedByte(val));
            }
        }
    }

    /// BORROW: `imgRef`: valid during the call.
    public static void
    gammaCorrection(RGBImageUncompressed imgRef, double gamma)
    {
        int x, y;
        RGBPixel p = new RGBPixel();
        int r, g, b;

        for ( x = 0; x < imgRef.getXSize(); x++ ) {
            for ( y = 0; y < imgRef.getYSize(); y++ ) {
                imgRef.getPixelRgb(x, y, p);
                r = gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getR()), gamma);
                g = gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getG()), gamma);
                b = gammaCorrection8bits(VSDK.signedByte2unsignedInteger(p.getB()), gamma);
                p.setR(VSDK.unsigned8BitInteger2signedByte(r));
                p.setG(VSDK.unsigned8BitInteger2signedByte(g));
                p.setB(VSDK.unsigned8BitInteger2signedByte(b));
                imgRef.putPixelRgb(x, y, p);
            }
        }
    }

    /**
    Given the `inputRef` and `outputRef` previously created images, fills in
    `outputRef`'s space the `this` image using bilinear interpolation.
    \todo  worked well only in the growing case. Must add the shrinking
    case for area averaging.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call.
    public static void resize(Image inputRef, Image outputRef)
    {
        int xSizeIn = inputRef.getXSize();
        int ySizeIn = inputRef.getYSize(); 
        int xSizeOut = outputRef.getXSize();
        int ySizeOut = outputRef.getYSize();
        double u, v;
        int x, y;
        /// OWN: used only in this method; released at its end.
        ColorRgb source;
        RGBPixel target = new RGBPixel();
        RGBPixel acum;

        if ( xSizeOut == xSizeIn && ySizeOut == ySizeIn ) {
            copy(inputRef, outputRef);
        }
        else if ( xSizeOut > xSizeIn && ySizeOut > ySizeIn ) {
            for ( x = 0; x < xSizeOut; x++ ) {
                for ( y = 0; y < ySizeOut; y++ ) {
                    u = ((double)x)/((double)(xSizeOut));
                    v = ((double)y)/((double)(ySizeOut));
                    source = inputRef.getColorRgbBiLinear(u, v);
                    target.setR(VSDK.unsigned8BitInteger2signedByte((int)(source.r()*255)));
                    target.setG(VSDK.unsigned8BitInteger2signedByte((int)(source.g()*255)));
                    target.setB(VSDK.unsigned8BitInteger2signedByte((int)(source.b()*255)));
                    outputRef.putPixelRgb(x, y, target);
                }
            }
        }
        else {
            outputRef.init(xSizeOut, ySizeOut);
            double xf = (((double)xSizeIn) / ((double)xSizeOut));
            double yf = (((double)ySizeIn) / ((double)ySizeOut));
            // A dimension that grows takes one input pixel
            int xfi = Math.max(1, (int)xf);
            int yfi = Math.max(1, (int)yf);
            double w = (xfi * yfi);
            double acumr;
            double acumg;
            double acumb;

            int xx, yy, x0, y0, x1, y1;
            acum = new RGBPixel();
            for ( xx = 0; xx < xSizeOut; xx++ ) {
                for ( yy = 0; yy < ySizeOut; yy++ ) {
                    acumr = acumg = acumb = 0.0;

                    x0 = (int)(((double)xx)*xf);
                    x1 = x0 + xfi;
                    for ( x = x0; x < x1 && x < xSizeIn; x++ ) {
                        y0 = (int)(((double)yy)*yf);
                        y1 = y0 + yfi;
                        for ( y = y0; y < y1 && y < ySizeIn; y++ ) {
                            target = inputRef.getPixelRgb(x, y);
                            acumr += VSDK.signedByte2unsignedInteger(target.getR());
                            acumg += VSDK.signedByte2unsignedInteger(target.getG());
                            acumb += VSDK.signedByte2unsignedInteger(target.getB());
                        }
                    }

                    acum.setR(VSDK.unsigned8BitInteger2signedByte((int)(acumr / w)));
                    acum.setG(VSDK.unsigned8BitInteger2signedByte((int)(acumg / w)));
                    acum.setB(VSDK.unsigned8BitInteger2signedByte((int)(acumb / w)));

                    outputRef.putPixelRgb(xx, yy, acum);
                }
            }
        }
    }

    /**
    Copies the contents from the `inputRef` image to the `outputRef` image. Note that
    this method can serve also as a format conversion between different Image
    formats (i.e. convert an RGBImageUncompressed to an IndexedColorImageUncompressed).
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call.
    public static void copy(Image inputRef, Image outputRef)
    {
        int xSize = inputRef.getXSize();
        int ySize = inputRef.getYSize();
        int x, y;
        RGBPixel target;

        outputRef.init(xSize, ySize);
        for ( x = 0; x < xSize; x++ ) {
            for ( y = 0; y < ySize; y++ ) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x, y, target);
            }
        }
    }

    /**
    Takes the greater dimension of the input image, and uses it to create an
    output square image of such dimension. Then copies the input image
    centered in the output image.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call.
    public static void squareFill(Image inputRef, Image outputRef)
    {
        int xSize = inputRef.getXSize();
        int ySize = inputRef.getYSize();
        int x, y;
        RGBPixel target;
        int maxSize = xSize;

        if ( ySize > maxSize ) {
            maxSize = ySize;
        }
        outputRef.init(maxSize, maxSize);

        int dx, dy;
        dx = (maxSize-xSize)/2;
        dy = (maxSize-ySize)/2;
        for ( x = 0; x < xSize; x++ ) {
            for ( y = 0; y < ySize; y++ ) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x+dx, y+dy, target);
            }
        }
    }

    /**
    Grows the input image copying the input in the center of a border of
    `border` size.
    */
    /// BORROW: `inputRef`, `outputRef`: valid during the call.
    public static void frame(Image inputRef, Image outputRef, int border)
    {
        int xSize = inputRef.getXSize();
        int ySize = inputRef.getYSize();
        int x, y;
        RGBPixel target;

        outputRef.init(xSize+2*border, ySize+2*border);

        int dx, dy;
        for ( x = 0; x < xSize; x++ ) {
            for ( y = 0; y < ySize; y++ ) {
                target = inputRef.getPixelRgb(x, y);
                outputRef.putPixelRgb(x+border, y+border, target);
            }
        }
    }

    /**
    This method extracts a region of interest from source image rectangle
    including points from <x0Roi, y0Roi> to <x1Roi, y1Roi>.
    */
    /// BORROW: `sourceRef`, `roiRef`: valid during the call.
    public static void extractRoi(Image sourceRef, Image roiRef,
        int x0Roi, int y0Roi, int x1Roi, int y1Roi)
    {
        int tmp;
        int dx, dy;

        //-----------------------------------------------------------------
        if ( x0Roi > x1Roi ) {
            tmp = x0Roi;
            x0Roi = x1Roi;
            x1Roi = tmp;
        }
        if ( y0Roi > y1Roi ) {
            tmp = y0Roi;
            y0Roi = y1Roi;
            y1Roi = tmp;
        }
        if ( x0Roi < 0 ) x0Roi = 0;
        if ( y0Roi < 0 ) y0Roi = 0;
        if ( x1Roi >= sourceRef.getXSize() ) x1Roi = sourceRef.getXSize()-1;
        if ( y1Roi >= sourceRef.getYSize() ) y1Roi = sourceRef.getYSize()-1;
        if ( x0Roi >= sourceRef.getXSize() ||
             y0Roi >= sourceRef.getYSize()) {
            return;
        }
        dx = x1Roi - x0Roi + 1;
        dy = y1Roi - y0Roi + 1;

        //-----------------------------------------------------------------
        RGBPixel target;
        int x, y;

        roiRef.init(dx, dy);
        for ( x = 0; x < dx; x++ ) {
            for ( y = 0; y < dy; y++ ) {
                target = sourceRef.getPixelRgb(x0Roi+x, y0Roi+y);
                roiRef.putPixelRgb(x, y, target);
            }
        }
    }

    /**
    A distance field is a scalar map where each pixel value correspond to the
    nearest distance to an "inside" pixel.
    Every pixel in the input image with a value greater or equal to `threshold`
    will be noted as "inside", otherwise will be "outside".
    This implements the naive, real, full, simple (direct) and non-optimized
    version of the algorithm, which doesn't have extra memory requirements
    and has the following complexity:
       - Time: O(N^4)
       - Space: O(2*N^2)
    Where N is the size in pixels of a squared input image for the square
    image case.
    This version of the algorithm is provided for reference (comparison between
    this algorithm results and optimized versions' results). Its use is not
    recommended for applications' use. Use processDistanceFieldWithArray
    instead.
    */
    /// BORROW: `inInputRef`, `outOutputRef`: valid during the call.
    public static boolean
    processDistanceField(Image inInputRef, IndexedColorImageUncompressed outOutputRef,
        int threshold)
    {
        if ( inInputRef == null || outOutputRef == null ) {
            return false;
        }

        int dx = inInputRef.getXSize();
        int dy = inInputRef.getYSize();

        if ( dx != outOutputRef.getXSize() || dy != outOutputRef.getYSize() ) {
            return false;
        }

        int x, y, xx, yy;
        RGBPixel p;
        double dist2;
        double maxdist2 = ((double)dx)*((double)dx) + ((double)dy)*((double)dy);
        double mindist2;
        double maxdist = Math.sqrt(maxdist2);
        int val;

        for ( x = 0; x < dx; x++ ) {
            for ( y = 0; y < dy; y++ ) {
                // Calculate the nearest distance to output (x, y)
                mindist2 = maxdist2;

                for ( xx = 0; xx < dx; xx++ ) {
                    for ( yy = 0; yy < dy; yy++ ) {
                        p = inInputRef.getPixelRgb(xx, yy);
                        val = (VSDK.signedByte2unsignedInteger(p.getR()) +
                               VSDK.signedByte2unsignedInteger(p.getG()) +
                               VSDK.signedByte2unsignedInteger(p.getB())) / 3;
        
                        if ( val >= threshold ) {
                            dist2 = 
                         ((double)xx - (double)x) * ((double)xx - (double)x) +
                         ((double)yy - (double)y) * ((double)yy - (double)y);

                            if ( dist2 < mindist2 ) {
                                mindist2 = dist2;
                            }
                        }
                    }
                }

                // Set output value to current mindistance
                val = (int)((Math.sqrt(mindist2) / maxdist)*255.0);
                outOutputRef.putPixel(x, y,
                    VSDK.unsigned8BitInteger2signedByte(val));
            }
        }

        return true;
    }

    /**
    A distance field is a scalar map where each pixel value correspond to the
    nearest distance to an "inside" pixel.
    Every pixel in the input image with a value greater or equal to `threshold`
    will be noted as "inside", otherwise will be "outside".
    This implements an optimized version of the algorithm in method
    `processDistanceField`. Current optimization was made using a dynamic
    programming technique which requires an extra preprocessing step and
    and array, which is of N^2 positions in the worst case.
    Algorithm with optimization is bounded by
       - Time: O(N^4)
       - Space: O(3*N^2)
    but falls to
       - Time: O((2+K)*N^2)
       - Space: O(2*N^2+K)
    where K is usually N*0.06 in contour type images.

    Where N is the size in pixels of a squared input image for the square
    image case.
    This version of the algorithm is provided for reference (comparison between
    this algorithm results and optimized versions' results). Its use is not
    recommended for applications' use. Use processDistanceFieldWithArray
    instead.
    */
    /// BORROW: `inInputRef`, `outOutputRef`: valid during the call.
    public static boolean
    processDistanceFieldWithArray(Image inInputRef, IndexedColorImageUncompressed outOutputRef,
        int threshold)
    {
        if ( inInputRef == null || outOutputRef == null ) {
            return false;
        }

        int dx = inInputRef.getXSize();
        int dy = inInputRef.getYSize();

        if ( dx != outOutputRef.getXSize() || dy != outOutputRef.getYSize() ) {
            return false;
        }

        int x, y;
        int arrSize = 0;
        RGBPixel p;
        int val;

        //- Preprocessing phase 1: determine number of zero distance pixels
        for ( x = 0; x < dx; x++ ) {
            for ( y = 0; y < dy; y++ ) {
                p = inInputRef.getPixelRgb(x, y);
                val = (VSDK.signedByte2unsignedInteger(p.getR()) +
                       VSDK.signedByte2unsignedInteger(p.getG()) +
                       VSDK.signedByte2unsignedInteger(p.getB())) / 3;
                if ( val >= threshold ) {
                    arrSize++;
                }
            }
        }

        //- Preprocessing phase 2: fill array with 0-distance pixel coords.
        int xcoords[];
        int ycoords[];
        int i = 0;

        xcoords = new int[arrSize];
        ycoords = new int[arrSize];
        for ( x = 0; x < dx; x++ ) {
            for ( y = 0; y < dy; y++ ) {
                p = inInputRef.getPixelRgb(x, y);
                val = (VSDK.signedByte2unsignedInteger(p.getR()) +
                       VSDK.signedByte2unsignedInteger(p.getG()) +
                       VSDK.signedByte2unsignedInteger(p.getB())) / 3;
                if ( val >= threshold ) {
                    xcoords[i] = x;
                    ycoords[i] = y;
                    i++;
                }
            }
        }

        //- Optimized distance field algorithm ----------------------------
        int xx, yy;
        double dist2;
        double maxdist2 = ((double)dx)*((double)dx) + ((double)dy)*((double)dy);
        double mindist2;
        double maxdist = Math.sqrt(maxdist2);

        for ( x = 0; x < dx; x++ ) {
            for ( y = 0; y < dy; y++ ) {
                mindist2 = maxdist2;
                for ( i = 0; i < arrSize; i++ ) {
                    xx = xcoords[i];
                    yy = ycoords[i];
                    dist2 = 
                      ((double)xx - (double)x) * ((double)xx - (double)x) +
                      ((double)yy - (double)y) * ((double)yy - (double)y);
                    if ( dist2 < mindist2 ) {
                        mindist2 = dist2;
                    }
                }
                // Set output value to current mindistance
                val = (int)((Math.sqrt(mindist2) / maxdist)*255.0);
                outOutputRef.putPixel(x, y,
                    VSDK.unsigned8BitInteger2signedByte(val));
            }
        }
        return true;
    }

}
