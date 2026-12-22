#ifndef __OFFLINE_RASTERIZATION_OPTIONS__
#define __OFFLINE_RASTERIZATION_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the offline rasterizer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)
*/
class OfflineRasterizationOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_SCENE_FILE;
    static const char *const DEFAULT_OUTPUT_FILE_NAME;
    static const CommandLineChoice INDIRECT_ILLUMINATION_MODELS[];
    static const int INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT = 2;

    FileOption output;
    FlagOption save;
    ChoiceOption indirectIllumination;
    FileOption reference;
    IntegerOption tolerance;
    IntegerOption toleratedPixels;
    java::String sceneFile;

  public:
    OfflineRasterizationOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the scene from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const java::String &getSceneFile() const;
    const java::String &getOutputFile() const;
    bool shouldSave() const;
    /** @return the bits of the indirect illumination schemes (see `IndirectIlluminationModelUtil`) */
    int getIndirectIlluminationModels() const;
    /** @return the image to compare the result with, or an empty string */
    const java::String &getReferenceFile() const;
    /** @return the largest difference of a channel that the comparison accepts */
    int getTolerance() const;
    /** @return how many pixels may differ by more than the tolerance in the comparison */
    int getToleratedPixels() const;
};

#endif
