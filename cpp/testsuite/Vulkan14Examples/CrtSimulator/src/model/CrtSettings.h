#ifndef __CRT_SETTINGS__
#define __CRT_SETTINGS__

#include "model/DisplayModel.h"

/**
User adjustable parameters of the simulated display. Times are simulated
seconds unless stated; lengths on the face are in half screen heights (the
calligraphic y range, -1..1, is two units).
*/
class CrtSettings {
  public:
    CrtSettings();

    DisplayModel::Value displayModel;
    int phosphorIndex;

    /** Key 1: simulated time runs `slowMotionFactor` times the real one */
    bool slowMotion;
    double slowMotionFactor;

    bool showHiddenLines;
    /** Threads of Appel's algorithm: 0 one per processor, 1 serial */
    int appelThreads;

    // Beam deflection and timing (display processor)
    double refreshWriteSpeed;
    double storageWriteSpeed;
    double moveSpeed;
    double settleTime;
    double dwellAfterMove;
    double cornerDwell;
    /** A pass never starts more often than this (refresh clock) */
    double maxRefreshRate;
    double hiddenLineDashLength;

    // Beam and optics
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
    float ghostColor[3];
    double storeLevel;

    double getTimeScale() const;
    double getWriteSpeed() const;
};

#endif
