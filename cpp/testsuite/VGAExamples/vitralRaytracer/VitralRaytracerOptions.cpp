#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "programs/vitralRaytracer/VitralRaytracerOptions.h"

VitralRaytracerOptions::VitralRaytracerOptions(const char *defaultScene)
    : CommandLineOptionGroup("vitralRaytracer", "Video options"),
      videoMode("video-mode", "NAME",
                "Video mode to start in: an svgalib mode name (G640x480x256) or number, text, or list to choose "
                "one from the list of modes. Without it, the largest available mode.",
                nullptr),
      sceneFile(defaultScene) {
    addOption(videoMode);
}

void
VitralRaytracerOptions::configure(CommandLineParser &parser) {
    parser.setDescription("Renders the MIT scene SCENE.ray (by default etc/geometry/mitscenes/balls.ray) with the "
                          "VITRAL raytracer and shows it full screen; the arrows change the scene and the mode, "
                          "Escape quits.");
    parser.setOperandCount(0, 1);
    parser.addGroup(*this);
}

void
VitralRaytracerOptions::takeOperands(const CommandLineParseResult &result) {
    if (result.getOperandCount() > 0) {
        sceneFile = result.getOperand(0);
    }
}

bool
VitralRaytracerOptions::isVideoModeGiven() const {
    return videoMode.isGiven();
}

const java::String &
VitralRaytracerOptions::getVideoMode() const {
    return videoMode.getValue();
}

const java::String &
VitralRaytracerOptions::getSceneFile() const {
    return sceneFile;
}
