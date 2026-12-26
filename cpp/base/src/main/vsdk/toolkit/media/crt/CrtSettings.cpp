#include "vsdk/toolkit/media/crt/CrtSettings.h"

CrtSettings::CrtSettings()
    : displayModel(DisplayModel::REFRESH),
      phosphorIndex(0),
      slowMotion(false),
      slowMotionFactor(1.0 / 1000.0),
      beamOrder(BeamOrder::GREEDY),
      twinkleSeed(1),
      refreshWriteSpeed(3000.0),
      storageWriteSpeed(18.0),
      spotRateLimited(false),
      spotRate(100000.0),
      spotSpacing(2.0 / 1024.0),
      moveSpeed(20000.0),
      settleTime(4.0e-6),
      dwellAfterMove(3.0e-6),
      cornerDwell(1.0e-6),
      maxRefreshRate(60.0),
      movingPartRate(100.0),
      squareFace(false),
      plain(false),
      beamSigmaPixelsAt768(1.05),
      exposure(1.6),
      slowMotionExposureBoost(2.5),
      slowMotionSpotGain(30.0),
      halation(0.35),
      curvature(0.06),
      faceGlow(0.0012),
      eyeTime(0.025),
      burnHistoryTime(2.0),
      burnDose(1.3),
      burnEfficiencyLoss(0.45),
      storeLevel(0.9)
{
    setGhostColor(0.050f, 0.040f, 0.028f);
}

void
CrtSettings::setGhostColor(float red, float green, float blue)
{
    ghostColor[0] = red;
    ghostColor[1] = green;
    ghostColor[2] = blue;
}

double
CrtSettings::getTimeScale() const
{
    return slowMotion ? slowMotionFactor : 1.0;
}

double
CrtSettings::getRefreshTraceSpeed() const
{
    return spotRateLimited ? spotRate * spotSpacing : refreshWriteSpeed;
}

double
CrtSettings::getWriteSpeed(DisplayModel::Value model) const
{
    return model == DisplayModel::STORAGE ? storageWriteSpeed : getRefreshTraceSpeed();
}
