#ifndef __POLYHEDRAL_BOUNDED_SOLID_EXAMPLE_OPTIONS__
#define __POLYHEDRAL_BOUNDED_SOLID_EXAMPLE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "models/AppelDisplayMode.h"
#include "models/CsgSampleNames.h"
#include "models/SolidModelNames.h"

class CommandLineParser;

/**
The options of the polyhedral bounded solid example (the C++ port of Java's
`options.CommandLineOptions`). Settings that are not given keep the values
of the debugger model (`is...Given` tells which ones were given). The
window system options (`-geometry`, `-title`...) are a separate group,
`WindowSystemOptions`.
*/
class PolyhedralBoundedSolidExampleOptions : public CommandLineOptionGroup {
  private:
    static const CommandLineChoice SOLID_MODELS[];
    static const int SOLID_MODEL_COUNT = 29;
    static const CommandLineChoice CSG_SAMPLES[];
    static const int CSG_SAMPLE_COUNT = 12;
    static const CommandLineChoice SHADING_TYPES[];
    static const int SHADING_TYPE_COUNT = 5;
    static const CommandLineChoice APPEL_DISPLAY_MODES[];
    static const int APPEL_DISPLAY_MODE_COUNT = 4;
    static const char *const DEFAULT_OUTPUT_FILE;
    static const int NO_FACE_ID = -1;
    static const int DEFAULT_EDGE_INDEX = -2;
    static const int DEFAULT_MOTIF_INDEX = 38;
    static const double DEFAULT_NORMAL_THRESHOLD_DEGREES;

    FlagOption offline;
    FlagOption motifSweep;
    FileOption output;
    ChoiceOption solidModel;
    ChoiceOption csgSample;
    IntegerOption motifIndex;
    FlagOption points;
    FlagOption wires;
    FlagOption surfaces;
    ChoiceOption shading;
    DoubleOption normalThresholdDegrees;
    IntegerOption faceId;
    IntegerOption edgeIndex;
    FileOption appelDump;
    ChoiceOption appelDisplayMode;

  public:
    PolyhedralBoundedSolidExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    @return true with `--offline` or `--motif-sweep`
    */
    bool isOffline() const;
    bool isMotifSweep() const;
    const java::String &getOutputFile() const;
    bool isSolidModelGiven() const;
    SolidModelNames getSolidModel() const;
    bool isCsgSampleGiven() const;
    CsgSampleNames getCsgSample() const;
    bool isMotifIndexGiven() const;
    int getMotifIndex() const;
    bool isPointsGiven() const;
    bool getPoints() const;
    bool isWiresGiven() const;
    bool getWires() const;
    bool isSurfacesGiven() const;
    bool getSurfaces() const;
    bool isShadingTypeGiven() const;

    /**
    @return one of the `RendererConfiguration::SHADING_TYPE_*` values
    */
    int getShadingType() const;
    bool isNormalThresholdGiven() const;
    double getNormalThresholdDegrees() const;

    /**
    @return true when `--face-id` names a face (not -1)
    */
    bool isFaceIdGiven() const;
    int getFaceId() const;
    bool isEdgeIndexGiven() const;
    int getEdgeIndex() const;
    bool isAppelDumpGiven() const;
    const java::String &getAppelDumpFile() const;
    bool isAppelDisplayModeGiven() const;
    AppelDisplayMode getAppelDisplayMode() const;
};

#endif
