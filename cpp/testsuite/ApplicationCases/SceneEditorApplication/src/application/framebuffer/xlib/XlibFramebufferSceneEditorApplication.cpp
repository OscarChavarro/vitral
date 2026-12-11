#include "java/lang/Exception.h"
#include "java/lang/String.h"
#include <cstdio>
#include <cstdlib>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/gui/WindowSystemOptions.h"
#include "application/NoDisplayReport.h"
#include "application/SceneEditorOptions.h"
#include "application/framebuffer/FramebufferSceneEditor.h"
#include "java/util/ArrayList.txx"
#include "model/GuiState.h"
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibFramebuffer.h"
#include "vsdk/toolkit/gui/framebuffer/xlib/XlibInput.h"

// The scene editor on the Xlib backend of the framebuffer GUI: one X11 window
// drawn with Xlib primitives and a core font, without toolkits or OpenGL (see
// FramebufferSceneEditor). The VSDKFatalException of the model are
// java::Exceptions.
namespace {

/**
The options of the X11 framebuffer variant besides the shared ones
(`SceneEditorOptions`) and the window system options
*/
class X11FramebufferOptions : public CommandLineOptionGroup {
private:
    FlagOption sharedMemory;

public:
    X11FramebufferOptions()
        : CommandLineOptionGroup("x11-framebuffer", "X11 framebuffer options"),
          sharedMemory("shared-memory", "Send the images through the MIT-SHM extension when the display is "
              "local (--no-shared-memory sends them through the X connection, for comparisons or for servers "
              "that advertise the extension but cannot use it).", true, true)
    {
        addOption(sharedMemory);
    }

    bool isSharedMemoryAllowed() const
    {
        return sharedMemory.getValue();
    }
};

bool isKnownLanguage(const java::String& language)
{
    java::ArrayList<java::String> languages = GuiState::listLanguages();
    for ( long i = 0; i < languages.size(); i++ ) {
        if ( languages.get(i).equals(language) ) {
            return true;
        }
    }
    return false;
}

}

int main(int argc, char** argv)
{
    SceneEditorOptions options(0);
    // Without -geometry the window fills the work area of the desktop and
    // asks the window manager to maximize it: no default size
    WindowSystemOptions windowOptions(0, 0, "Vitral Scene Editor - X11 framebuffer", true);
    X11FramebufferOptions framebufferOptions;
    CommandLineParser parser(SceneEditorOptions::getProgramName(), "[options]");
    options.configure(parser);
    parser.addGroup(windowOptions);
    parser.addGroup(framebufferOptions);
    const CommandLineParseResult parsed = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, parsed, &exitCode) ) {
        return exitCode;
    }
    const java::String& language = options.getGuiLanguage();
    if ( !isKnownLanguage(language) ) {
        std::fprintf(stderr, "%s: error: option '--gui-language': unknown GUI language %s (see %s)\n",
                     SceneEditorOptions::getProgramName(), language.c_str(), GuiState::GUI_LANGUAGE_FOLDER);
        return CommandLineParser::EXIT_CODE_USAGE_ERROR;
    }

    // Without a display only a short message is shown (see NoDisplayReport)
    const char* environmentDisplay = std::getenv("DISPLAY");
    if ( !windowOptions.isDisplayGiven() && (environmentDisplay == nullptr ||
                                             environmentDisplay[0] == '\0') ) {
        NoDisplayReport::exitBecauseNoDisplayIsAvailable();
    }

    const bool sharedMemoryAllowed = framebufferOptions.isSharedMemoryAllowed();
    XlibFramebuffer surface;
    surface.setSharedMemoryAllowed(sharedMemoryAllowed);
    if ( !surface.open(windowOptions) ) {
        return 1;
    }
    std::printf("MIT-SHM extension: %s\n", surface.isUsingSharedMemory() ?
                "in use" : sharedMemoryAllowed ?
                "not available, images go through the X connection" :
                "disabled (--no-shared-memory)");
    std::fflush(stdout);
    surface.waitMapped();
    XlibInput input(surface);
    int status = 1;
    try {
        FramebufferSceneEditor editor(surface, input, language.c_str());
        status = editor.run();
    }
    catch ( const java::Exception& exception ) {
        std::fprintf(stderr, "SceneEditorApplication: %s\n", exception.getMessage().c_str());
    }
    surface.close();
    return status;
}
