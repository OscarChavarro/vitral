#ifndef __IMAGE_TEXTURE__
#define __IMAGE_TEXTURE__

#include "vsdk/toolkit/common/color/ColorRgba.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"
class ImageTexture {
  private:
    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call; never deleted here.
    void noInterpolation(const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate,
        ColorRgba *colorRef, int *indexRef) const;
    /// BORROW: `imageRef`, `colorRef`: valid during the call; never deleted here.
    void cubicSpline(const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate, ColorRgba *colorRef) const;
    /// BORROW: `cornersRef`: valid during the call; never deleted here.
    double biLinear(const double *cornersRef, double x, double y) const;
    /// BORROW: `cornersRef`: valid during the call; never deleted here.
    double normDist(const double *cornersRef, double x, double y) const;
    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call; never deleted here.
    void interp(const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate,
        ColorRgba *colorRef, int *indexRef) const;
    /// BORROW: `imageRef`, `colorRef`, `indexRef`: valid during the call; never deleted here.
    void imageColorAt(const ControlledRGBAImageHDRUncompressed *imageRef, double xCoordinate, double yCoordinate,
        ColorRgba *colorRef, int *indexRef) const;
    double pythagoreanSq(double a, double b) const;

  public:
    /// BORROW: `imageRef`, `colorRef`: valid during the call; never deleted here.
    void imageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, ColorRgba *colorRef,
        double smallTolerance) const;
    /// BORROW: `intersectionPointRef`, `textureTransformationInverseRef`, `materialImageRef`: valid
    /// during the call; never deleted here.
    int materialMap(
        const Vector3Dd *intersectionPointRef, const Matrix4x4d *textureTransformationInverseRef,
        const ControlledRGBAImageHDRUncompressed *materialImageRef, int numberOfMaterials,
        double smallTolerance) const;
    /// BORROW: `bumpImageRef`, `normalRef`: valid during the call; never deleted here.
    void bumpMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *bumpImageRef,
        double bumpAmount, Vector3Dd *normalRef, double smallTolerance) const;
};

#endif
