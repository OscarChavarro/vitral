#include <stddef.h>
#include <math.h>

#include "vsdk/toolkit/environment/background/CubemapBackground.h"
#include "vsdk/toolkit/environment/geometry/element/Ray.h"
#include "vsdk/toolkit/environment/geometry/element/RayHit.h"
#include "vsdk/toolkit/environment/geometry/volume/Box.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"

CubemapBackground::CubemapBackground(Camera* cameraRef,
                                     RGBAImageUncompressed* frontRef,
                                     RGBAImageUncompressed* rightRef,
                                     RGBAImageUncompressed* backRef,
                                     RGBAImageUncompressed* leftRef,
                                     RGBAImageUncompressed* downRef,
                                     RGBAImageUncompressed* upRef)
    : cameraRef(cameraRef)
{
    imagesRef[0] = frontRef;
    imagesRef[1] = rightRef;
    imagesRef[2] = backRef;
    imagesRef[3] = leftRef;
    imagesRef[4] = downRef;
    imagesRef[5] = upRef;
    boundingCube = new Box(1, 1, 1);
}

CubemapBackground::~CubemapBackground()
{
    delete boundingCube;
}

ColorRgb CubemapBackground::colorInDireccion(const Vector3Dd& direction)
{
    double u;
    double v;
    /// BORROW: element of `imagesRef`; valid in this function; never deleted here.
    RGBAImageUncompressed* imgRef;

    Vector3Dd d = direction.normalized();
    Ray r(Vector3Dd(0, 0, 0), d);
    RayHit hit;
    if ( !boundingCube->doIntersectionFirstHit(r, &hit) ) {
        return ColorRgb();
    }
    int plane = classifyPlane(hit.getNormal());

    u = 1 - hit.getU();
    v = 1 - hit.getV();
    switch ( plane ) {
      case 1: // Top
        imgRef = imagesRef[5];
        u = 1 - hit.getV();
        v = hit.getU();
        break;
      case 2: // Down
        imgRef = imagesRef[4];
        u = hit.getV();
        v = 1 - hit.getU();
        break;
      case 3: // Front
        imgRef = imagesRef[0];
        break;
      case 4: // Back
        imgRef = imagesRef[2];
        break;
      case 5: // Right
        imgRef = imagesRef[1];
        break;
      default: // Left
        imgRef = imagesRef[3];
        break;
    }

    if ( imgRef == NULL ) {
        return ColorRgb();
    }
    /// OWN: deleted in this function.
    ColorRgb* sample = imgRef->getColorRgbBiLinear(u, v);
    ColorRgb color(*sample);
    delete sample;
    return color;
}

int CubemapBackground::classifyPlane(const Vector3Dd& normal) const
{
    double ax = fabs(normal.x());
    double ay = fabs(normal.y());
    double az = fabs(normal.z());

    if ( az >= ax && az >= ay ) {
        return normal.z() >= 0 ? 1 : 2;
    }
    if ( ay >= ax ) {
        return normal.y() >= 0 ? 3 : 4;
    }
    return normal.x() >= 0 ? 5 : 6;
}

RGBAImageUncompressed* const* CubemapBackground::getImages() const
{
    return imagesRef;
}

Camera* CubemapBackground::getCamera() const
{
    return cameraRef;
}

void CubemapBackground::setCamera(Camera* cameraRef)
{
    this->cameraRef = cameraRef;
}

const Class CubemapBackground::CLASS = { "CubemapBackground", &Background::CLASS };

const Class *
CubemapBackground::getClass() const
{
    return &CLASS;
}
