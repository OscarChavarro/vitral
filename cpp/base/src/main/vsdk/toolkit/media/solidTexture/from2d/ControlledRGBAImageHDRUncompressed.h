#ifndef __CONTROLLED_RGBA_IMAGE_HDR_UNCOMPRESSED__
#define __CONTROLLED_RGBA_IMAGE_HDR_UNCOMPRESSED__

#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/IndexedColorImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureInterpolationTypes.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureProjectionMethods.h"
class ControlledRGBAImageHDRUncompressed : public RGBAImageHDRUncompressed {
  private:
    ImageToSolidTextureProjectionMethods mapType = ImageToSolidTextureProjectionMethods::PLANAR_MAP;
    ImageToSolidTextureInterpolationTypes interpolationType = ImageToSolidTextureInterpolationTypes::NO_INTERPOLATION;
    bool onceFlag = false;
    bool useColorFlag = true;
    Vector3Dd imageGradient;
    /// OWN: deleted in the destructor and when `setIndexedData` replaces it.
    IndexedColorImageHDRUncompressed *indexedData = nullptr;

  public:
    ControlledRGBAImageHDRUncompressed() = default;
    ControlledRGBAImageHDRUncompressed(const ControlledRGBAImageHDRUncompressed&) = delete;
    ControlledRGBAImageHDRUncompressed& operator=(const ControlledRGBAImageHDRUncompressed&) = delete;
    ~ControlledRGBAImageHDRUncompressed() override;
    int getMapType() const;
    void setMapType(ImageToSolidTextureProjectionMethods v);
    void setMapType(int v);
    int getInterpolationType() const;
    void setInterpolationType(ImageToSolidTextureInterpolationTypes v);
    void setInterpolationType(int v);
    bool getOnceFlag() const;
    void setOnceFlag(bool v);
    bool getUseColorFlag() const;
    void setUseColorFlag(bool v);
    const Vector3Dd& getImageGradient() const;
    void setImageGradient(const Vector3Dd& v);
    /// BORROW (return): image owned by this one, or null; valid until `setIndexedData` or its end;
    /// never deleted by the caller.
    IndexedColorImageHDRUncompressed* getIndexedData() const;
    /// OWN: `v`: ownership passes to this image; deleted in the destructor; the previous one is not
    /// deleted.
    void setIndexedData(IndexedColorImageHDRUncompressed* v);
};

#endif
