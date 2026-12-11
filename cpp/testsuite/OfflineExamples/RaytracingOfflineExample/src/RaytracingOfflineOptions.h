#ifndef __RAYTRACING_OFFLINE_OPTIONS__
#define __RAYTRACING_OFFLINE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethod.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the offline raytracer; the scene is the operand of the
command line (`[options] [SCENE.ray]`)
*/
class RaytracingOfflineOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_SCENE_FILE;
    static const char *const DEFAULT_OUTPUT_FILE_NAME;
    static const CommandLineChoice MESH_ACCELERATION_METHODS[];
    static const int MESH_ACCELERATION_METHOD_COUNT = TriangleMeshAccelerationMethodUtil::COUNT;

    FileOption output;
    FlagOption save;
    FlagOption parallel;
    ChoiceOption meshAcceleration;
    FlagOption statistics;
    java::String sceneFile;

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

    const java::String &getSceneFile() const;
    const java::String &getOutputFile() const;
    bool shouldSave() const;
    bool shouldUseParallelExecutor() const;
    bool shouldPrintStatistics() const;
    TriangleMeshAccelerationMethod getMeshAccelerationMethod() const;
};

#endif
