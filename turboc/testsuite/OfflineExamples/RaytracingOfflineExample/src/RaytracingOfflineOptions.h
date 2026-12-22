#ifndef __RAYTRACING_OFFLINE_OPTIONS__
#define __RAYTRACING_OFFLINE_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the offline raytracer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)

Turbo C++ port note: this port renders, by default, a small image (320x240)
instead of the viewport of the scene, as it runs on slow single core
machines; `--width` and `--height` give the size (S12 of
doc/commandLineOptions.md), and 0 takes the viewport of the scene file.
*/
class RaytracingOfflineOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_SCENE_FILE;
    static const char *const DEFAULT_OUTPUT_FILE_NAME;
    static const CommandLineChoice MESH_ACCELERATION_METHODS[];
    enum { MESH_ACCELERATION_METHOD_COUNT = TriangleMeshAccelerationMethodUtil::COUNT };
    static const CommandLineChoice INDIRECT_ILLUMINATION_MODELS[];
    enum { INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT = 2 };

    FileOption output;
    IntegerOption width;
    IntegerOption height;
    FlagOption save;
    FlagOption parallel;
    ChoiceOption meshAcceleration;
    FlagOption statistics;
    ChoiceOption indirectIllumination;
    FileOption reference;
    String sceneFile;

  public:
    RaytracingOfflineOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the scene from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const String &getSceneFile() const;
    const String &getOutputFile() const;
    BOOLEAN shouldSave() const;
    BOOLEAN shouldUseParallelExecutor() const;
    BOOLEAN shouldPrintStatistics() const;

    /**
    @return whether the image takes the viewport of the scene file (a
    width or a height of 0)
    */
    BOOLEAN shouldUseSceneResolution() const;
    int getXResolution() const;
    int getYResolution() const;
    TriangleMeshAccelerationMethod::Value getMeshAccelerationMethod() const;
    /** @return the bits of the indirect illumination schemes (see `IndirectIlluminationModelUtil`) */
    int getIndirectIlluminationModels() const;
    /** @return the image to compare the result with, or an empty string */
    const String &getReferenceFile() const;
};

#endif
