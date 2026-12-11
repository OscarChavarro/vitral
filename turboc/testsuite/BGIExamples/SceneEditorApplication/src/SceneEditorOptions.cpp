#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "SceneEditorOptions.h"

const char *const SceneEditorOptions::DEFAULT_GUI_LANGUAGE = "english";
const char *const SceneEditorOptions::GUI_LANGUAGE_VARIABLE = "SCENE_EDITOR_GUI_LANGUAGE";

SceneEditorOptions::SceneEditorOptions():
    CommandLineOptionGroup("scene-editor", "Scene Editor options"),
    guiLanguage("gui-language", "NAME", "GUI definition of etc/gui to use (english, spanish...), or a FILE.json; "
        "the SCENE_EDITOR_GUI_LANGUAGE environment variable gives the default.",
        environmentValue(GUI_LANGUAGE_VARIABLE, DEFAULT_GUI_LANGUAGE))
{
    addOption(guiLanguage);
}

const char *
SceneEditorOptions::environmentValue(const char *variable, const char *fallback)
{
    const char *value = getenv(variable);
    if ( value != NULL && value[0] != '\0' ) {
        return value;
    }
    return fallback;
}

void
SceneEditorOptions::configure(CommandLineParser &parser)
{
    parser.setDescription("The menus of the VITRAL Scene Editor on a BGI framebuffer, for real mode DOS: browse "
        "them with the mouse or with F10, the arrows, Enter and Escape; r and R change the graphics mode.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

const String &
SceneEditorOptions::getGuiLanguage() const
{
    return guiLanguage.getValue();
}
