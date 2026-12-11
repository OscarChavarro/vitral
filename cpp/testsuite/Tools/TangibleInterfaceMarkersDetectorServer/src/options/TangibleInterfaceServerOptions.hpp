#ifndef __TANGIBLE_INTERFACE_SERVER_OPTIONS__
#define __TANGIBLE_INTERFACE_SERVER_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"

class CommandLineParser;

/**
The options of the tangible interface markers detector server: the camera
and the detection thresholds, the websocket service, and the modes of the
program (preview window, debug, list of cameras). The preview window takes
the window system options, a group of their own (`getWindowOptions`).
*/
class TangibleInterfaceServerOptions : public CommandLineOptionGroup {
  private:
    static const int DEFAULT_PORT = 8090;
    static const int DEFAULT_STREAM_RATE_HZ = 30;
    static const double DEFAULT_MARKER_SIZE_MM;
    static const double DEFAULT_DECISION_MARGIN;
    static const double DEFAULT_VIEW_ANGLE_COSINE;
    static const double MILLIMETERS_PER_METER;
    static const char *const DEFAULT_DEBUG_DIRECTORY;
    static const char *const PREVIEW_WINDOW_TITLE;

    FlagOption listCameras;
    FlagOption preview;
    FlagOption debug;
    IntegerOption port;
    IntegerOption camera;
    DoubleOption markerSizeMm;
    FileOption calibration;
    DoubleOption decisionMargin;
    DoubleOption viewAngleCosine;
    IntegerOption streamRateHz;
    StringOption debugDirectory;
    WindowSystemOptions windowOptions;

  public:
    TangibleInterfaceServerOptions();

    /**
    Declares the command line of the program on `parser`, this group and
    the window system options (not copied: the options must outlive it)
    */
    void configure(CommandLineParser &parser);

    bool isListCamerasRequested() const;
    bool isPreviewMode() const;
    bool isDebugMode() const;
    int getPort() const;
    int getCameraIndex() const;

    /**
    The fallback side length of the markers, in meters
    */
    double getMarkerSize() const;
    const java::String &getCalibFile() const;
    double getDecisionMarginThreshold() const;
    double getViewAngleCosThreshold() const;
    int getStreamHz() const;
    const java::String &getDebugDir() const;

    /**
    The window system options of the preview window
    */
    const WindowSystemOptions &getWindowOptions() const;

    /**
    @return true when a window system option is given without `--preview`
    (the program warns that it has no effect)
    */
    bool hasWindowOptionsWithoutPreview() const;
};

#endif
