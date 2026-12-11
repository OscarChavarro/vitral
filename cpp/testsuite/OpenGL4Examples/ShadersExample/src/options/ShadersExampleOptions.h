#ifndef __SHADERS_EXAMPLE_OPTIONS__
#define __SHADERS_EXAMPLE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceListOption.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "../model/ShaderOperationMode.h"
#include "../model/ShadersGeometry.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the shaders example. Settings that are not given keep the
values of the program (`is...Given` tells which ones were given). The window
system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
class ShadersExampleOptions : public CommandLineOptionGroup {
  public:
    enum class TextureFilterOption {
        LINEAR,
        NEAREST
    };

    /// The features that `--with` and `--without` switch on and off
    enum class Feature {
        TEXTURE,
        BUMP_MAP
    };

  private:
    static const CommandLineChoice METHODS[];
    static const int METHOD_COUNT = 2;
    static const CommandLineChoice SHADING_TYPES[];
    static const int SHADING_TYPE_COUNT = 5;
    static const CommandLineChoice TEXTURE_FILTERS[];
    static const int TEXTURE_FILTER_COUNT = 2;
    static const CommandLineChoice FEATURES[];
    static const int FEATURE_COUNT = 2;
    static const CommandLineChoice SHAPES[];
    static const int SHAPE_COUNT = 6;
    static const int DEFAULT_MERIDIANS = 100;
    static const int MINIMUM_MERIDIANS = 3;
    static const int DEFAULT_PARALLELS = 50;
    static const int MINIMUM_PARALLELS = 2;
    static const int DEFAULT_WIDTH = 1100;
    static const int DEFAULT_HEIGHT = 900;
    static const double DEFAULT_CPU_TEXTURE_OFFSET_TEXELS;

    FlagOption offline;
    FileOption output;
    ChoiceOption method;
    ChoiceOption shape;
    DoubleOption rotation;
    DoubleOption lightRotation;
    ChoiceListOption with;
    ChoiceListOption without;
    ChoiceOption shading;
    ChoiceOption textureFilter;
    IntegerOption meridians;
    IntegerOption parallels;
    DoubleOption cpuTextureOffsetU;
    DoubleOption cpuTextureOffsetV;
    FlagOption hud;
    IntegerOption width;
    IntegerOption height;

  public:
    ShadersExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Adds to a parse that succeeded the errors of combinations of options
    (`--offline` without `--output`, a feature both in `--with` and in
    `--without`)
    */
    void checkCombinations(CommandLineParseResult &result) const;

    bool isOffline() const;
    const java::String &getOutputFile() const;
    bool isMethodGiven() const;
    ShaderOperationMode getMethod() const;
    bool isShapeGiven() const;
    ShadersGeometry getShape() const;
    bool isRotationGiven() const;
    double getRotationDegrees() const;
    bool isLightRotationGiven() const;
    double getLightRotationDegrees() const;

    /**
    @return true when `--with` or `--without` names the feature
    */
    bool isFeatureGiven(Feature feature) const;

    /**
    @return true when `--with` names the feature
    */
    bool isFeatureEnabled(Feature feature) const;

    bool isShadingTypeGiven() const;

    /**
    @return one of the `RendererConfiguration::SHADING_TYPE_*` values
    */
    int getShadingType() const;
    bool isTextureFilterGiven() const;
    TextureFilterOption getTextureFilter() const;
    bool isMeridiansGiven() const;
    int getMeridians() const;
    bool isParallelsGiven() const;
    int getParallels() const;
    bool isCpuTextureOffsetGiven() const;
    double getCpuTextureOffsetUTexels() const;
    double getCpuTextureOffsetVTexels() const;
    bool isHudShown() const;
    int getWidth() const;
    int getHeight() const;
};

#endif
