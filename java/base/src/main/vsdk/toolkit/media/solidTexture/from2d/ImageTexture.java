package vsdk.toolkit.media.solidTexture.from2d;

import vsdk.toolkit.common.color.ColorRgba;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.image.IndexedColorImageHDRUncompressed;
import vsdk.toolkit.media.image.RGBAPixelHDR;

public final class ImageTexture
{
    private static final int MAX_PTS = 4;

    /// BORROW: `imageRef`, `colorRef`: valid during the call.
    public void imageMap(double x, double y, double z, ControlledRGBAImageHDRUncompressed imageRef,
                         ColorRgba colorRef, double smallTolerance)
    {
        SolidTextureCoordinateMapper mapper = new SolidTextureCoordinateMapper();
        double[] xc = {0.0};
        double[] yc = {0.0};
        int[] regNumber = {0};
        if ( mapper.map(x, y, z, imageRef, xc, yc, smallTolerance) ) {
            colorRef.setR(1.0);
            colorRef.setG(1.0);
            colorRef.setB(1.0);
            colorRef.setA(1.0);
            return;
        }
        imageColorAt(imageRef, xc[0], yc[0], colorRef, regNumber);
    }

    /// BORROW: `intersectionPointRef`, `textureTransformationInverseRef`, `materialImageRef`: valid
    /// during the call.
    public int materialMap(Vector3Dd intersectionPointRef, Matrix4x4d textureTransformationInverseRef,
                           ControlledRGBAImageHDRUncompressed materialImageRef,
                           int numberOfMaterials, double smallTolerance)
    {
        Vector3Dd transformedPoint;
        if ( textureTransformationInverseRef != null ) {
            transformedPoint = textureTransformationInverseRef.transpose().multiply(intersectionPointRef);
        }
        else {
            transformedPoint = intersectionPointRef;
        }

        SolidTextureCoordinateMapper mapper = new SolidTextureCoordinateMapper();
        double[] xc = {0.0};
        double[] yc = {0.0};
        int[] regNumber = {0};
        int materialNumber;
        if ( mapper.map(transformedPoint.x(), transformedPoint.y(), transformedPoint.z(),
                        materialImageRef, xc, yc, smallTolerance) ) {
            materialNumber = 0;
        }
        else {
            ColorRgba color = new ColorRgba();
            imageColorAt(materialImageRef, xc[0], yc[0], color, regNumber);
            if ( materialImageRef.getIndexedData() == null ) {
                materialNumber = (int)(color.getR() * 255.0 + 0.5);
            }
            else {
                materialNumber = regNumber[0];
            }
        }
        if ( numberOfMaterials > 0 && materialNumber >= numberOfMaterials ) {
            materialNumber %= numberOfMaterials;
        }
        if ( materialNumber < numberOfMaterials ) {
            return materialNumber;
        }
        return -1;
    }

    /// BORROW: `bumpImageRef`, `normalRef`: valid during the call.
    public Vector3Dd bumpMap(double x, double y, double z, ControlledRGBAImageHDRUncompressed bumpImageRef,
                             double bumpAmount, Vector3Dd normalRef, double smallTolerance)
    {
        SolidTextureCoordinateMapper mapper = new SolidTextureCoordinateMapper();
        double[] xc = {0.0};
        double[] yc = {0.0};
        if ( mapper.map(x, y, z, bumpImageRef, xc, yc, smallTolerance) ) {
            return normalRef;
        }

        int[] index = {0};
        int[] index2 = {0};
        int[] index3 = {0};
        ColorRgba color = new ColorRgba();
        ColorRgba color2 = new ColorRgba();
        ColorRgba color3 = new ColorRgba();
        imageColorAt(bumpImageRef, xc[0], yc[0], color, index);

        xc[0]--;
        yc[0]++;
        wrap(bumpImageRef, xc, yc);
        imageColorAt(bumpImageRef, xc[0], yc[0], color2, index2);

        xc[0] += 2.0;
        wrap(bumpImageRef, xc, yc);
        imageColorAt(bumpImageRef, xc[0], yc[0], color3, index3);

        Vector3Dd p1;
        Vector3Dd p2;
        Vector3Dd p3;
        if ( bumpImageRef.getIndexedData() == null || bumpImageRef.getUseColorFlag() ) {
            p1 = new Vector3Dd(0.0, bumpAmount * luminance(color), 0.0);
            p2 = new Vector3Dd(0.0, bumpAmount * luminance(color2), 1.0);
            p3 = new Vector3Dd(1.0, bumpAmount * luminance(color3), 1.0);
        }
        else {
            p1 = new Vector3Dd(0.0, bumpAmount * index[0], 0.0);
            p2 = new Vector3Dd(0.0, bumpAmount * index2[0], 1.0);
            p3 = new Vector3Dd(1.0, bumpAmount * index3[0], 1.0);
        }

        Vector3Dd xPrime = p1.subtract(p2);
        Vector3Dd yPrime = p3.subtract(p2);
        Vector3Dd bumpNormal = yPrime.crossProduct(xPrime).normalized();

        yPrime = new Vector3Dd(normalRef.x(), normalRef.y(), normalRef.z());
        Vector3Dd temp = new Vector3Dd(0.0, 1.0, 0.0);
        xPrime = yPrime.crossProduct(temp);
        double length = xPrime.length();
        if ( length < 1.0e-9 ) {
            if ( Math.abs(normalRef.y() - 1.0) < smallTolerance ) {
                yPrime = new Vector3Dd(0.0, 1.0, 0.0);
            }
            else {
                yPrime = new Vector3Dd(0.0, -1.0, 0.0);
            }
            xPrime = new Vector3Dd(1.0, 0.0, 0.0);
            length = 1.0;
        }
        xPrime = xPrime.multiply(1.0 / length);
        Vector3Dd zPrime = xPrime.crossProduct(yPrime).normalized();
        xPrime = xPrime.multiply(bumpNormal.x());
        yPrime = yPrime.multiply(bumpNormal.y());
        zPrime = zPrime.multiply(bumpNormal.z());
        return xPrime.add(yPrime).add(zPrime).normalized();
    }

    /// BORROW: `bumpImageRef`, `normalRef`: valid during the call.
    public void bumpMap(double x, double y, double z, ControlledRGBAImageHDRUncompressed bumpImageRef,
                        double bumpAmount, Vector3Dd[] normalRef, double smallTolerance)
    {
        normalRef[0] = bumpMap(x, y, z, bumpImageRef, bumpAmount, normalRef[0], smallTolerance);
    }

    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call.
    private void imageColorAt(ControlledRGBAImageHDRUncompressed imageRef, double xCoordinate,
                              double yCoordinate, ColorRgba colorRef, int[] indexRef)
    {
        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.NO_INTERPOLATION ) {
            noInterpolation(imageRef, xCoordinate, yCoordinate, colorRef, indexRef);
        }
        else {
            interp(imageRef, xCoordinate, yCoordinate, colorRef, indexRef);
        }
    }

    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call.
    private void noInterpolation(ControlledRGBAImageHDRUncompressed imageRef, double xCoordinate,
                                 double yCoordinate, ColorRgba colorRef, int[] indexRef)
    {
        double[] xw = {xCoordinate};
        double[] yw = {yCoordinate};
        wrap(imageRef, xw, yw);
        int x = (int)xw[0];
        int y = (int)yw[0];

        if ( imageRef.getIndexedData() == null ) {
            RGBAPixelHDR pixel = new RGBAPixelHDR();
            imageRef.getPixel(x, y, pixel);
            colorRef.setR(colorRef.getR() + pixel.getR() / 255.0);
            colorRef.setG(colorRef.getG() + pixel.getG() / 255.0);
            colorRef.setB(colorRef.getB() + pixel.getB() / 255.0);
            indexRef[0] = -1;
        }
        else {
            /// BORROW: result of `ControlledRGBAImageHDRUncompressed.getIndexedData`; valid in this
            /// method.
            IndexedColorImageHDRUncompressed idxRef = imageRef.getIndexedData();
            indexRef[0] = idxRef.getPixel(x, y);
            /// BORROW: a member; valid in this method.
            RGBAPixelHDR mapColorRef = idxRef.getColorTable()[indexRef[0]];
            colorRef.setR(colorRef.getR() + mapColorRef.getR() / 255.0);
            colorRef.setG(colorRef.getG() + mapColorRef.getG() / 255.0);
            colorRef.setB(colorRef.getB() + mapColorRef.getB() / 255.0);
            colorRef.setA(colorRef.getA() + mapColorRef.getA() / 255.0);
        }
    }

    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call.
    private void interp(ControlledRGBAImageHDRUncompressed imageRef, double xCoordinate,
                        double yCoordinate, ColorRgba colorRef, int[] indexRef)
    {
        int[] cornersIndex = new int[4];
        double[] indexCrn = new double[4];
        ColorRgba[] cornerColor = {
            new ColorRgba(), new ColorRgba(), new ColorRgba(), new ColorRgba()
        };
        double[] redCrn = new double[4];
        double[] greenCrn = new double[4];
        double[] blueCrn = new double[4];
        double[] alphaCrn = new double[4];
        double val1 = 0.0;
        double val2 = 0.0;
        double val3 = 0.0;
        double val4 = 0.0;
        int x = (int)xCoordinate;
        int y = (int)yCoordinate;

        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.BI_LINEAR ) {
            cornersIndex[0] = noInterpolationAt(imageRef, x + 1.0, y, cornerColor[0]);
            cornersIndex[1] = noInterpolationAt(imageRef, x, y, cornerColor[1]);
            cornersIndex[2] = noInterpolationAt(imageRef, x + 1.0, y - 1.0, cornerColor[2]);
            cornersIndex[3] = noInterpolationAt(imageRef, x, y - 1.0, cornerColor[3]);
            fillChannels(cornerColor, redCrn, greenCrn, blueCrn, alphaCrn);
            val1 = biLinear(redCrn, xCoordinate, yCoordinate);
            val2 = biLinear(greenCrn, xCoordinate, yCoordinate);
            val3 = biLinear(blueCrn, xCoordinate, yCoordinate);
            val4 = biLinear(alphaCrn, xCoordinate, yCoordinate);
        }
        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST ) {
            cornersIndex[0] = noInterpolationAt(imageRef, x, y - 1.0, cornerColor[0]);
            cornersIndex[1] = noInterpolationAt(imageRef, x + 1.0, y - 1.0, cornerColor[1]);
            cornersIndex[2] = noInterpolationAt(imageRef, x, y, cornerColor[2]);
            cornersIndex[3] = noInterpolationAt(imageRef, x + 1.0, y, cornerColor[3]);
            fillChannels(cornerColor, redCrn, greenCrn, blueCrn, alphaCrn);
            val1 = normDist(redCrn, xCoordinate, yCoordinate);
            val2 = normDist(greenCrn, xCoordinate, yCoordinate);
            val3 = normDist(blueCrn, xCoordinate, yCoordinate);
            val4 = normDist(alphaCrn, xCoordinate, yCoordinate);
        }

        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.NEAREST_NEIGHBOR ||
             imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE ) {
            // The pixel (i, j) is at the position (i, j + 1), as in the other cases
            ColorRgba value = new ColorRgba();
            indexRef[0] = noInterpolationAt(imageRef, Math.floor(xCoordinate + 0.5),
                Math.floor(yCoordinate + 0.5) - 1.0, value);
            if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.CUBIC_SPLINE ) {
                value = cubicSpline(imageRef, xCoordinate, yCoordinate);
            }
            val1 = value.getR();
            val2 = value.getG();
            val3 = value.getB();
            val4 = value.getA();
        }

        colorRef.setR(colorRef.getR() + val1);
        colorRef.setG(colorRef.getG() + val2);
        colorRef.setB(colorRef.getB() + val3);
        colorRef.setA(colorRef.getA() + val4);
        for ( int i = 0; i < 4; i++ ) {
            indexCrn[i] = cornersIndex[i];
        }
        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.BI_LINEAR ) {
            indexRef[0] = (int)(biLinear(indexCrn, xCoordinate, yCoordinate) + 0.5);
        }
        if ( imageRef.getInterpolationTypeEnum() == ImageToSolidTextureInterpolationTypes.NORMALIZED_DIST ) {
            indexRef[0] = (int)(normDist(indexCrn, xCoordinate, yCoordinate) + 0.5);
        }
    }

    /**
    Catmull-Rom spline over the 4x4 pixels around the given position.
    */
    /// BORROW: `imageRef`: valid during the call.
    private ColorRgba cubicSpline(ControlledRGBAImageHDRUncompressed imageRef, double xCoordinate,
                                  double yCoordinate)
    {
        int x = (int)xCoordinate;
        int y = (int)yCoordinate;
        double[] xWeights = cubicWeights(xCoordinate - x);
        double[] yWeights = cubicWeights(yCoordinate - y);
        double r = 0.0;
        double g = 0.0;
        double b = 0.0;
        double a = 0.0;
        for ( int j = 0; j < MAX_PTS; j++ ) {
            for ( int i = 0; i < MAX_PTS; i++ ) {
                ColorRgba pixelColor = new ColorRgba();
                double weight = xWeights[i] * yWeights[j];
                noInterpolationAt(imageRef, x + i - 1.0, y + j - 2.0, pixelColor);
                r += weight * pixelColor.getR();
                g += weight * pixelColor.getG();
                b += weight * pixelColor.getB();
                a += weight * pixelColor.getA();
            }
        }
        // The spline can go out of the range of the pixels
        ColorRgba value = new ColorRgba();
        value.setR(clampToUnit(r));
        value.setG(clampToUnit(g));
        value.setB(clampToUnit(b));
        value.setA(clampToUnit(a));
        return value;
    }

    private static double[] cubicWeights(double t)
    {
        double t2 = t * t;
        double t3 = t2 * t;
        return new double[] {
            0.5 * (2.0 * t2 - t - t3),
            0.5 * (2.0 - 5.0 * t2 + 3.0 * t3),
            0.5 * (t + 4.0 * t2 - 3.0 * t3),
            0.5 * (t3 - t2)
        };
    }

    private static double clampToUnit(double value)
    {
        return Math.max(0.0, Math.min(1.0, value));
    }

    /// BORROW: `imageRef`: valid during the call.
    private int noInterpolationAt(ControlledRGBAImageHDRUncompressed imageRef, double x, double y,
                                  ColorRgba color)
    {
        int[] index = {0};
        noInterpolation(imageRef, x, y, color, index);
        return index[0];
    }

    /// BORROW: `cornersRef`: valid during the call.
    private double biLinear(double[] cornersRef, double x, double y)
    {
        double p = x - (int)x;
        double q = y - (int)y;
        return p * q * cornersRef[0] + q * (1.0 - p) * cornersRef[1] +
            p * (1.0 - q) * cornersRef[2] + (1.0 - p) * (1.0 - q) * cornersRef[3];
    }

    /// BORROW: `cornersRef`: valid during the call.
    private double normDist(double[] cornersRef, double x, double y)
    {
        double p = x - (int)x;
        double q = y - (int)y;
        if ( p == 0.0 && q == 0.0 ) {
            return cornersRef[0];
        }
        double[] wts = new double[MAX_PTS];
        wts[0] = pythagoreanSq(p, q);
        wts[1] = pythagoreanSq(1.0 - p, q);
        wts[2] = pythagoreanSq(p, 1.0 - q);
        wts[3] = pythagoreanSq(1.0 - p, 1.0 - q);
        double sumInvWts = 0.0;
        double sumI = 0.0;
        for ( int i = 0; i < MAX_PTS; i++ ) {
            sumInvWts += 1.0 / wts[i];
            sumI += cornersRef[i] / wts[i];
        }
        return sumI / sumInvWts;
    }

    private static double pythagoreanSq(double a, double b)
    {
        return a * a + b * b;
    }

    private static void fillChannels(ColorRgba[] cornerColor, double[] redCrn,
                                     double[] greenCrn, double[] blueCrn,
                                     double[] alphaCrn)
    {
        for ( int i = 0; i < 4; i++ ) {
            redCrn[i] = cornerColor[i].getR();
            greenCrn[i] = cornerColor[i].getG();
            blueCrn[i] = cornerColor[i].getB();
            alphaCrn[i] = cornerColor[i].getA();
        }
    }

    private static double luminance(ColorRgba color)
    {
        return 0.299 * color.getR() + 0.587 * color.getG() + 0.114 * color.getB();
    }

    /// BORROW: `imageRef`: valid during the call.
    private static void wrap(ControlledRGBAImageHDRUncompressed imageRef, double[] x, double[] y)
    {
        while ( x[0] < 0.0 ) x[0] += imageRef.getXSize();
        while ( x[0] >= imageRef.getXSize() ) x[0] -= imageRef.getXSize();
        while ( y[0] < 0.0 ) y[0] += imageRef.getYSize();
        while ( y[0] >= imageRef.getYSize() ) y[0] -= imageRef.getYSize();
    }
}
