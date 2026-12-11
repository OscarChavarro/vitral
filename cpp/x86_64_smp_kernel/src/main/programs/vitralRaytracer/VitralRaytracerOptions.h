#ifndef __VITRAL_RAYTRACER_OPTIONS__
#define __VITRAL_RAYTRACER_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;
class CommandLineParseResult;

// The options of vitral_raytracer: the video mode it starts in; the scene is the operand of the command line
// ([options] [SCENE.ray]).
class VitralRaytracerOptions : public CommandLineOptionGroup {
  public:
    // defaultScene: the scene shown when the command line gives none
    explicit VitralRaytracerOptions(const char *defaultScene);

    // Declares the command line of the program on parser (not copied: the options must outlive it).
    void configure(CommandLineParser &parser);

    // Takes the scene from the operands of a parse that succeeded.
    void takeOperands(const CommandLineParseResult &result);

    bool isVideoModeGiven() const;
    // The mode as written: an svgalib name (G640x480x256), a number, text, or list.
    const java::String &getVideoMode() const;
    const java::String &getSceneFile() const;

  private:
    StringOption videoMode;
    java::String sceneFile;
};

#endif
