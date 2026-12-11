#include <vga.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

#include "VitralRasterizerOptions.h"
#include "VitralRasterizer.h"
#include "RasterizerDisplay.h"
#include "RasterizerExamples.h"
#include "RasterizerKeyboard.h"
#include "RasterizerKey.h"
#include "RasterizerPalette.h"

VitralRasterizer::VitralRasterizer(VgaModes *modes)
    : modes(modes), colorMode(ColorMode::FLOYD_STEINBERG_OPTIMIZED_PALETTE), example(0) {}

int
VitralRasterizer::waitCommand() {
    for (;;) {
        int key = RasterizerKeyboard::waitKey();
        switch (key) {
        case ((int)(RasterizerKey::Escape)):
        case ((int)(RasterizerKey::Left)):
        case ((int)(RasterizerKey::Right)):
        case ((int)(RasterizerKey::Up)):
        case ((int)(RasterizerKey::Down)):
        case 'r':
        case 'R':
        case 'b':
        case 'B':
        case ' ':
        case 'h':
        case 'H': return key;
        default: break;
        }
    }
}

int
VitralRasterizer::run(int mode) {
    if (!modes->enter(mode)) {
        return 1;
    }
    hud.loadFont();
    RasterizerPalette::makePalette(modes->screen().colors, &palette);
    for (;;) {
        RasterizerShown shown;
        if (RasterizerDisplay::showExample(example, modes->screen().width, modes->screen().height, &palette, colorMode,
                                           &shown)) {
            hud.draw(&shown, colorMode, modes->screen().width, modes->screen().height, modes->screen().text);
        }
        int key = waitCommand();
        if (key == ((int)(RasterizerKey::Escape))) {
            break;
        }
        if (key == 'h' || key == 'H') {
            hud.toggle();
        } else if (key == ' ') {
            colorMode = RasterizerPalette::nextColorMode(colorMode, &palette);
        } else if (key == ((int)(RasterizerKey::Left)) || key == ((int)(RasterizerKey::Right))) {
            int step = key == ((int)(RasterizerKey::Right)) ? 1 : RasterizerExamples::COUNT - 1;
            example = (example + step) % RasterizerExamples::COUNT;
        } else {
            BOOLEAN down = key == 'R' || key == ((int)(RasterizerKey::Down));
            VgaModes::Change change = key == 'b' || key == 'B' ? modes->nextDepth() : modes->step(down ? 1 : -1);
            if (change == VgaModes::Change::None) {
                continue;
            }
            if (change == VgaModes::Change::Failed) {
                break;
            }
            RasterizerPalette::makePalette(modes->screen().colors, &palette);
            if (!hud.hasFont()) {
                hud.loadFont();
            }
        }
    }
    modes->leave();
    return 0;
}

int
VitralRasterizer::start(int argc, char *argv[]) {
    VitralRasterizerOptions options;
    CommandLineParser parser("vitral_rasterizer", "[options]");
    options.configure(parser);
    const CommandLineParseResult result = parser.parse(argc, argv);
    int exitCode = 0;
    if (CommandLineParser::reportOutcome(parser, result, &exitCode)) {
        return exitCode;
    }
    vga_init();
    VgaModes modes(FALSE);
    int mode;
    int fallback = modes.count() > 0 ? modes.highest() : G320x240x256;
    char *words[1];
    words[0] = (char *)options.getVideoMode().c_str();
    int wordCount = 0;
    if (options.isVideoModeGiven()) {
        wordCount = 1;
    }
    switch (modes.select("vitral_rasterizer", wordCount, words, fallback, &mode)) {
    case VgaModes::Selection::Quit: return 0;
    case VgaModes::Selection::Unknown: return CommandLineParser::EXIT_CODE_USAGE_ERROR;
    case VgaModes::Selection::Chosen: break;
    }
    VitralRasterizer *rasterizer = new VitralRasterizer(&modes);
    if (!rasterizer) {
        return 1;
    }
    int status = rasterizer->run(mode);
    delete rasterizer;
    return status;
}

int
main(int argc, char *argv[]) {
    return VitralRasterizer::start(argc, argv);
}
