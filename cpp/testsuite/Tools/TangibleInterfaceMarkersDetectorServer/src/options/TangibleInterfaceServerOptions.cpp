#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "options/TangibleInterfaceServerOptions.hpp"

const double TangibleInterfaceServerOptions::DEFAULT_MARKER_SIZE_MM = 35.0;
const double TangibleInterfaceServerOptions::DEFAULT_DECISION_MARGIN = 30.0;
const double TangibleInterfaceServerOptions::DEFAULT_VIEW_ANGLE_COSINE = 0.5;
const double TangibleInterfaceServerOptions::MILLIMETERS_PER_METER = 1000.0;
const char *const TangibleInterfaceServerOptions::DEFAULT_DEBUG_DIRECTORY = "debug";
const char *const TangibleInterfaceServerOptions::PREVIEW_WINDOW_TITLE =
    "tangibleInterfaceServer - Preview (press 'q' to quit)";

TangibleInterfaceServerOptions::TangibleInterfaceServerOptions():
    CommandLineOptionGroup("server", "Detector options"),
    listCameras("list-cameras", "List the available cameras and exit.", false, false),
    preview("preview", "Open a window that shows the camera with the detected markers and group gizmos.", false,
        false),
    debug("debug", "Enable the debug mode.", false, false),
    port("port", "PORT", "Port of the websocket service.", DEFAULT_PORT),
    camera("camera", "INDEX", "Index of the camera.", 0),
    markerSizeMm("marker-size-mm", "SIZE", "Side length of the AprilTag markers that do not belong to any "
        "group, in millimeters; the groups use their own physicalSideLength.", DEFAULT_MARKER_SIZE_MM),
    calibration("calibration", "Camera calibration file (OpenCV FileStorage, or plain fx fy cx cy k1 k2 p1 p2 k3).",
        nullptr),
    decisionMargin("decision-margin", "MARGIN", "Minimum AprilTag decision margin to accept a detection.",
        DEFAULT_DECISION_MARGIN),
    viewAngleCosine("view-angle-cosine", "COSINE", "Minimum cosine of the view angle to accept a detection.",
        DEFAULT_VIEW_ANGLE_COSINE),
    streamRateHz("stream-rate-hz", "RATE", "Rate of the websocket stream, in updates per second.",
        DEFAULT_STREAM_RATE_HZ),
    debugDirectory("debug-dir", "DIR", "Folder of the debug output.", DEFAULT_DEBUG_DIRECTORY),
    // Without -geometry the preview window takes the size of the camera images
    windowOptions(0, 0, PREVIEW_WINDOW_TITLE, false)
{
    port.setRange(1, 65535);
    camera.setMinimum(0);
    viewAngleCosine.setRange(-1.0, 1.0);
    streamRateHz.setMinimum(1);
    addOption(listCameras);
    addOption(preview);
    addOption(debug);
    addOption(port);
    addOption(camera);
    addOption(markerSizeMm);
    addOption(calibration);
    addOption(decisionMargin);
    addOption(viewAngleCosine);
    addOption(streamRateHz);
    addOption(debugDirectory);
}

void
TangibleInterfaceServerOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Detects the AprilTag markers of the tangible interface gizmos in the images of a camera, "
        "and streams the poses of their groups through a websocket service (ws://HOST:PORT/v1/values).");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
    parser.addGroup(windowOptions);
}

bool
TangibleInterfaceServerOptions::isListCamerasRequested() const {
    return listCameras.getValue();
}

bool
TangibleInterfaceServerOptions::isPreviewMode() const {
    return preview.getValue();
}

bool
TangibleInterfaceServerOptions::isDebugMode() const {
    return debug.getValue();
}

int
TangibleInterfaceServerOptions::getPort() const {
    return port.getValue();
}

int
TangibleInterfaceServerOptions::getCameraIndex() const {
    return camera.getValue();
}

double
TangibleInterfaceServerOptions::getMarkerSize() const {
    return markerSizeMm.getValue() / MILLIMETERS_PER_METER;
}

const java::String &
TangibleInterfaceServerOptions::getCalibFile() const {
    return calibration.getValue();
}

double
TangibleInterfaceServerOptions::getDecisionMarginThreshold() const {
    return decisionMargin.getValue();
}

double
TangibleInterfaceServerOptions::getViewAngleCosThreshold() const {
    return viewAngleCosine.getValue();
}

int
TangibleInterfaceServerOptions::getStreamHz() const {
    return streamRateHz.getValue();
}

const java::String &
TangibleInterfaceServerOptions::getDebugDir() const {
    return debugDirectory.getValue();
}

const WindowSystemOptions &
TangibleInterfaceServerOptions::getWindowOptions() const {
    return windowOptions;
}

bool
TangibleInterfaceServerOptions::hasWindowOptionsWithoutPreview() const {
    return !preview.getValue() && (windowOptions.isDisplayGiven() || windowOptions.isGeometryGiven() ||
        windowOptions.isTitleGiven() || windowOptions.isIconic());
}
