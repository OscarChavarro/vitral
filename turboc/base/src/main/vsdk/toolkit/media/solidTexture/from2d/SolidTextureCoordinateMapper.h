#ifndef __SLD_TXTR_CRDNT_MPPR__
#define __SLD_TXTR_CRDNT_MPPR__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.h"
class SolidTextureCoordinateMapper {
  private:
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    BOOLEAN cylindricalImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    BOOLEAN torusImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    BOOLEAN sphericalImageMap(
        double x, double y, double z, const RGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;
    /// BORROW: `imageRef`, `uRef`, `vRef`: valid during the call; never deleted here.
    BOOLEAN planarImageMap(
        double x, double y, double z, const ControlledRGBAImageHDRUncompressed *imageRef, double *uRef, double *vRef) const;

  public:
    /// BORROW: `imageRef`, `xCoordinateRef`, `yCoordinateRef`: valid during the call; never deleted
    /// here.
    BOOLEAN map(
        double x, double y, double z,
        const ControlledRGBAImageHDRUncompressed *imageRef,
        double *xCoordinateRef, double *yCoordinateRef, double smallTolerance) const;
};

#endif
