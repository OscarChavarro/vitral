#ifndef __VULKAN_WHITTED_RAYTRACER_OPTIONS__
#define __VULKAN_WHITTED_RAYTRACER_OPTIONS__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

#include "model/RaytracingMethod.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingMethod.h"

class CommandLineParseResult;
class CommandLineParser;

/** The options of the Vulkan raytracer, besides those of its window */
class VulkanWhittedRaytracerOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_OUTPUT_FILE;
    static const int DEFAULT_BOUNCES = 5;
    static const int DEFAULT_PARAMETRIC_TILE_SIZE = 0;
    static const CommandLineChoice METHODS[];
    static const int METHOD_COUNT = 3;
    static const CommandLineChoice RAYMARCHING_METHODS[];
    static const int RAYMARCHING_METHOD_COUNT = RaymarchingMethodUtil::COUNT + 1;
    static const int MAXIMUM_SCENES = 1000;

    FlagOption offline;
    ChoiceOption method;
    FlagOption parametric;
    IntegerOption parametricTile;
    IntegerOption bounces;
    IntegerOption timing;
    FileOption output;
    FlagOption statistics;
    FileOption compare;
    FlagOption doublePrecision;
    FlagOption polygonal;
    ChoiceOption raymarching;
    IntegerOption raymarchingRegions;
    java::ArrayList<java::String> sceneFiles;

  public:
    VulkanWhittedRaytracerOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /** Keeps the scene files of the command line */
    void takeOperands(const CommandLineParseResult &result);

    bool isOffline() const;
    bool shouldPrintStatistics() const;
    bool isParametric() const;
    /** Frames to time, 0 when not timing */
    int getTimingFrames() const;
    /** Secondary ray depth */
    int getBounces() const;
    /** Side of the tiles of the parametric mode, 0 for the whole image */
    int getParametricTileSize() const;
    RaytracingMethod::Value getMethod() const;
    const java::String &getOutputFile() const;
    /** Scenes to render instead of the one of the program */
    const java::ArrayList<java::String> &getSceneFiles() const;
    /** Folder of the comparison with the CPU, empty without it */
    const java::String &getComparisonDirectory() const;
    bool isDoublePrecision() const;
    /** Scene files: solids as polygons */
    bool isPolygonal() const;
    /** Scene files: signed distances instead of intersections */
    bool shouldRaymarch() const;
    /** Only with `shouldRaymarch` */
    RaymarchingMethod getRaymarchingMethod() const;
    /** Levels of the regions of the constructive solids, or 0 */
    int getRaymarchingRegions() const;
};

#endif
