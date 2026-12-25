#include <math.h>
#include "vsdk/toolkit/environment/background/FixedBackground.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

FixedBackground::FixedBackground(Camera* cameraRef, RGBAImageUncompressed* imageRef)
    : imageRef(imageRef), cameraRef(cameraRef)
{
}

void FixedBackground::setImage(RGBAImageUncompressed* imageRef)
{
    this->imageRef = imageRef;
}

RGBAImageUncompressed* FixedBackground::getImage() const
{
    return imageRef;
}

// Image sampling is periodic, so the position is kept between the first and
// the last texel: one border does not bleed in to the opposite one.
static double toTexel(double position, int size)
{
    double last = ((double)(size - 1))/size;

    return position < 0.0 ? 0.0 : (position > last ? last : position);
}

ColorRgb FixedBackground::colorInDireccion(const Vector3Dd& d)
{
    Vector3Dd right = cameraRef->getRightWithScale();
    Vector3Dd up = cameraRef->getUpWithScale();
    double depth = d.dotProduct(cameraRef->getFront());

    if ( depth < VSDK::EPSILON*d.length() ) {
        return ColorRgb();
    }

    // Inverse of CameraRaySampler::generateRay, (u, v) in the range [-0.5, 0.5]
    double u = d.dotProduct(right) / (2*depth*right.dotProduct(right));
    double v = d.dotProduct(up) / (2*depth*up.dotProduct(up));

    if ( fabs(u) > 0.5 + VSDK::EPSILON || fabs(v) > 0.5 + VSDK::EPSILON ) {
        return ColorRgb();
    }
    /// OWN: deleted in this function.
    ColorRgb *sample = imageRef->getColorRgbBiLinear(
        toTexel(u + 0.5, imageRef->getXSize()),
        toTexel(0.5 - v - 1.0/cameraRef->getViewportYSize(), imageRef->getYSize()));
    ColorRgb color = *sample;

    delete sample;
    return color;
}

Camera* FixedBackground::getCamera() const
{
    return cameraRef;
}

const Class FixedBackground::CLASS = { "FixedBackground", &Background::CLASS };

const Class *
FixedBackground::getClass() const
{
    return &CLASS;
}
