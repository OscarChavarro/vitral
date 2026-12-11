#ifndef __MESH_EXAMPLE_OPTIONS__
#define __MESH_EXAMPLE_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;
class CommandLineParseResult;
class MeshModel;

/**
The options of the program; the file to show is the operand of the command
line (`[options] FILE`)
*/
class MeshExampleOptions : public CommandLineOptionGroup {
  private:
    StringOption tangibleServer;
    String sceneFile;

  public:
    MeshExampleOptions();

    /**
    Declares the command line of the program on `parser` (not copied: the
    options must outlive it)
    */
    void configure(CommandLineParser &parser);

    /**
    Takes the file to show from the operands of a parse that succeeded
    */
    void takeOperands(const CommandLineParseResult &result);

    const String &getSceneFile() const;

    /**
    Gives the model the URL of the tangible interface server, when
    `--tangible-server` is given (the model keeps its default otherwise)
    */
    void applyTo(MeshModel &model) const;
};

#endif
