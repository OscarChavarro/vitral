#include <cstdio>
#include <cstdlib>

#include "java/lang/String.h"
#include <opencv2/videoio.hpp>
#include "options/CommandLineOptions.hpp"
CommandLineOptions::CommandLineOptions(int argc, char** argv)
    : action(RUN), port(8090), cameraIndex(0), markerSize(0.035),
      decisionMarginThreshold(30.0), viewAngleCosThreshold(0.5),
      streamHz(30), debugMode(false), debugDir("debug"),
      previewMode(false), mappingValid(true), programName(argv[0]) {
    parse(argc, argv);
}

void CommandLineOptions::parse(int argc, char** argv) {
    for (int i = 1; i < argc; ++i) {
        java::String arg = argv[i];
        if (arg.equals("-h") || arg.equals("--help")) {
            action = SHOW_HELP;
            showHelp(programName);
            return;
        } else if (arg.equals("-list")) {
            action = LIST_CAMERAS;
            listCameras();
            return;
        } else if (arg.equals("-preview")) {
            previewMode = true;
        } else if (arg.equals("--debug")) {
            debugMode = true;
        } else if (arg.equals("-p") || arg.equals("--port")) {
            if (i + 1 < argc) port = std::atoi(argv[++i]);
        } else if (arg.equals("-cam") || arg.equals("--camera")) {
            if (i + 1 < argc) cameraIndex = std::atoi(argv[++i]);
        } else if (arg.equals("--marker-size")) {
            if (i + 1 < argc) markerSize = std::atof(argv[++i]);
        } else if (arg.equals("--calib")) {
            if (i + 1 < argc) calibFile = argv[++i];
        } else if (arg.equals("--margin")) {
            if (i + 1 < argc) decisionMarginThreshold = std::atof(argv[++i]);
        } else if (arg.equals("--view-cos")) {
            if (i + 1 < argc) viewAngleCosThreshold = std::atof(argv[++i]);
        } else if (arg.equals("--hz")) {
            if (i + 1 < argc) streamHz = std::atoi(argv[++i]);
        } else if (arg.equals("--debug-dir")) {
            if (i + 1 < argc) debugDir = argv[++i];
        }
    }
}

void CommandLineOptions::showHelp(const char* progName) {
    std::printf("Usage: %s [options]\n\n", progName);
    std::printf("Options:\n");
    std::printf("  -p, --port PORT               WebSocket server port (default: 8090)\n");
    std::printf("  -cam, --camera INDEX          Camera index (default: 0)\n");
    std::printf("  --marker-size SIZE            AprilTag marker size in meters (default: 0.035)\n");
    std::printf("  --calib FILE                  Camera calibration file\n");
    std::printf("  --margin THRESHOLD            Decision margin threshold (default: 30.0)\n");
    std::printf("  --view-cos THRESHOLD          View angle cos threshold (default: 0.5)\n");
    std::printf("  --hz RATE                     Stream rate in Hz (default: 30)\n");
    std::printf("  --debug                       Enable debug mode\n");
    std::printf("  --debug-dir DIR               Debug output directory\n");
    std::printf("  -preview                      Preview mode (show camera with markers)\n");
    std::printf("  -list                         List available cameras and exit\n");
    std::printf("  -h, --help                    Show this help message\n");
}

void CommandLineOptions::listCameras() {
    std::printf("Available cameras:\n");
    int found = 0;
    int consecutive_fails = 0;
    for (int i = 0; i < 32 && consecutive_fails < 3; ++i) {
        cv::VideoCapture cap(i);
        if (cap.isOpened()) {
            std::printf("  [%d] Camera\n", i);
            found++;
            consecutive_fails = 0;
            cap.release();
        } else {
            consecutive_fails++;
        }
    }
    if (found == 0) {
        std::printf("  (no cameras found)\n");
    }
}
