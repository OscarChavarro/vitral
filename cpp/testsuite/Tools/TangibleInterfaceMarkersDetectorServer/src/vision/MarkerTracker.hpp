#ifndef __MARKER_TRACKER__
#define __MARKER_TRACKER__

#include <pthread.h>
#include "java/lang/String.h"
#include <opencv2/core.hpp>
#include <opencv2/videoio.hpp>
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "webservice/Protocol.hpp"
#include "model/MarkerEventBus.hpp"
#include "processing/MarkerPoser.hpp"

class MarkersModel;
class WindowSystemOptions;

struct MarkerTrackerConfig {
    int cameraIndex = 0;
    double markerSize = 0.04;
    java::String calibFile;
    double decisionMarginThreshold = 30.0;
    double viewAngleCosThreshold = 0.5;
    bool debugMode = false;
    java::String debugDir = "debug";
    bool previewMode = false;
};

class MarkerTracker {
public:
    MarkerTracker(const MarkerTrackerConfig& cfg, MarkersModel* model, MarkerEventBus* bus);
    ~MarkerTracker();

    bool start();
    void stop();

    /**
    Shows the camera with the detected markers in a window made with the
    window system options, until the user quits
    */
    void runPreviewLoop(const WindowSystemOptions& windowOptions);

private:
    static void* threadEntry(void* self);
    void loop();
    bool loadCalibration();
    void configureCapture(cv::VideoCapture& cap);
    double resolveTagSize(int markerId) const;
    Matrix4x4d buildAprilToModelRotation() const;

    MarkerTrackerConfig cfg;
    MarkersModel* model;
    MarkerPoser poser;
    MarkerEventBus* bus;
    double focalLengthX, focalLengthY, principalPointX, principalPointY;
    java::ArrayList<double> dist;
    bool calibrated;

    pthread_t thread;
    bool running;
};
#endif
