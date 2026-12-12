#ifndef __DOOM_EXAMPLE_OPTIONS__
#define __DOOM_EXAMPLE_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;
class CommandLineParseResult;

/**
The options of the Doom map viewer; the WAD file is the operand of the
command line (`[options] [FILE.wad]`)
*/
class DoomExampleOptions : public CommandLineOptionGroup {
  private:
    // Relative to the directory of this program, where it is meant to be run
    static const char *const DEFAULT_WAD_FILE;
    static const char *const DEFAULT_SKY_FLAT;

    StringOption map;
    StringOption sky;
    StringOption skyTexture;
    StringOption select;
    StringOption selectType;
    StringOption commands;
    StringOption requests;
    String wadFile;

  public:
    DoomExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the WAD file from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const String &getWadFile() const;

    /**
    The first map to show, or empty for the first map of the file
    */
    const String &getMapName() const;
    const String &getSkyFlat() const;

    /**
    The sky texture of every map, or empty for the one of the Doom engine
    */
    const String &getSkyTexture() const;

    /**
    The element path of the selectElement command applied at start, or empty for none
    */
    const String &getSelectPath() const;
    const String &getSelectType() const;

    /**
    The file polled for GuiViewerCommand lines, or empty for none
    */
    const String &getCommandsFile() const;

    /**
    The file where the GuiViewerRequest lines of the viewer are appended, or
    empty for none
    */
    const String &getRequestsFile() const;
};

#endif
