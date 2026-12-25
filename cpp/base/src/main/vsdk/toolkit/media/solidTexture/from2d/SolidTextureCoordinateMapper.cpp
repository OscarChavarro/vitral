#include <cmath>

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureProjectionMethods.h"
#include "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h"
bool
SolidTextureCoordinateMapper::cylindricalImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double theta;

    if ((imageRef->getOnceFlag()) && ((y < 0.0) || (y > 1.0))) {
        return false;
    }
    *vRef = std::fmod(y * imageRef->getYSize(), imageRef->getYSize());

    len = java::Math::sqrt(x * x + y * y + z * z);
    if (len == 0.0) {
        return false;
    }
    x /= len;
    z /= len;

    len = java::Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        return false;
    }
    if (z == 0.0) {
        if (x > 0) {
            theta = 0.0;
        } else {
            theta = java::Math::PI;
        }
    } else {
        theta = java::Math::acos(x / len);
        if (z < 0.0) {
            theta = 2.0 * java::Math::PI - theta;
        }
    }
    theta /= 2.0 * java::Math::PI;

    *uRef = (theta * imageRef->getXSize());
    return true;
}

bool
SolidTextureCoordinateMapper::torusImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double phi;
    double theta;
    const double r0 = imageRef->getImageGradient().x();

    len = java::Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        return false;
    }
    if (z == 0.0) {
        if (x > 0) {
            theta = 0.0;
        } else {
            theta = java::Math::PI;
        }
    } else {
        theta = java::Math::acos(x / len);
        if (z < 0.0) {
            theta = 2.0 * java::Math::PI - theta;
        }
    }

    theta = 0.0 - theta;

    x = len - r0;
    len = java::Math::sqrt(x * x + y * y);
    phi = len == 0.0 ? 0.0 : java::Math::acos(-x / len);
    if (y > 0.0) {
        phi = 2.0 * java::Math::PI - phi;
    }

    theta /= 2.0 * java::Math::PI;
    phi /= 2.0 * java::Math::PI;
    *uRef = (-theta * imageRef->getXSize());
    *vRef = (phi * imageRef->getYSize());
    return true;
}

bool
SolidTextureCoordinateMapper::sphericalImageMap(
    double x, double y, double z, const RGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double phi;
    double theta;

    len = java::Math::sqrt(x * x + y * y + z * z);
    if (len == 0.0) {
        return false;
    }
    x /= len;
    y /= len;
    z /= len;

    phi = 0.5 + java::Math::asin(y) / java::Math::PI;

    len = java::Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        theta = 0;
    } else {
        if (z == 0.0) {
            if (x > 0) {
                theta = 0.0;
            } else {
                theta = java::Math::PI;
            }
        } else {
            theta = java::Math::acos(x / len);
            if (z < 0.0) {
                theta = 2.0 * java::Math::PI - theta;
            }
        }
        theta /= 2.0 * java::Math::PI;
    }
    *uRef = (theta * imageRef->getXSize());
    *vRef = (phi * imageRef->getYSize());
    return true;
}

bool
SolidTextureCoordinateMapper::planarImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    if (imageRef->getImageGradient().x() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((x < 0.0) || (x > 1.0))) {
            return false;
        }
        if (imageRef->getImageGradient().x() > 0) {
            *uRef = std::fmod(x * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = std::fmod(x * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    if (imageRef->getImageGradient().y() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((y < 0.0) || (y > 1.0))) {
            return false;
        }
        if (imageRef->getImageGradient().y() > 0) {
            *uRef = std::fmod(y * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = std::fmod(y * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    if (imageRef->getImageGradient().z() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((z < 0.0) || (z > 1.0))) {
            return false;
        }
        if (imageRef->getImageGradient().z() > 0) {
            *uRef = std::fmod(z * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = std::fmod(z * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    return true;
}

bool
SolidTextureCoordinateMapper::map(double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef,
    double *xCoordinateRef, double *yCoordinateRef, double smallTolerance) const
{
    switch (imageRef->getMapType()) {
    case ImageToSolidTextureProjectionMethods::PLANAR_MAP:
        if (!planarImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return true;
        }
        break;
    case ImageToSolidTextureProjectionMethods::SPHERICAL_MAP:
        if (!sphericalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return true;
        }
        break;
    case ImageToSolidTextureProjectionMethods::CYLINDRICAL_MAP:
        if (!cylindricalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return true;
        }
        break;
    case ImageToSolidTextureProjectionMethods::TORUS_MAP:
        if (!torusImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return true;
        }
        break;
    default:
        if (!planarImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return true;
        }
        break;
    }

    *yCoordinateRef += smallTolerance;
    *xCoordinateRef += smallTolerance;
    *yCoordinateRef = (double)imageRef->getYSize() - *yCoordinateRef;

    if (*xCoordinateRef < 0.0) {
        *xCoordinateRef += (double)imageRef->getXSize();
    } else if (*xCoordinateRef >= (double)imageRef->getXSize()) {
        *xCoordinateRef -= (double)imageRef->getXSize();
    }

    if (*yCoordinateRef < 0.0) {
        *yCoordinateRef += (double)imageRef->getYSize();
    } else if (*yCoordinateRef >= (double)imageRef->getYSize()) {
        *yCoordinateRef -= (double)imageRef->getYSize();
    }

    if ((*xCoordinateRef >= (double)imageRef->getXSize()) ||
        (*yCoordinateRef >= (double)imageRef->getYSize()) || (*xCoordinateRef < 0.0) ||
        (*yCoordinateRef < 0.0)) {
        Logger::reportMessage("MapTextureFixture", Logger::FATAL_ERROR, "", "\nPicture index out of range\n");
    }

    return false;
}
