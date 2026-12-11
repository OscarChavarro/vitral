#ifndef __POLYGON_CLIPPING_EXAMPLE_OPTIONS__
#define __POLYGON_CLIPPING_EXAMPLE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "model/PolygonSurfaceTessellationMode.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the polygon clipping example. Settings that are not given
keep the values of the program (`is...Given` tells which ones were given).
The window system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
class PolygonClippingExampleOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice TESSELLATION_MODES[];
    static const int TESSELLATION_MODE_COUNT = 2;
    static const char *const DEFAULT_OUTPUT_FILE;

    FlagOption offline;
    FileOption output;
    StringOption fixture;
    FlagOption wires;
    FlagOption surfaces;
    FlagOption points;
    ChoiceOption tessellationMode;
    int fixtureIndex;

    static bool isNumber(const java::String &text);
    static int findFixtureByName(const java::String &name);

  public:
    PolygonClippingExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Resolves `--fixture` after a parse that succeeded; an index out of range
    or an unknown name is added to the errors of `result`
    */
    void resolveFixture(CommandLineParseResult &result);

    bool isOffline() const;
    const java::String &getOutputFile() const;
    bool isFixtureGiven() const;

    /**
    @return index (0 based) of the fixture given with `--fixture`
    */
    int getFixtureIndex() const;
    bool isWiresGiven() const;
    bool getWires() const;
    bool isSurfacesGiven() const;
    bool getSurfaces() const;
    bool isPointsGiven() const;
    bool getPoints() const;
    bool isTessellationModeGiven() const;
    PolygonSurfaceTessellationMode getTessellationMode() const;
};

#endif
