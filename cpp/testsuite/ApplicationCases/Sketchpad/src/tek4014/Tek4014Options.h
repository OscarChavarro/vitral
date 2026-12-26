#ifndef __TEK_4014_OPTIONS__
#define __TEK_4014_OPTIONS__

#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"

/**
The options of the variant for a Tektronix 4014 terminal.
*/
class Tek4014Options : public CommandLineOptionGroup {
  private:
    FlagOption highResolution;
    IntegerOption bitsPerSecond;

  public:
    Tek4014Options();

    bool isHighResolution() const { return highResolution.getValue(); }
    int getBitsPerSecond() const { return bitsPerSecond.getValue(); }
};

#endif
