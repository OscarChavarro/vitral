#ifndef __CRT_SETTINGS__
#define __CRT_SETTINGS__

#include "vsdk/toolkit/media/crt/BeamOrder.h"
#include "vsdk/toolkit/media/crt/DisplayModel.h"

/**
User adjustable parameters of the simulated display. Times are simulated
seconds unless stated; lengths on the face are in half face heights (the
calligraphic y range, -1..1, is two units), and speeds in half face heights
per second.
*/
class CrtSettings {
  private:
    /** Refresh vector CRT or direct view storage tube */
    DisplayModel::Value displayModel;
    /** Preset of `PhosphorModel` */
    int phosphorIndex;
    /** Simulated time runs `slowMotionFactor` times the real one */
    bool slowMotion;
    double slowMotionFactor;
    /** Order of the strokes of a pass */
    BeamOrder::Value beamOrder;
    /** Seed of `BeamOrder::TWINKLE`: the same seed gives the same order */
    int twinkleSeed;
    /** Speed of a refreshed stroke, without the spot rate limit */
    double refreshWriteSpeed;
    double storageWriteSpeed;
    /** The display draws spots at `spotRate`: the speed of a refreshed
    stroke follows from it, not from `refreshWriteSpeed` */
    bool spotRateLimited;
    /** Spots per second */
    double spotRate;
    /** Between neighbor spots: 1/1024 of the face height */
    double spotSpacing;
    /** Speed of the blanked jumps */
    double moveSpeed;
    double settleTime;
    double dwellAfterMove;
    double cornerDwell;
    /** A pass never starts more often than this (refresh clock), hertz */
    double maxRefreshRate;
    /** The same for the moving part (`CrtDisplay::submitMovingPart`) */
    double movingPartRate;
    /** Square tube face in the center of the window, the rest black; or a face
    that fills the window */
    bool squareFace;
    /** No tube optics: flat face without halation, vignette, glow of the face,
    rounded corners nor flash. The phosphor and the beam stay. */
    bool plain;
    /** Size of the beam spot, for a face of 768 pixels of height */
    double beamSigmaPixelsAt768;
    double exposure;
    /** Slow motion: gain of the afterglow (older lines) */
    double slowMotionExposureBoost;
    /** Slow motion: fast component gain is this times the time scale */
    double slowMotionSpotGain;
    double halation;
    double curvature;
    double faceGlow;
    /** Persistence of vision (low pass of the fast emission), real seconds */
    double eyeTime;
    /** Averaging time of the burn-in dose, real seconds */
    double burnHistoryTime;
    double burnDose;
    double burnEfficiencyLoss;
    double storeLevel;
    float ghostColor[3];

  public:
    CrtSettings();

    DisplayModel::Value getDisplayModel() const { return displayModel; }
    void setDisplayModel(DisplayModel::Value value) { displayModel = value; }
    int getPhosphorIndex() const { return phosphorIndex; }
    void setPhosphorIndex(int value) { phosphorIndex = value; }
    bool isSlowMotion() const { return slowMotion; }
    void setSlowMotion(bool value) { slowMotion = value; }
    double getSlowMotionFactor() const { return slowMotionFactor; }
    void setSlowMotionFactor(double value) { slowMotionFactor = value; }
    BeamOrder::Value getBeamOrder() const { return beamOrder; }
    void setBeamOrder(BeamOrder::Value value) { beamOrder = value; }
    int getTwinkleSeed() const { return twinkleSeed; }
    void setTwinkleSeed(int value) { twinkleSeed = value; }
    double getRefreshWriteSpeed() const { return refreshWriteSpeed; }
    void setRefreshWriteSpeed(double value) { refreshWriteSpeed = value; }
    double getStorageWriteSpeed() const { return storageWriteSpeed; }
    void setStorageWriteSpeed(double value) { storageWriteSpeed = value; }
    bool isSpotRateLimited() const { return spotRateLimited; }
    void setSpotRateLimited(bool value) { spotRateLimited = value; }
    double getSpotRate() const { return spotRate; }
    void setSpotRate(double value) { spotRate = value; }
    double getSpotSpacing() const { return spotSpacing; }
    void setSpotSpacing(double value) { spotSpacing = value; }
    double getMoveSpeed() const { return moveSpeed; }
    void setMoveSpeed(double value) { moveSpeed = value; }
    double getSettleTime() const { return settleTime; }
    void setSettleTime(double value) { settleTime = value; }
    double getDwellAfterMove() const { return dwellAfterMove; }
    void setDwellAfterMove(double value) { dwellAfterMove = value; }
    double getCornerDwell() const { return cornerDwell; }
    void setCornerDwell(double value) { cornerDwell = value; }
    double getMaxRefreshRate() const { return maxRefreshRate; }
    void setMaxRefreshRate(double value) { maxRefreshRate = value; }
    double getMovingPartRate() const { return movingPartRate; }
    void setMovingPartRate(double value) { movingPartRate = value; }
    bool isSquareFace() const { return squareFace; }
    void setSquareFace(bool value) { squareFace = value; }
    bool isPlain() const { return plain; }
    void setPlain(bool value) { plain = value; }
    double getBeamSigmaPixelsAt768() const { return beamSigmaPixelsAt768; }
    void setBeamSigmaPixelsAt768(double value) { beamSigmaPixelsAt768 = value; }
    double getExposure() const { return exposure; }
    void setExposure(double value) { exposure = value; }
    double getSlowMotionExposureBoost() const { return slowMotionExposureBoost; }
    void setSlowMotionExposureBoost(double value) { slowMotionExposureBoost = value; }
    double getSlowMotionSpotGain() const { return slowMotionSpotGain; }
    void setSlowMotionSpotGain(double value) { slowMotionSpotGain = value; }
    double getHalation() const { return halation; }
    void setHalation(double value) { halation = value; }
    double getCurvature() const { return curvature; }
    void setCurvature(double value) { curvature = value; }
    double getFaceGlow() const { return faceGlow; }
    void setFaceGlow(double value) { faceGlow = value; }
    double getEyeTime() const { return eyeTime; }
    void setEyeTime(double value) { eyeTime = value; }
    double getBurnHistoryTime() const { return burnHistoryTime; }
    void setBurnHistoryTime(double value) { burnHistoryTime = value; }
    double getBurnDose() const { return burnDose; }
    void setBurnDose(double value) { burnDose = value; }
    double getBurnEfficiencyLoss() const { return burnEfficiencyLoss; }
    void setBurnEfficiencyLoss(double value) { burnEfficiencyLoss = value; }
    double getStoreLevel() const { return storeLevel; }
    void setStoreLevel(double value) { storeLevel = value; }

    /** Linear color of the burnt phosphor, channel 0 to 2 */
    float getGhostColor(int channel) const { return ghostColor[channel]; }
    void setGhostColor(float red, float green, float blue);

    double getTimeScale() const;
    /** Speed of a refreshed stroke: the spot rate limit, when it is on */
    double getRefreshTraceSpeed() const;
    double getWriteSpeed(DisplayModel::Value model) const;
};

#endif
