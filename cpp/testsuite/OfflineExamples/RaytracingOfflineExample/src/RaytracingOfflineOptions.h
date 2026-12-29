#ifndef __RAYTRACING_OFFLINE_OPTIONS__
#define __RAYTRACING_OFFLINE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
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
    static const CommandLineChoice INDIRECT_ILLUMINATION_MODELS[];
    static const CommandLineChoice RAYMARCHING_METHODS[];
    static const int RAYMARCHING_METHOD_COUNT = RaymarchingMethodUtil::COUNT + 1;
    static const int INDIRECT_ILLUMINATION_MODEL_CHOICE_COUNT = 2;

    FileOption output;
    FlagOption save;
    FlagOption parallel;
    IntegerOption threads;
    ChoiceOption meshAcceleration;
    FlagOption statistics;
    ChoiceOption indirectIllumination;
    FileOption reference;
    FlagOption secondaryRays;
    FlagOption shadows;
    FlagOption reflection;
    FlagOption refraction;
    ChoiceOption raymarching;
    DoubleOption raymarchingStep;
    IntegerOption raymarchingSteps;
    DoubleOption raymarchingClarity;
    DoubleOption raymarchingClarityExponent;
    IntegerOption raymarchingPruning;
    DoubleOption raymarchingPrecision;
    FlagOption raymarchingConvexity;
    DoubleOption raymarchingRelaxation;
    DoubleOption raymarchingPlanarRelaxation;
    DoubleOption raymarchingAmplification;
    IntegerOption raymarchingRegions;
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
    /** @return the threads of the parallel executor, or 0 for one per processor */
    int getThreadCount() const;
    bool shouldPrintStatistics() const;
    TriangleMeshAccelerationMethod getMeshAccelerationMethod() const;
    /** @return the bits of the indirect illumination schemes (see `IndirectIlluminationModelUtil`) */
    int getIndirectIlluminationModels() const;
    /** @return the image to compare the result with, or an empty string */
    const java::String &getReferenceFile() const;
    /** @return false to give all the light to the surfaces that face it */
    bool shouldTraceShadows() const;
    bool shouldTraceReflection() const;
    bool shouldTraceRefraction() const;
    /** @return true to find the bodies by raymarching */
    bool shouldRaymarch() const;
    RaymarchingConfiguration getRaymarchingConfiguration() const;
};

#endif
