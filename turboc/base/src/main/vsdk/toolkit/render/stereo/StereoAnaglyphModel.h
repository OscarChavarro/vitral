#ifndef __STEREO_ANAGLYPH_MODEL__
#define __STEREO_ANAGLYPH_MODEL__

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"

/**
Parameters of the anaglyph stereo strategy: the image of each eye is
combined with a color (red for the left eye and blue for the right eye by
default), either by blending with a constant color (exact colors, the
blending factor is one minus the color) or by masking color channels
(approximated colors: a channel is written if its value is above
`COLOR_MASK_THRESHOLD`).

C++ counterpart of Java's `vsdk.toolkit.render.stereo.StereoAnaglyphModel`.
C++ port note: Java's returned `boolean[]` mask is an output array of 3.
*/
class StereoAnaglyphModel {
public:
    static const double COLOR_MASK_THRESHOLD;
    static const ColorRgb DEFAULT_LEFT_COLOR;
    static const ColorRgb DEFAULT_RIGHT_COLOR;

    /**
    Color blending method, left eye red and right eye blue.
    */
    StereoAnaglyphModel();

    /**
    @param blendColorMethod TRUE for the color blending method, FALSE for
    the color masking method
    @param leftColor color combined with the left eye image
    @param rightColor color combined with the right eye image
    */
    void setBlendingMethod(BOOLEAN blendColorMethod, const ColorRgb& leftColor,
                           const ColorRgb& rightColor);

    BOOLEAN isColorBlendMethod() const;

    ColorRgb getLeftColor() const;

    ColorRgb getRightColor() const;

    /**
    @param leftEye TRUE for the left eye
    @return the color combined with the image of the eye
    */
    ColorRgb getEyeColor(BOOLEAN leftEye) const;

    /**
    @param leftEye TRUE for the left eye
    @return the constant blending color for the eye: one minus its color
    */
    ColorRgb calculateBlendColor(BOOLEAN leftEye) const;

    /**
    @param leftEye TRUE for the left eye
    @param outMaskRef receives the red, green and blue write flags of the color
    mask for the eye
    */
    /// BORROW: `outMaskRef`: valid during the call; never deleted here.
    void calculateColorMask(BOOLEAN leftEye, BOOLEAN outMaskRef[3]) const;

private:
    BOOLEAN colorBlendMethod;
    ColorRgb leftColor;
    ColorRgb rightColor;
};

#endif
