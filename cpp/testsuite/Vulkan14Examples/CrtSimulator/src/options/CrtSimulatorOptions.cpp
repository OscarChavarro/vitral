#include "model/CrtSettings.h"
#include "model/PhosphorModel.h"
#include "options/CrtSimulatorOptions.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"

// In the order of the presets of PhosphorModel
const CommandLineChoice CrtSimulatorOptions::PHOSPHORS[] = {
    {"p4", 0, "White"},
    {"p31", 1, "Green"},
    {"p7", 2, "Blue flash with a yellow afterglow"},
    {"p1", 3, "Green of the storage tubes"}
};

CrtSimulatorOptions::CrtSimulatorOptions():
    CommandLineOptionGroup("crtSimulator", "Simulator options"),
    storage("storage", "Start as a direct view storage tube, not as a refresh vector CRT.", false, false),
    slow("slow", "Start in slow motion.", false, false),
    slowFactor("slow-factor", "N", "Slow motion: the simulated time is 1/N of the real one.",
        DEFAULT_SLOW_FACTOR),
    phosphor("phosphor", "NAME", "Phosphor of the screen (with --storage, p1 unless it is given).",
        PHOSPHORS, PHOSPHOR_COUNT, 0),
    hidden("hidden", "Also draw the hidden lines, dashed.", false, false),
    writeSpeed("write-speed", "V", "Writing speed of the refresh display, in half screen heights "
        "per second.", DEFAULT_WRITE_SPEED),
    refresh("refresh", "HZ", "Fastest refresh rate of the display file.", DEFAULT_REFRESH),
    appelThreads("appel-threads", "N", "Threads of Appel's hidden line algorithm (0: one per "
        "processor, 1: serial).", 0),
    vsync("vsync", "Wait for the display to present a frame.", true, true)
{
    slowFactor.setMinimum(1.0);
    writeSpeed.setMinimum(1e-3);
    refresh.setMinimum(1e-3);
    appelThreads.setMinimum(0);
    addOption(storage);
    addOption(slow);
    addOption(slowFactor);
    addOption(phosphor);
    addOption(hidden);
    addOption(writeSpeed);
    addOption(refresh);
    addOption(appelThreads);
    addOption(vsync);
}

void
CrtSimulatorOptions::configure(CommandLineParser &parser)
{
    parser.setDescription("Draws a scene of solids with hidden lines removed on a simulated "
        "vector CRT, with Vulkan 1.4.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

void
CrtSimulatorOptions::applyTo(CrtSettings &settings) const
{
    if (storage.getValue()) {
        settings.displayModel = DisplayModel::STORAGE;
        settings.phosphorIndex = PhosphorModel::STORAGE_TUBE_PRESET;
    }
    if (phosphor.isGiven() || !storage.getValue()) {
        settings.phosphorIndex = phosphor.getValue();
    }
    settings.slowMotion = slow.getValue();
    settings.slowMotionFactor = 1.0 / slowFactor.getValue();
    settings.showHiddenLines = hidden.getValue();
    settings.refreshWriteSpeed = writeSpeed.getValue();
    settings.maxRefreshRate = refresh.getValue();
    settings.appelThreads = appelThreads.getValue();
}

bool
CrtSimulatorOptions::useVsync() const
{
    return vsync.getValue();
}
