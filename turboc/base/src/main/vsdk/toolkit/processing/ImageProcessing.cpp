#include <stddef.h>
#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "vsdk/toolkit/media/image/IndexedColorImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"
#include "vsdk/toolkit/media/image/RGBPixel.h"
#include "vsdk/toolkit/processing/ImageProcessing.h"


static int unsignedValue(char c)
{
    return (int)(unsigned char)c;
}

static char signedByte(int value)
{
    return (char)(value & 0xFF);
}

static int grayLevel(const RGBPixel& p)
{
    return (unsignedValue(p.getR()) + unsignedValue(p.getG()) + unsignedValue(p.getB())) / 3;
}


int ImageProcessing::gammaCorrection8bits(int in, double gamma)
{
    double a;
    double b;
    int out;

    a = ((double)in) / 255.0;
    b = pow(a, 1.0/gamma);
    out = (int)(b*255.0);

    return out;
}

void ImageProcessing::gammaCorrection(IndexedColorImageUncompressed* imgRef,
                                      double gamma)
{
    int x;
    int y;
    int val;

    for ( x = 0; x < imgRef->getXSize(); x++ ) {
        for ( y = 0; y < imgRef->getYSize(); y++ ) {
            val = unsignedValue(imgRef->getPixel(x, y));
            val = gammaCorrection8bits(val, gamma);
            imgRef->putPixel(x, y, signedByte(val));
        }
    }
}

void ImageProcessing::gammaCorrection(RGBImageUncompressed* imgRef, double gamma)
{
    int x;
    int y;
    RGBPixel p;
    int r;
    int g;
    int b;

    for ( x = 0; x < imgRef->getXSize(); x++ ) {
        for ( y = 0; y < imgRef->getYSize(); y++ ) {
            imgRef->getPixelRgb(x, y, &p);
            r = gammaCorrection8bits(unsignedValue(p.getR()), gamma);
            g = gammaCorrection8bits(unsignedValue(p.getG()), gamma);
            b = gammaCorrection8bits(unsignedValue(p.getB()), gamma);
            p.setR(signedByte(r));
            p.setG(signedByte(g));
            p.setB(signedByte(b));
            imgRef->putPixelRgb(x, y, &p);
        }
    }
}

void ImageProcessing::resize(Image* inputRef, Image* outputRef)
{
    int xSizeIn = inputRef->getXSize();
    int ySizeIn = inputRef->getYSize();
    int xSizeOut = outputRef->getXSize();
    int ySizeOut = outputRef->getYSize();
    double u;
    double v;
    int x;
    int y;
    RGBPixel target;
    RGBPixel acum;

    if ( xSizeOut == xSizeIn && ySizeOut == ySizeIn ) {
        copy(inputRef, outputRef);
    }
    else if ( xSizeOut > xSizeIn && ySizeOut > ySizeIn ) {
        for ( x = 0; x < xSizeOut; x++ ) {
            for ( y = 0; y < ySizeOut; y++ ) {
                u = ((double)x)/((double)(xSizeOut));
                v = ((double)y)/((double)(ySizeOut));
                /// OWN: deleted in this function.
                ColorRgb* source = inputRef->getColorRgbBiLinear(u, v);
                target.setR(signedByte((int)(source->r()*255)));
                target.setG(signedByte((int)(source->g()*255)));
                target.setB(signedByte((int)(source->b()*255)));
                delete source;
                outputRef->putPixelRgb(x, y, &target);
            }
        }
    }
    else {
        outputRef->init(xSizeOut, ySizeOut);
        double xf = (((double)xSizeIn) / ((double)xSizeOut));
        double yf = (((double)ySizeIn) / ((double)ySizeOut));
        // A dimension that grows takes one input pixel
        int xfi = xf < 1.0 ? 1 : (int)xf;
        int yfi = yf < 1.0 ? 1 : (int)yf;
        double w = (xfi * yfi);
        double acumr;
        double acumg;
        double acumb;

        int xx;
        int yy;
        int x0;
        int y0;
        int x1;
        int y1;
        for ( xx = 0; xx < xSizeOut; xx++ ) {
            for ( yy = 0; yy < ySizeOut; yy++ ) {
                acumr = acumg = acumb = 0.0;

                x0 = (int)(((double)xx)*xf);
                x1 = x0 + xfi;
                for ( x = x0; x < x1 && x < xSizeIn; x++ ) {
                    y0 = (int)(((double)yy)*yf);
                    y1 = y0 + yfi;
                    for ( y = y0; y < y1 && y < ySizeIn; y++ ) {
                        inputRef->getPixelRgb(x, y, &target);
                        acumr += unsignedValue(target.getR());
                        acumg += unsignedValue(target.getG());
                        acumb += unsignedValue(target.getB());
                    }
                }

                acum.setR(signedByte((int)(acumr / w)));
                acum.setG(signedByte((int)(acumg / w)));
                acum.setB(signedByte((int)(acumb / w)));

                outputRef->putPixelRgb(xx, yy, &acum);
            }
        }
    }
}

void ImageProcessing::copy(Image* inputRef, Image* outputRef)
{
    int xSize = inputRef->getXSize();
    int ySize = inputRef->getYSize();
    int x;
    int y;
    RGBPixel target;

    outputRef->init(xSize, ySize);
    for ( x = 0; x < xSize; x++ ) {
        for ( y = 0; y < ySize; y++ ) {
            inputRef->getPixelRgb(x, y, &target);
            outputRef->putPixelRgb(x, y, &target);
        }
    }
}

void ImageProcessing::squareFill(Image* inputRef, Image* outputRef)
{
    int xSize = inputRef->getXSize();
    int ySize = inputRef->getYSize();
    int x;
    int y;
    RGBPixel target;
    int maxSize = xSize;

    if ( ySize > maxSize ) {
        maxSize = ySize;
    }
    outputRef->init(maxSize, maxSize);

    int dx;
    int dy;
    dx = (maxSize-xSize)/2;
    dy = (maxSize-ySize)/2;
    for ( x = 0; x < xSize; x++ ) {
        for ( y = 0; y < ySize; y++ ) {
            inputRef->getPixelRgb(x, y, &target);
            outputRef->putPixelRgb(x+dx, y+dy, &target);
        }
    }
}

void ImageProcessing::frame(Image* inputRef, Image* outputRef, int border)
{
    int xSize = inputRef->getXSize();
    int ySize = inputRef->getYSize();
    int x;
    int y;
    RGBPixel target;

    outputRef->init(xSize+2*border, ySize+2*border);

    for ( x = 0; x < xSize; x++ ) {
        for ( y = 0; y < ySize; y++ ) {
            inputRef->getPixelRgb(x, y, &target);
            outputRef->putPixelRgb(x+border, y+border, &target);
        }
    }
}

void ImageProcessing::extractRoi(Image* sourceRef, Image* roiRef,
    int x0Roi, int y0Roi, int x1Roi, int y1Roi)
{
    int tmp;
    int dx;
    int dy;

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
    if ( x1Roi >= sourceRef->getXSize() ) x1Roi = sourceRef->getXSize()-1;
    if ( y1Roi >= sourceRef->getYSize() ) y1Roi = sourceRef->getYSize()-1;
    if ( x0Roi >= sourceRef->getXSize() ||
         y0Roi >= sourceRef->getYSize()) {
        return;
    }
    dx = x1Roi - x0Roi + 1;
    dy = y1Roi - y0Roi + 1;

    //-----------------------------------------------------------------
    RGBPixel target;
    int x;
    int y;

    roiRef->init(dx, dy);
    for ( x = 0; x < dx; x++ ) {
        for ( y = 0; y < dy; y++ ) {
            sourceRef->getPixelRgb(x0Roi+x, y0Roi+y, &target);
            roiRef->putPixelRgb(x, y, &target);
        }
    }
}

BOOLEAN ImageProcessing::processDistanceField(Image* inInputRef,
    IndexedColorImageUncompressed* outOutputRef, int threshold)
{
    if ( inInputRef == NULL || outOutputRef == NULL ) {
        return FALSE;
    }

    int dx = inInputRef->getXSize();
    int dy = inInputRef->getYSize();

    if ( dx != outOutputRef->getXSize() || dy != outOutputRef->getYSize() ) {
        return FALSE;
    }

    int x;
    int y;
    int xx;
    int yy;
    RGBPixel p;
    double dist2;
    double maxdist2 = ((double)dx)*((double)dx) + ((double)dy)*((double)dy);
    double mindist2;
    double maxdist = sqrt(maxdist2);
    int val;

    for ( x = 0; x < dx; x++ ) {
        for ( y = 0; y < dy; y++ ) {
            // Calculate the nearest distance to output (x, y)
            mindist2 = maxdist2;

            for ( xx = 0; xx < dx; xx++ ) {
                for ( yy = 0; yy < dy; yy++ ) {
                    inInputRef->getPixelRgb(xx, yy, &p);
                    val = grayLevel(p);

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
            val = (int)((sqrt(mindist2) / maxdist)*255.0);
            outOutputRef->putPixel(x, y, signedByte(val));
        }
    }

    return TRUE;
}

BOOLEAN ImageProcessing::processDistanceFieldWithArray(Image* inInputRef,
    IndexedColorImageUncompressed* outOutputRef, int threshold)
{
    if ( inInputRef == NULL || outOutputRef == NULL ) {
        return FALSE;
    }

    int dx = inInputRef->getXSize();
    int dy = inInputRef->getYSize();

    if ( dx != outOutputRef->getXSize() || dy != outOutputRef->getYSize() ) {
        return FALSE;
    }

    int x;
    int y;
    RGBPixel p;
    int val;

    //- Preprocessing: fill arrays with 0-distance pixel coords. ------
    ArrayList<int> xcoords;
    ArrayList<int> ycoords;
    for ( x = 0; x < dx; x++ ) {
        for ( y = 0; y < dy; y++ ) {
            inInputRef->getPixelRgb(x, y, &p);
            val = grayLevel(p);
            if ( val >= threshold ) {
                xcoords.add(x);
                ycoords.add(y);
            }
        }
    }

    //- Optimized distance field algorithm ----------------------------
    int i;
    int arrSize = (int)xcoords.size();
    int xx;
    int yy;
    double dist2;
    double maxdist2 = ((double)dx)*((double)dx) + ((double)dy)*((double)dy);
    double mindist2;
    double maxdist = sqrt(maxdist2);

    for ( x = 0; x < dx; x++ ) {
        for ( y = 0; y < dy; y++ ) {
            mindist2 = maxdist2;
            for ( i = 0; i < arrSize; i++ ) {
                xx = xcoords.get(i);
                yy = ycoords.get(i);
                dist2 =
                  ((double)xx - (double)x) * ((double)xx - (double)x) +
                  ((double)yy - (double)y) * ((double)yy - (double)y);
                if ( dist2 < mindist2 ) {
                    mindist2 = dist2;
                }
            }
            // Set output value to current mindistance
            val = (int)((sqrt(mindist2) / maxdist)*255.0);
            outOutputRef->putPixel(x, y, signedByte(val));
        }
    }
    return TRUE;
}
