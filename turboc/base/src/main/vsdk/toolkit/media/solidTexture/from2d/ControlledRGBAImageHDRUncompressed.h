#ifndef __CNTRL_RGBA_IMG_HDR_UNCMP__
#define __CNTRL_RGBA_IMG_HDR_UNCMP__

#include <stddef.h>
#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/media/image/IndexedColorImageHDRUncompressed.h"
#include "vsdk/toolkit/media/image/RGBAImageHDRUncompressed.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureInterpolationTypes.h"
#include "vsdk/toolkit/media/solidTexture/from2d/ImageToSolidTextureProjectionMethods.h"
class ControlledRGBAImageHDRUncompressed : public RGBAImageHDRUncompressed {
  private:
    ImageToSolidTextureProjectionMethods mapType;
    ImageToSolidTextureInterpolationTypes interpolationType;
    BOOLEAN onceFlag;
    BOOLEAN useColorFlag;
    Vector3Dd imageGradient;
    /// OWN: deleted in `setIndexedData` and in the destructor.
    IndexedColorImageHDRUncompressed *indexedData;

  public:
    ControlledRGBAImageHDRUncompressed();
    ~ControlledRGBAImageHDRUncompressed();
    int getMapType() const;
    void setMapType(ImageToSolidTextureProjectionMethods v);
    void setMapType(int v);
    int getInterpolationType() const;
    void setInterpolationType(ImageToSolidTextureInterpolationTypes v);
    void setInterpolationType(int v);
    BOOLEAN getOnceFlag() const;
    void setOnceFlag(BOOLEAN v);
    BOOLEAN getUseColorFlag() const;
    void setUseColorFlag(BOOLEAN v);
    const Vector3Dd& getImageGradient() const;
    void setImageGradient(const Vector3Dd& v);
    /// BORROW (return): image owned by this one, or null; valid until `setIndexedData` or its end;
    /// never deleted by the caller.
    IndexedColorImageHDRUncompressed* getIndexedData() const;
    /// OWN: `v`: ownership passes to this image, which deletes the previous one; deleted in the
    /// destructor.
    void setIndexedData(IndexedColorImageHDRUncompressed* v);
private:
    // Not copyable: declared and not defined
    ControlledRGBAImageHDRUncompressed(const ControlledRGBAImageHDRUncompressed&);
    ControlledRGBAImageHDRUncompressed& operator=(const ControlledRGBAImageHDRUncompressed&);
};

#endif
