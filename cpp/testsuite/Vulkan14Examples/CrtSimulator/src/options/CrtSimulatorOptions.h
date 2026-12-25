#ifndef __CRT_SIMULATOR_OPTIONS__
#define __CRT_SIMULATOR_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

class CommandLineParser;
class CrtSettings;

/** The options of the CRT simulator, besides those of its window */
class CrtSimulatorOptions : public CommandLineOptionGroup {
  private:
    static const int DEFAULT_SLOW_FACTOR = 1000;
    static const int DEFAULT_WRITE_SPEED = 3000;
    static const int DEFAULT_REFRESH = 60;
    static const CommandLineChoice PHOSPHORS[];
    static const int PHOSPHOR_COUNT = 4;

    FlagOption storage;
    FlagOption slow;
    DoubleOption slowFactor;
    ChoiceOption phosphor;
    FlagOption hidden;
    DoubleOption writeSpeed;
    DoubleOption refresh;
    IntegerOption appelThreads;
    FlagOption vsync;

  public:
    CrtSimulatorOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /** Writes the values to the settings of the simulation */
    void applyTo(CrtSettings &settings) const;
    bool useVsync() const;
};

#endif
