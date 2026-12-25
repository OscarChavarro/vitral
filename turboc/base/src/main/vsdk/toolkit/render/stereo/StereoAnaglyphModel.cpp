#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/stereo/StereoAnaglyphModel.h"

const double StereoAnaglyphModel::COLOR_MASK_THRESHOLD = 0.5;
const ColorRgb StereoAnaglyphModel::DEFAULT_LEFT_COLOR(1, 0, 0);
const ColorRgb StereoAnaglyphModel::DEFAULT_RIGHT_COLOR(0, 0, 1);

StereoAnaglyphModel::StereoAnaglyphModel() :
    colorBlendMethod(TRUE),
    leftColor(DEFAULT_LEFT_COLOR),
    rightColor(DEFAULT_RIGHT_COLOR)
{
}

void StereoAnaglyphModel::setBlendingMethod(BOOLEAN blendColorMethod,
                                            const ColorRgb& leftColor,
                                            const ColorRgb& rightColor)
{
    this->colorBlendMethod = blendColorMethod;
    this->leftColor = leftColor;
    this->rightColor = rightColor;
}

BOOLEAN StereoAnaglyphModel::isColorBlendMethod() const
{
    return colorBlendMethod;
}

ColorRgb StereoAnaglyphModel::getLeftColor() const
{
    return leftColor;
}

ColorRgb StereoAnaglyphModel::getRightColor() const
{
    return rightColor;
}

ColorRgb StereoAnaglyphModel::getEyeColor(BOOLEAN leftEye) const
{
    return leftEye ? leftColor : rightColor;
}

ColorRgb StereoAnaglyphModel::calculateBlendColor(BOOLEAN leftEye) const
{
    ColorRgb c = getEyeColor(leftEye);
    return ColorRgb(1 - c.r(), 1 - c.g(), 1 - c.b());
}

void StereoAnaglyphModel::calculateColorMask(BOOLEAN leftEye,
                                             BOOLEAN outMaskRef[3]) const
{
    ColorRgb c = getEyeColor(leftEye);
    outMaskRef[0] = c.r() > COLOR_MASK_THRESHOLD;
    outMaskRef[1] = c.g() > COLOR_MASK_THRESHOLD;
    outMaskRef[2] = c.b() > COLOR_MASK_THRESHOLD;
}
