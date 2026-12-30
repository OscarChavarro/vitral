/**
Implements mapped textures: image map, bump map, and material map.
Supports planar, spherical, cylindrical, and torus UV projections.
*/

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/IndexedColorImageHDRUncompressed.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageTexture.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureInterpolationTypes.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h"
#include "java/lang/Math.h"

static constexpr int MAX_PTS = 4;

/**
2-D to 3-D procedural texture mapping of a bitmap onto an object.
Planar method by DKB and AAC: transform, find 2-D coords from 3-D, return pixel
color. Specialized projections (cylindrical, spherical, torus) by Alexander
Enzmann.
*/
void
ImageTexture::imageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, ColorRgba *colorRef,
    double smallTolerance) const
{
    SolidTextureCoordinateMapper coordinateMapper;
    double xCoordinate = 0.0;
    double yCoordinate = 0.0;
    int regNumber;

    if (coordinateMapper.map(x, y, z, imageRef, &xCoordinate, &yCoordinate, smallTolerance)) {
        colorRef->setR(1.0); colorRef->setG(1.0); colorRef->setB(1.0); colorRef->setA(1.0);
        return;
    }
    imageColorAt(imageRef, xCoordinate, yCoordinate, colorRef, &regNumber);
}

/**
Takes an intersection point and a texture; returns a new texture based on
the index/color of that point in an image/getMaterials map.
*/
int
ImageTexture::materialMap(
    const Vector3Dd *intersectionPointRef,
    const Matrix4x4d *textureTransformationInverseRef,
    const ControlledRGBAImageHDRUncompressed *materialImageRef,
    int numberOfMaterials,
    double smallTolerance) const
{
    SolidTextureCoordinateMapper coordinateMapper;
    Vector3Dd transformedPoint;
    double x;
    double y;
    double z;
    double xCoordinate = 0.0;
    double yCoordinate = 0.0;
    int regNumber = 0;
    ColorRgba color(0.0, 0.0, 0.0, 0.0);

    if (textureTransformationInverseRef) {
        transformedPoint = textureTransformationInverseRef->transpose().multiply(
            *intersectionPointRef);
    } else {
        transformedPoint = *intersectionPointRef;
    }

    x = transformedPoint.x();
    y = transformedPoint.y();
    z = transformedPoint.z();

    // Now we have transformed x, y, z: use image mapping to determine texture index
    int materialNumber;

    if (coordinateMapper.map(x, y, z, materialImageRef, &xCoordinate, &yCoordinate, smallTolerance)) {
        materialNumber = 0;
    } else {
        imageColorAt(materialImageRef, xCoordinate, yCoordinate, &color, &regNumber);

        if (materialImageRef->getIndexedData() == nullptr) {
            materialNumber = (int)(color.getR() * 255.0 + 0.5);
        } else {
            materialNumber = regNumber;
        }
    }

    if (numberOfMaterials > 0 && materialNumber >= numberOfMaterials) {
        materialNumber %= numberOfMaterials;
    }
    if (materialNumber < numberOfMaterials) {
        return materialNumber;
    }
    return -1;
}

void
ImageTexture::bumpMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *bumpImageRef, double bumpAmount,
    Vector3Dd *normalRef, double smallTolerance) const
{
    SolidTextureCoordinateMapper coordinateMapper;
    double xCoordinate = 0.0;
    double yCoordinate = 0.0;
    int index;
    int index2;
    int index3;
    ColorRgba color(0.0, 0.0, 0.0, 0.0);
    ColorRgba color2(0.0, 0.0, 0.0, 0.0);
    ColorRgba color3(0.0, 0.0, 0.0, 0.0);
    Vector3Dd p1;
    Vector3Dd p2;
    Vector3Dd p3;
    Vector3Dd bumpNormal;
    Vector3Dd xPrime;
    Vector3Dd yPrime;
    Vector3Dd zPrime;
    Vector3Dd temp;
    double length;

    // going to have to change this
    // need to know if bump point is off of image for all 3 points

    if (coordinateMapper.map(x, y, z, bumpImageRef, &xCoordinate, &yCoordinate, smallTolerance)) {
        color.setR(1.0); color.setG(1.0); color.setB(1.0); color.setA(1.0);
        index = 255;
        return;
    }
    imageColorAt(bumpImageRef, xCoordinate, yCoordinate, &color, &index);

    xCoordinate--;
    yCoordinate++;
    if (xCoordinate < 0.0) {
        xCoordinate += (double)bumpImageRef->getXSize();
    } else if (xCoordinate >= bumpImageRef->getXSize()) {
        xCoordinate -= (double)bumpImageRef->getXSize();
    }
    if (yCoordinate < 0.0) {
        yCoordinate += (double)bumpImageRef->getYSize();
    } else if (yCoordinate >= (double)bumpImageRef->getYSize()) {
        yCoordinate -= (double)bumpImageRef->getYSize();
    }
    imageColorAt(
        bumpImageRef, xCoordinate, yCoordinate, &color2, &index2);

    xCoordinate += 2.0;
    if (xCoordinate < 0.0) {
        xCoordinate += (double)bumpImageRef->getXSize();
    } else if (xCoordinate >= bumpImageRef->getXSize()) {
        xCoordinate -= (double)bumpImageRef->getXSize();
    }

    imageColorAt(
        bumpImageRef, xCoordinate, yCoordinate, &color3, &index3);

    if (bumpImageRef->getIndexedData() == nullptr ||
        bumpImageRef->getUseColorFlag()) {
        p1 = Vector3Dd(0,
            bumpAmount *
                (0.299 * color.getR() + 0.587 * color.getG() + 0.114 * color.getB()),
            0);
        p2 = Vector3Dd(0,
            bumpAmount *
                (0.299 * color2.getR() + 0.587 * color2.getG() +
                    0.114 * color2.getB()),
            1);
        p3 = Vector3Dd(1,
            bumpAmount *
                (0.299 * color3.getR() + 0.587 * color3.getG() +
                    0.114 * color3.getB()),
            1);
    } else {
        p1 = Vector3Dd(0, bumpAmount * index, 0);
        p2 = Vector3Dd(0, bumpAmount * index2, 1);
        p3 = Vector3Dd(1, bumpAmount * index3, 1);
    }

    // We have points 1, 2, 3 for a triangle; compute the surface normal
    xPrime = p1.subtract(p2);
    yPrime = p3.subtract(p2);
    bumpNormal = yPrime.crossProduct(xPrime);
    bumpNormal = bumpNormal.normalizedFast();

    *&yPrime = Vector3Dd(normalRef->x(), normalRef->y(), normalRef->z());
    *&temp = Vector3Dd(0.0, 1.0, 0.0);
    xPrime = yPrime.crossProduct(temp);
    length = xPrime.length();
    if (length < 1.0e-9) {
        if (java::Math::abs(normalRef->y() - 1.0) < smallTolerance) {
            *&yPrime = Vector3Dd(0.0, 1.0, 0.0);
            *&xPrime = Vector3Dd(1.0, 0.0, 0.0);
            length = 1.0;
        } else {
            *&yPrime = Vector3Dd(0.0, -1.0, 0.0);
            *&xPrime = Vector3Dd(1.0, 0.0, 0.0);
            length = 1.0;
        }
    }
    xPrime = xPrime.multiply(1.0 / length);
    zPrime = xPrime.crossProduct(yPrime);
    zPrime = zPrime.normalizedFast();
    xPrime = xPrime.multiply(bumpNormal.x());
    yPrime = yPrime.multiply(bumpNormal.y());
    zPrime = zPrime.multiply(bumpNormal.z());
    temp = xPrime.add(yPrime);
    *normalRef = temp.add(zPrime);
    *normalRef = (*normalRef).normalizedFast();
}

void
ImageTexture::imageColorAt(
    const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate, ColorRgba *colorRef, int *indexRef) const
{
    switch (imageRef->getInterpolationType()) {
      case (int)ImageToSolidTextureInterpolationTypes::NO_INTERPOLATION:
        noInterpolation(imageRef, xCoordinate, yCoordinate, colorRef, indexRef);
        break;
      default:
        interp(imageRef, xCoordinate, yCoordinate, colorRef, indexRef);
        break;
    }
}

void
ImageTexture::noInterpolation(
    const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate, ColorRgba *colorRef, int *indexRef) const
{
    while (xCoordinate < 0.0) {
        xCoordinate += (double)imageRef->getXSize();
    }
    while (xCoordinate >= (double)imageRef->getXSize()) {
        xCoordinate -= (double)imageRef->getXSize();
    }
    while (yCoordinate < 0.0) {
        yCoordinate += (double)imageRef->getYSize();
    }
    while (yCoordinate >= (double)imageRef->getYSize()) {
        yCoordinate -= (double)imageRef->getYSize();
    }

    const int x = (int)xCoordinate;
    const int y = (int)yCoordinate;

    if (imageRef->getIndexedData() == nullptr) {
        RGBAPixelHDR pixel;
        imageRef->getPixel(x, y, &pixel);
        colorRef->setR(colorRef->getR() + (double)pixel.getR() / 255.0);
        colorRef->setG(colorRef->getG() + (double)pixel.getG() / 255.0);
        colorRef->setB(colorRef->getB() + (double)pixel.getB() / 255.0);
        *indexRef = -1;
    } else {
        /// BORROW: result of `ControlledRGBAImageHDRUncompressed::getIndexedData`; valid in this
        /// function; never deleted here.
        const IndexedColorImageHDRUncompressed *idxRef = imageRef->getIndexedData();
        *indexRef = idxRef->getPixel(x, y);
        /// BORROW: a member; valid in this function; never deleted here.
        const RGBAPixelHDR *mapColorRef = &idxRef->getColorTable()[*indexRef];
        colorRef->setR(colorRef->getR() + (double)mapColorRef->getR() / 255.0);
        colorRef->setG(colorRef->getG() + (double)mapColorRef->getG() / 255.0);
        colorRef->setB(colorRef->getB() + (double)mapColorRef->getB() / 255.0);
        colorRef->setA(colorRef->getA() + (double)mapColorRef->getA() / 255.0);
    }
}

/**
Interpolates color and alpha values when mapping.
*/
void
ImageTexture::interp(
    const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate, ColorRgba *colorRef, int *indexRef) const
{
    int cornersIndex[4];
    double indexCrn[4];
    ColorRgba cornerColor[4] = {
        ColorRgba(0.0, 0.0, 0.0, 0.0),
        ColorRgba(0.0, 0.0, 0.0, 0.0),
        ColorRgba(0.0, 0.0, 0.0, 0.0),
        ColorRgba(0.0, 0.0, 0.0, 0.0)};
    double redCrn[4];
    double greenCrn[4];
    double blueCrn[4];
    double alphaCrn[4];
    double val1 = 0;
    double val2 = 0;
    double val3 = 0;
    double val4 = 0;
    int x = (int)xCoordinate;
    int y = (int)yCoordinate;

    int i;

    // Sample the four surrounding pixels
    if (imageRef->getInterpolationType() == ImageToSolidTextureInterpolationTypes::BI_LINEAR) {
        noInterpolation(imageRef, (double)x + 1, (double)y,
            &cornerColor[0], &cornersIndex[0]);
        noInterpolation(imageRef, (double)x, (double)y, &cornerColor[1],
            &cornersIndex[1]);
        noInterpolation(imageRef, (double)x + 1, (double)y - 1,
            &cornerColor[2], &cornersIndex[2]);
        noInterpolation(imageRef, (double)x, (double)y - 1,
            &cornerColor[3], &cornersIndex[3]);
        for (i = 0; i < 4; i++) {
            redCrn[i] = cornerColor[i].getR();
            greenCrn[i] = cornerColor[i].getG();
            blueCrn[i] = cornerColor[i].getB();
            alphaCrn[i] = cornerColor[i].getA();
        }

        val1 = biLinear(redCrn, xCoordinate, yCoordinate);
        val2 = biLinear(greenCrn, xCoordinate, yCoordinate);
        val3 = biLinear(blueCrn, xCoordinate, yCoordinate);
        val4 = biLinear(alphaCrn, xCoordinate, yCoordinate);
    }
    if (imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::NORMALIZED_DIST) {
        noInterpolation(imageRef, (double)x, (double)y - 1,
            &cornerColor[0], &cornersIndex[0]);
        noInterpolation(imageRef, (double)x + 1, (double)y - 1,
            &cornerColor[1], &cornersIndex[1]);
        noInterpolation(imageRef, (double)x, (double)y, &cornerColor[2],
            &cornersIndex[2]);
        noInterpolation(imageRef, (double)x + 1, (double)y,
            &cornerColor[3], &cornersIndex[3]);
        for (i = 0; i < 4; i++) {
            redCrn[i] = cornerColor[i].getR();
            greenCrn[i] = cornerColor[i].getG();
            blueCrn[i] = cornerColor[i].getB();
            alphaCrn[i] = cornerColor[i].getA();
        }

        val1 = normDist(redCrn, xCoordinate, yCoordinate);
        val2 = normDist(greenCrn, xCoordinate, yCoordinate);
        val3 = normDist(blueCrn, xCoordinate, yCoordinate);
        val4 = normDist(alphaCrn, xCoordinate, yCoordinate);
    }

    if (imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::NEAREST_NEIGHBOR ||
        imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::CUBIC_SPLINE) {
        // The pixel (i, j) is at the position (i, j + 1), as in the other cases
        ColorRgba value(0.0, 0.0, 0.0, 0.0);
        noInterpolation(imageRef, std::floor(xCoordinate + 0.5),
            std::floor(yCoordinate + 0.5) - 1.0, &value, indexRef);
        if (imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::CUBIC_SPLINE) {
            cubicSpline(imageRef, xCoordinate, yCoordinate, &value);
        }
        val1 = value.getR();
        val2 = value.getG();
        val3 = value.getB();
        val4 = value.getA();
    }

    colorRef->setR(colorRef->getR() + val1);
    colorRef->setG(colorRef->getG() + val2);
    colorRef->setB(colorRef->getB() + val3);
    colorRef->setA(colorRef->getA() + val4);

    // Use bi-linear for index; try average later
    if (imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::BI_LINEAR) {
        for (i = 0; i < 4; i++) {
            indexCrn[i] = (double)cornersIndex[i];
        }
        *indexRef = (int)(biLinear(indexCrn, xCoordinate, yCoordinate) + 0.5);
    }
    if (imageRef->getInterpolationType() == (int)ImageToSolidTextureInterpolationTypes::NORMALIZED_DIST) {
        for (i = 0; i < 4; i++) {
            indexCrn[i] = (double)cornersIndex[i];
        }
        *indexRef = (int)(normDist(indexCrn, xCoordinate, yCoordinate) + 0.5);
    }
}

/// BORROW: `weightsRef`: valid during the call; never deleted here.
static void cubicWeights(double t, double *weightsRef)
{
    double t2 = t * t;
    double t3 = t2 * t;
    weightsRef[0] = 0.5 * (2.0 * t2 - t - t3);
    weightsRef[1] = 0.5 * (2.0 - 5.0 * t2 + 3.0 * t3);
    weightsRef[2] = 0.5 * (t + 4.0 * t2 - 3.0 * t3);
    weightsRef[3] = 0.5 * (t3 - t2);
}

static double clampToUnit(double value)
{
    if (value < 0.0) {
        return 0.0;
    }
    return value > 1.0 ? 1.0 : value;
}

/**
Catmull-Rom spline over the 4x4 pixels around the given position.
*/
void
ImageTexture::cubicSpline(
    const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate, ColorRgba *colorRef) const
{
    int x = (int)xCoordinate;
    int y = (int)yCoordinate;
    double xWeights[MAX_PTS];
    double yWeights[MAX_PTS];
    double r = 0.0;
    double g = 0.0;
    double b = 0.0;
    double a = 0.0;

    cubicWeights(xCoordinate - x, xWeights);
    cubicWeights(yCoordinate - y, yWeights);
    for (int j = 0; j < MAX_PTS; j++) {
        for (int i = 0; i < MAX_PTS; i++) {
            ColorRgba pixelColor(0.0, 0.0, 0.0, 0.0);
            int pixelIndex;
            double weight = xWeights[i] * yWeights[j];
            noInterpolation(imageRef, x + i - 1.0, y + j - 2.0, &pixelColor, &pixelIndex);
            r += weight * pixelColor.getR();
            g += weight * pixelColor.getG();
            b += weight * pixelColor.getB();
            a += weight * pixelColor.getA();
        }
    }
    // The spline can go out of the range of the pixels
    colorRef->setR(clampToUnit(r));
    colorRef->setG(clampToUnit(g));
    colorRef->setB(clampToUnit(b));
    colorRef->setA(clampToUnit(a));
}

/**
Bi-linear interpolation. From an article by Girish T. Hagan in
C Programmer's Journal V 9 No. 8; adapted for POV-Ray by CdW.
*/
double
ImageTexture::biLinear(const double *cornersRef, double x, double y) const
{
    double p;
    double q;

    p = x - (int)x;
    q = y - (int)y;

    return (p * q * *cornersRef) + (q * (1 - p) * *(cornersRef + 1)) +
          (p * (1 - q) * *(cornersRef + 2)) + ((1 - p) * (1 - q) * *(cornersRef + 3));
}

inline double
ImageTexture::pythagoreanSq(double a, double b) const
{
    return a * a + b * b;
}

double
ImageTexture::normDist(const double *cornersRef, double x, double y) const
{
    double p;
    double q;
    double wts[MAX_PTS];
    double sumInvWts = 0.0;
    double sumI = 0.0;

    p = x - (int)x;
    q = y - (int)y;

    if ((p == 0.0) && (q == 0.0)) {
        return (*cornersRef); // Upper left
    }

    wts[0] = pythagoreanSq(p, q);
    wts[1] = pythagoreanSq(1 - p, q);
    wts[2] = pythagoreanSq(p, 1 - q);
    wts[3] = pythagoreanSq(1 - p, 1 - q);

    for (int i = 0; i < MAX_PTS; i++) {
        sumInvWts += 1 / wts[i];
        sumI += *(cornersRef + i) / wts[i];
    }

    return sumI / sumInvWts;
}
