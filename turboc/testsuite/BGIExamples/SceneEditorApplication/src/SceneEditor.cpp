#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferEvent.h"
#include "vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.h"
#include "vsdk/toolkit/gui/widget/WidgetMenuItem.h"
#include "vsdk/toolkit/gui/widget/WidgetMenu.h"
#include "SceneEditor.h"
#include "SceneEditorOptions.h"

// The folder of the GUI definitions: etc/gui of the repository, from the folder of this example.
#ifndef SCENE_EDITOR_GUI_DIR
#define SCENE_EDITOR_GUI_DIR "../../../../etc/gui"
#endif

#ifdef __TURBOC__
// The stack of a real mode program: 4 KB by default, less than what the JSON parser takes (a string buffer of 4 KB
// and the recursion of the nested menus).
unsigned _stklen = 32768U;
#endif

static const int SUPPORTED_DEPTHS[] = {1, 4, 8, 16, 24};
static const char *const PREFERRED_MODES[] = {"G640x480x256", "G800x600x256", "G640x480x16", "G1024x768x256"};

// The options of this program besides the shared ones of SceneEditorOptions: no window system, a graphics mode.
// turboc port note: a class of this file only, as Turbo C++ 3.0 has no anonymous namespace.
class SceneEditorVideoOptions : public CommandLineOptionGroup {
private:
    StringOption videoMode;

public:
    SceneEditorVideoOptions()
        : CommandLineOptionGroup("video", "Video options"),
          videoMode("video-mode", "NAME", "BGI graphics mode with 1, 4, 8, 16 or 24 bits per pixel (as "
                    "G640x480x256); --help lists the modes of this display. By default the editor chooses one, "
                    "preferring 256 colors.",
                    NULL)
    {
        addOption(videoMode);
    }

    BOOLEAN isVideoModeGiven() const
    {
        return videoMode.isGiven();
    }

    const String &getVideoMode() const
    {
        return videoMode.getValue();
    }
};

SceneEditor::SceneEditor()
    : modes(NULL), workX(0), workY(0), workWidth(0), workHeight(0)
{
    // turboc port note: assigned here and not in the initializer list, where Turbo C++ 3.0 emits a corrupt fixup
    // for the returned structure (TLINK: "Fixup overflow" against an unrelated symbol).
    theme = FramebufferTheme::monochrome();
    guiPath[0] = 0;
    choice[0] = 0;
}

BOOLEAN
SceneEditor::loadGui(const char *path)
{
    FILE *file = fopen(path, "rb");
    if ( !file ) {
        printf("sceneEditor: cannot open %s\n", path);
        return FALSE;
    }
    char *json = NULL;
    long size = -1;
    if ( fseek(file, 0, SEEK_END) == 0 ) {
        size = ftell(file);
    }
    // A real mode block has 64 KB at most.
    if ( size >= 0 && size < 65000L && fseek(file, 0, SEEK_SET) == 0 ) {
        json = new char[(size_t)size + 1];
    }
    BOOLEAN read = json && fread(json, 1, (size_t)size, file) == (size_t)size;
    fclose(file);
    if ( !read ) {
        printf("sceneEditor: cannot read %s\n", path);
        delete[] json;
        return FALSE;
    }
    json[size] = 0;
    // turboc port note: the file buffer is released before reading the menus, as real mode has no room for it,
    // its String copy and the JSON tree of english.json at the same time.
    String text(json);
    delete[] json;
    BOOLEAN loaded = FramebufferMenuReader::read(text, widget);
    if ( !loaded ) {
        printf("sceneEditor: no menu bar in %s\n", path);
        return FALSE;
    }
    WidgetMenu *resolution = new WidgetMenu(&widget);
    resolution->setName(widget.getMessage("IDM_RESOLUTION"));
    int i;
    for ( i = 0; i < modes.count(); i++ ) {
        const char *name = BgiModes::name(modes.at(i));
        WidgetMenuItem *item = new WidgetMenuItem(&widget);
        item->setName(name);
        item->setCommandName(String("IDC_RESOLUTION_") + name);
        resolution->addChild(item);
    }
    WidgetMenu *parent = widget.getMenubar();
    for ( i = 0; i < parent->getChildren().size(); i++ ) {
        WidgetMenuElement *entry = parent->getChildren().get(i);
        if ( entry->isMenu() && ((WidgetMenu *)entry)->getName().equals(widget.getMessage("IDM_VIEW_MENU")) ) {
            parent = (WidgetMenu *)entry;
            break;
        }
    }
    parent->addChild(resolution);
    menuBar.setMenu(widget.getMenubar());
    return TRUE;
}

int
SceneEditor::initialMode() const
{
    int i;
    for ( i = 0; i < (int)(sizeof(PREFERRED_MODES) / sizeof(PREFERRED_MODES[0])); i++ ) {
        int mode = BgiModes::lookup(PREFERRED_MODES[i]);
        if ( modes.indexOf(mode) >= 0 ) {
            return mode;
        }
    }
    return modes.count() > 0 ? modes.at(0) : -1;
}

// Attaches the framebuffer and the input to the mode just set, lays the screen out and draws everything.
BOOLEAN
SceneEditor::show()
{
    if ( !surface.attach(modes) ) {
        return FALSE;
    }
    theme = FramebufferTheme::forSurface(surface);
    unsigned long colors[16];
    int count = theme.colors(colors, 16);
    int i;
    for ( i = 0; i < count; i++ ) {
        surface.native(colors[i]);
    }
    // Full screen: the menu bar along the top, the work area below it.
    int barHeight = menuBar.layout(surface, theme, 0, 0, surface.width());
    workX = 0;
    workY = barHeight;
    workWidth = surface.width();
    workHeight = surface.height() - barHeight;
    input.attach(surface);
    redraw();
    return TRUE;
}

void
SceneEditor::redraw()
{
    surface.beginDrawing();
    menuBar.draw();
    drawStatus();
    surface.endDrawing();
}

// The mode, the keys and the last chosen item, written on the work area.
void
SceneEditor::drawStatus()
{
    if ( workWidth <= 0 || workHeight <= 0 ) {
        return;
    }
    char lines[5][STATUS_LENGTH];
    int mode = modes.current();
    snprintf(lines[0], STATUS_LENGTH, "Mode %s: %dx%d, %d bits per pixel", BgiModes::name(mode), surface.width(),
             surface.height(), surface.bitsPerPixel());
    snprintf(lines[1], STATUS_LENGTH, "Menus: %s", guiPath);
    snprintf(lines[2], STATUS_LENGTH, "F10, arrows, Enter: menus   Esc: close / quit");
    snprintf(lines[3], STATUS_LENGTH, "r / R: next / previous mode   %s",
             input.hasPointer() ? "Mouse: on" : "No mouse");
    snprintf(lines[4], STATUS_LENGTH, "%s", choice[0] ? choice : "No item chosen yet");

    surface.beginDrawing();
    surface.fillRectangle(workX, workY, workWidth, workHeight, theme.getFace());
    surface.setClip(workX, workY, workWidth, workHeight);
    int inset = surface.fontWidth();
    int lineHeight = surface.fontHeight() + 2;
    int i;
    for ( i = 0; i < 5; i++ ) {
        surface.text(workX + inset, workY + inset / 2 + i * lineHeight, lines[i], theme.getText());
    }
    surface.resetClip();
    surface.endDrawing();
}

void
SceneEditor::report(WidgetMenuItem *item)
{
    if ( !item ) {
        return;
    }
    String command = item->getCommandName();
    const char *prefix = "IDC_RESOLUTION_";
    if ( strncmp(command.c_str(), prefix, strlen(prefix)) == 0 ) {
        int next = BgiModes::lookup(command.c_str() + strlen(prefix));
        if ( modes.indexOf(next) >= 0 && next != modes.current() ) {
            int previous = modes.current();
            input.detach();
            if ( !modes.enter(next) || !show() ) {
                snprintf(choice, STATUS_LENGTH, "Could not change the graphics mode");
                modes.enter(previous);
                show();
            }
        }
        return;
    }
    snprintf(choice, STATUS_LENGTH, "Chosen: %s [%s], not executed", item->getName().c_str(),
             item->getCommandName().c_str());
    drawStatus();
}

void
SceneEditor::step(int direction)
{
    input.detach();
    BgiModes::Change change = modes.step(direction);
    if ( change == BgiModes::ChangeFailed ) {
        snprintf(choice, STATUS_LENGTH, "Could not change the graphics mode");
    }
    if ( !show() ) {
        // The new mode cannot be drawn on: go back to the one before.
        modes.step(-direction);
        show();
    }
}

void
SceneEditor::probeModes()
{
    printf("sceneEditor: probing the graphics modes...\n");
    modes.probe();
    modes.keepDepths(SUPPORTED_DEPTHS, (int)(sizeof(SUPPORTED_DEPTHS) / sizeof(SUPPORTED_DEPTHS[0])));
}

void
SceneEditor::printModes() const
{
    printf("Graphics modes with 1, 4, 8, 16 or 24 bits per pixel (--video-mode):\n");
    modes.print("Modes");
}

BOOLEAN
SceneEditor::isReadable(const char *path)
{
    FILE *file = fopen(path, "rb");
    if ( !file ) {
        return FALSE;
    }
    fclose(file);
    return TRUE;
}

int
SceneEditor::run(int argc, char *argv[])
{
    SceneEditorOptions options;
    SceneEditorVideoOptions videoOptions;
    CommandLineParser parser("sceneEditor", "[options]");
    options.configure(parser);
    parser.addGroup(videoOptions);
    const CommandLineParseResult parsed = parser.parse(argc, argv);
    int exitCode = 0;
    if ( CommandLineParser::reportOutcome(parser, parsed, &exitCode) ) {
        if ( parsed.getStatus() == CommandLineParseResult::HELP_REQUESTED ) {
            printf("\n");
            probeModes();
            printModes();
        }
        return exitCode;
    }
    int mode = -1;
    probeModes();
    if ( videoOptions.isVideoModeGiven() ) {
        mode = BgiModes::lookup(videoOptions.getVideoMode().c_str());
        if ( mode < 0 || modes.indexOf(mode) < 0 ) {
            printf("sceneEditor: error: option '--video-mode': %s is not a graphics mode of this display\n",
                   videoOptions.getVideoMode().c_str());
            printModes();
            return CommandLineParser::EXIT_CODE_USAGE_ERROR;
        }
    }
    const char *language = options.getGuiLanguage().c_str();
    if ( strchr(language, '/') || strchr(language, '\\') || strstr(language, ".json") ||
         strstr(language, ".JSO") ) {
        snprintf(guiPath, STATUS_LENGTH, "%s", language);
    }
    else {
        snprintf(guiPath, STATUS_LENGTH, "%s/%s.json", SCENE_EDITOR_GUI_DIR, language);
    }
    if ( !isReadable(guiPath) ) {
        printf("sceneEditor: error: option '--gui-language': unknown GUI language %s (see %s)\n", language,
               SCENE_EDITOR_GUI_DIR);
        return CommandLineParser::EXIT_CODE_USAGE_ERROR;
    }
    if ( !loadGui(guiPath) ) {
        return 1;
    }
    if ( mode < 0 ) {
        mode = initialMode();
    }
    if ( mode < 0 ) {
        printf("sceneEditor: no graphics mode with 1, 4, 8, 16 or 24 bits per pixel\n");
        return 1;
    }
    input.open();
    if ( !modes.enter(mode) || !show() ) {
        input.close();
        modes.leave();
        printf("sceneEditor: cannot use mode %s\n", BgiModes::name(mode));
        return 1;
    }
    FramebufferEvent event;
    while ( input.waitEvent(event) ) {
        if ( event.getType() != FramebufferEvent::KeyPressed ) {
            menuBar.mouseEvent(event);
            report(menuBar.takeChosen());
            continue;
        }
        if ( menuBar.keyPressed(event.getKey()) ) {
            report(menuBar.takeChosen());
            continue;
        }
        int key = event.getKey().getKeycode();
        if ( key == KeyEvent::KEY_ESC ) {
            break;
        }
        if ( key == KeyEvent::KEY_r || key == KeyEvent::KEY_R ) {
            step(key == KeyEvent::KEY_r ? 1 : -1);
        }
    }
    input.close();
    modes.leave();
    return 0;
}

int
SceneEditor::start(int argc, char *argv[])
{
    SceneEditor *editor = new SceneEditor();
    if ( !editor ) {
        printf("sceneEditor: out of memory\n");
        return 1;
    }
    int status = editor->run(argc, argv);
    delete editor;
    return status;
}

int
main(int argc, char *argv[])
{
    return SceneEditor::start(argc, argv);
}
