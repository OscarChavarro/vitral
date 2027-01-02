#ifndef __AURALIZATION_OFFLINE_OPTIONS__
#define __AURALIZATION_OFFLINE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/DoubleOption.h"
#include "vsdk/toolkit/common/commandLineOptions/FileOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

/**
The options of the program: the files of the scene, who sounds and who hears, and the air
*/
class AuralizationOfflineOptions : public CommandLineOptionGroup {
  private:
    FileOption space;
    FileOption environment;
    FileOption materials;
    FileOption sound;
    FileOption output;
    StringOption source;
    StringOption receivers;
    DoubleOption fullScalePressure;
    DoubleOption speedOfSound;
    DoubleOption minimumDistance;

  public:
    AuralizationOfflineOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    const java::String &getSpaceFile() const { return space.getValue(); }
    const java::String &getEnvironmentFile() const { return environment.getValue(); }
    const java::String &getMaterialsFile() const { return materials.getValue(); }
    const java::String &getSoundFile() const { return sound.getValue(); }
    const java::String &getOutputFile() const { return output.getValue(); }
    /** Empty for all of them */
    const java::String &getSource() const { return source.getValue(); }
    /** Empty for the first set */
    const java::String &getReceivers() const { return receivers.getValue(); }
    double getFullScalePressure() const { return fullScalePressure.getValue(); }
    double getSpeedOfSound() const { return speedOfSound.getValue(); }
    double getMinimumDistance() const { return minimumDistance.getValue(); }
};

#endif
