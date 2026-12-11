#ifndef __BGI_SCENE_EDITOR_OPTIONS__
#define __BGI_SCENE_EDITOR_OPTIONS__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

/**
The options of the Scene Editor that the BGI variant offers: the group
`SceneEditorOptions` of the other variants (`ApplicationCases/
SceneEditorApplication`, the cpp minimal kernel), with the same name, title
and `--gui-language`, reduced to what a real mode DOS program has.

Turbo C++ port note: there is no `--gui-locale`, `--tangible-server` nor
automation service in DOS, so the group has no `Feature` flags; and
`--gui-language` also takes a GUI definition file (`FILE.json`), as the
positional argument it replaces did.

The environment variable `SCENE_EDITOR_GUI_LANGUAGE` only gives the default
of `--gui-language`.
*/
class SceneEditorOptions : public CommandLineOptionGroup {
  private:
    static const char *const DEFAULT_GUI_LANGUAGE;
    static const char *const GUI_LANGUAGE_VARIABLE;

    StringOption guiLanguage;

    static const char *environmentValue(const char *variable, const char *fallback);

  public:
    SceneEditorOptions();

    /**
    Declares the command line of the editor on `parser`: this group and
    the description. The program adds its own groups.
    */
    void configure(CommandLineParser &parser);

    /**
    The GUI definition to use: a name of etc/gui (`english`, `spanish`...)
    or a file
    */
    const String &getGuiLanguage() const;
};

#endif
