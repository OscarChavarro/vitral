#include <stddef.h>
#include <math.h>
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Df.h"
#include "vsdk/toolkit/media/image/RGBAPixel.h"

#include "vsdk/toolkit/environment/background/CubeMapBackground.h"
#include "vsdk/toolkit/environment/background/SphereMapBackground.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

SphereMapBackground::SphereMapBackground(Camera* cameraRef, RGBAImageUncompressed* imageRef)
    : imageRef(imageRef), cameraRef(cameraRef), boundingSphere(new Sphere(1))
{
}

SphereMapBackground::~SphereMapBackground()
{
    delete boundingSphere;
}

ColorRgb SphereMapBackground::colorInDireccion(const Vector3Dd& d)
{
    Ray ray(Vector3Dd(0, 0, 0), d.normalized());
    RayHit hit;
    if ( imageRef == NULL || !boundingSphere->doIntersectionFirstHit(ray, &hit) ) {
        return ColorRgb();
    }
    const int width = imageRef->getXSize();
    const int height = imageRef->getYSize();
    if ( width <= 0 || height <= 0 ) {
        return ColorRgb();
    }

    // The normal of the ball that reflects the point to the eye, which is towards -y,
    // is halfway between both: (x, z)/sqrt(2*(1 - y)), at sqrt((1 + y)/2) from the middle
    const Vector3Dd point = hit.getPoint();
    const double side = sqrt(point.x()*point.x() + point.z()*point.z());
    double radius = point.y() > 0 ? sqrt(0.5*(1 + point.y())) : side / sqrt(2*(1 - point.y()));
    // The interpolation does not reach the pixels out of the ball
    const double limit = 1 - (double)BORDER_DIAMETER / (width < height ? width : height);
    radius = radius > limit ? (limit > 0 ? limit : 0) : radius;
    // At the front, which is all the border of the ball, any place of it
    const double right = side > 0 ? radius*point.x() / side : 0;
    const double up = side > 0 ? radius*point.z() / side : (point.y() > 0 ? radius : 0);

    // Sampling gives the pixels themselves at their corners, not at their centers
    /// OWN: deleted in this function.
    ColorRgb* sample = imageRef->getColorRgbBiLinear(0.5*(1 + right) - 0.5/width, 0.5*(1 - up) - 0.5/height);
    ColorRgb color(*sample);
    delete sample;
    return color;
}

RGBAImageUncompressed* SphereMapBackground::createImage(const CubeMapBackground& surroundings, int size)
{
    /// OWN: returned to the caller.
    RGBAImageUncompressed* image = new RGBAImageUncompressed();
    image->initNoFill(size, size);
    const float half = static_cast<float>(size) / 2.0f;
    // As the programs of NVIDIA for the first cube maps do it: a quarter of a pixel, not half
    const float offset = 0.25f / half;
    // Rows from the bottom, where the direction goes down
    for ( int j = 0; j < size; j++ ) {
        const int row = size - 1 - j;
        for ( int i = 0; i < size; i++ ) {
            const float x = static_cast<float>(i) / half - 1.0f + offset;
            const float z = static_cast<float>(j) / half - 1.0f + offset;
            const float squaredY = 1.0f - x * x - z * z;
            if ( squaredY < 0.0f ) {
                image->putPixel(i, row, 0, 0, 0, static_cast<char>(255));
                continue;
            }
            const float y = sqrt(squaredY);
            const RGBAPixel pixel = surroundings.sampleInsideImage(
                Vector3Df(x * 2.0f * y, -(y * 2.0f * y - 1.0f), z * 2.0f * y));
            image->putPixel(i, row, &pixel);
        }
    }
    return image;
}

RGBAImageUncompressed* SphereMapBackground::getImage() const
{
    return imageRef;
}

void SphereMapBackground::setImage(RGBAImageUncompressed* imageRef)
{
    this->imageRef = imageRef;
}

Camera* SphereMapBackground::getCamera() const
{
    return cameraRef;
}

void SphereMapBackground::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

const Class SphereMapBackground::CLASS = { "SphereMapBackground", &Background::CLASS };

const Class* SphereMapBackground::getClass() const
{
    return &CLASS;
}
