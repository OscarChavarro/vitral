#ifndef __SOLID_TEXTURE_COORDINATE_MAPPER__
#define __SOLID_TEXTURE_COORDINATE_MAPPER__

#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"
class SolidTextureCoordinateMapper {
  private:
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    bool cylindricalImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    bool torusImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    bool sphericalImageMap(
        double x, double y, double z, const RGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    bool planarImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;

  public:
    /// BORROW: `imageRef`, `xCoordinateRef`, `yCoordinateRef`: valid during the call; never deleted
    /// here.
    bool map(
        double x, double y, double z,
        const ControlledRGBAImageHDRUncompressed *imageRef,
        double *xCoordinateRef, double *yCoordinateRef, double smallTolerance) const;
};

#endif
