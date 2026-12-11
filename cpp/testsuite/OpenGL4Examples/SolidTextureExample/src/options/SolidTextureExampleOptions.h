#ifndef __SOLID_TEXTURE_EXAMPLE_OPTIONS__
#define __SOLID_TEXTURE_EXAMPLE_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;
class CommandLineParseResult;
class SolidTextureModel;

/**
The options of the program; the file to show is the operand of the command
line (`[options] FILE`)
*/
class SolidTextureExampleOptions : public CommandLineOptionGroup {
  private:
    StringOption tangibleServer;
    java::String sceneFile;

  public:
    SolidTextureExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the file to show from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const java::String &getSceneFile() const;

    /**
    Gives the model the URL of the tangible interface server, when
    `--tangible-server` is given (the model keeps its default otherwise)
    */
    void applyTo(SolidTextureModel &model) const;
};

#endif
