#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/Math.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureProjectionMethods.h"
#include "vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.h"
BOOLEAN
SolidTextureCoordinateMapper::cylindricalImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double theta;

    if ((imageRef->getOnceFlag()) && ((y < 0.0) || (y > 1.0))) {
        return FALSE;
    }
    *vRef = fmod(y * imageRef->getYSize(), imageRef->getYSize());

    len = Math::sqrt(x * x + y * y + z * z);
    if (len == 0.0) {
        return FALSE;
    }
    x /= len;
    z /= len;

    len = Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        return FALSE;
    }
    if (z == 0.0) {
        if (x > 0) {
            theta = 0.0;
        } else {
            theta = Math::PI;
        }
    } else {
        theta = Math::acos(x / len);
        if (z < 0.0) {
            theta = 2.0 * Math::PI - theta;
        }
    }
    theta /= 2.0 * Math::PI;

    *uRef = (theta * imageRef->getXSize());
    return TRUE;
}

BOOLEAN
SolidTextureCoordinateMapper::torusImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double phi;
    double theta;
    const double r0 = imageRef->getImageGradient().x();

    len = Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        return FALSE;
    }
    if (z == 0.0) {
        if (x > 0) {
            theta = 0.0;
        } else {
            theta = Math::PI;
        }
    } else {
        theta = Math::acos(x / len);
        if (z < 0.0) {
            theta = 2.0 * Math::PI - theta;
        }
    }

    theta = 0.0 - theta;

    x = len - r0;
    len = Math::sqrt(x * x + y * y);
    phi = len == 0.0 ? 0.0 : Math::acos(-x / len);
    if (y > 0.0) {
        phi = 2.0 * Math::PI - phi;
    }

    theta /= 2.0 * Math::PI;
    phi /= 2.0 * Math::PI;
    *uRef = (-theta * imageRef->getXSize());
    *vRef = (phi * imageRef->getYSize());
    return TRUE;
}

BOOLEAN
SolidTextureCoordinateMapper::sphericalImageMap(
    double x, double y, double z, const RGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    double len;
    double phi;
    double theta;

    len = Math::sqrt(x * x + y * y + z * z);
    if (len == 0.0) {
        return FALSE;
    }
    x /= len;
    y /= len;
    z /= len;

    phi = 0.5 + Math::asin(y) / Math::PI;

    len = Math::sqrt(x * x + z * z);
    if (len == 0.0) {
        theta = 0;
    } else {
        if (z == 0.0) {
            if (x > 0) {
                theta = 0.0;
            } else {
                theta = Math::PI;
            }
        } else {
            theta = Math::acos(x / len);
            if (z < 0.0) {
                theta = 2.0 * Math::PI - theta;
            }
        }
        theta /= 2.0 * Math::PI;
    }
    *uRef = (theta * imageRef->getXSize());
    *vRef = (phi * imageRef->getYSize());
    return TRUE;
}

BOOLEAN
SolidTextureCoordinateMapper::planarImageMap(
    double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const
{
    if (imageRef->getImageGradient().x() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((x < 0.0) || (x > 1.0))) {
            return FALSE;
        }
        if (imageRef->getImageGradient().x() > 0) {
            *uRef = fmod(x * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = fmod(x * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    if (imageRef->getImageGradient().y() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((y < 0.0) || (y > 1.0))) {
            return FALSE;
        }
        if (imageRef->getImageGradient().y() > 0) {
            *uRef = fmod(y * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = fmod(y * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    if (imageRef->getImageGradient().z() != 0.0) {
        if ((imageRef->getOnceFlag()) && ((z < 0.0) || (z > 1.0))) {
            return FALSE;
        }
        if (imageRef->getImageGradient().z() > 0) {
            *uRef = fmod(z * imageRef->getXSize(), imageRef->getXSize());
        } else {
            *vRef = fmod(z * imageRef->getYSize(), imageRef->getYSize());
        }
    }
    return TRUE;
}

BOOLEAN
SolidTextureCoordinateMapper::map(double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef,
    double *xCoordinateRef, double *yCoordinateRef, double smallTolerance) const
{
    switch (imageRef->getMapType()) {
    case PLANAR_MAP:
        if (!planarImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return TRUE;
        }
        break;
    case SPHERICAL_MAP:
        if (!sphericalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return TRUE;
        }
        break;
    case CYLINDRICAL_MAP:
        if (!cylindricalImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return TRUE;
        }
        break;
    case TORUS_MAP:
        if (!torusImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return TRUE;
        }
        break;
    default:
        if (!planarImageMap(x, y, z, imageRef, xCoordinateRef, yCoordinateRef)) {
            return TRUE;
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

    return FALSE;
}
