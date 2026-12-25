#include "model/CrtSettings.h"

CrtSettings::CrtSettings()
    : displayModel(DisplayModel::REFRESH), phosphorIndex(0), slowMotion(false),
      slowMotionFactor(1.0 / 1000.0), showHiddenLines(false), appelThreads(0),
      refreshWriteSpeed(3000.0), storageWriteSpeed(18.0), moveSpeed(20000.0),
      settleTime(4.0e-6), dwellAfterMove(3.0e-6), cornerDwell(1.0e-6),
      maxRefreshRate(60.0), hiddenLineDashLength(0.025),
      beamSigmaPixelsAt768(1.05), exposure(1.6), slowMotionExposureBoost(2.5),
      slowMotionSpotGain(30.0),
      halation(0.35), curvature(0.06), faceGlow(0.0012), eyeTime(0.025),
      burnHistoryTime(2.0), burnDose(1.3), burnEfficiencyLoss(0.45),
      storeLevel(0.9)
{
    ghostColor[0] = 0.050f;
    ghostColor[1] = 0.040f;
    ghostColor[2] = 0.028f;
}

double
CrtSettings::getTimeScale() const
{
    return slowMotion ? slowMotionFactor : 1.0;
}

double
CrtSettings::getWriteSpeed() const
{
    return displayModel == DisplayModel::STORAGE ? storageWriteSpeed
                                                 : refreshWriteSpeed;
}
