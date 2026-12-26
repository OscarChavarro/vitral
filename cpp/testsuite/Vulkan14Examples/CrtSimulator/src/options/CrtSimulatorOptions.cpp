#include "options/CrtSimulatorOptions.h"
#include "simulation/CrtSimulation.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "vsdk/toolkit/media/crt/CrtSettings.h"
#include "vsdk/toolkit/media/crt/PhosphorModel.h"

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
    vsync("vsync", "Wait for the display to present a frame.", true, true),
    capture("capture", "FILE", "Without a window: draw --frames frames of 1/60 of a second each, write "
        "the last one to FILE (PPM) and exit. The size is that of -geometry.", nullptr),
    frames("frames", "N", "Frames of --capture.", DEFAULT_CAPTURE_FRAMES)
{
    slowFactor.setMinimum(1.0);
    writeSpeed.setMinimum(1e-3);
    refresh.setMinimum(1e-3);
    appelThreads.setMinimum(0);
    frames.setMinimum(1);
    addOption(storage);
    addOption(slow);
    addOption(slowFactor);
    addOption(phosphor);
    addOption(hidden);
    addOption(writeSpeed);
    addOption(refresh);
    addOption(appelThreads);
    addOption(vsync);
    addOption(capture);
    addOption(frames);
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
CrtSimulatorOptions::applyTo(CrtSimulation &simulation) const
{
    CrtSettings &settings = simulation.getDisplay().getSettings();
    if (storage.getValue()) {
        settings.setDisplayModel(DisplayModel::STORAGE);
        settings.setPhosphorIndex(PhosphorModel::STORAGE_TUBE_PRESET);
    }
    if (phosphor.isGiven() || !storage.getValue()) {
        settings.setPhosphorIndex(phosphor.getValue());
    }
    settings.setSlowMotion(slow.getValue());
    settings.setSlowMotionFactor(1.0 / slowFactor.getValue());
    settings.setRefreshWriteSpeed(writeSpeed.getValue());
    settings.setMaxRefreshRate(refresh.getValue());
    simulation.setHiddenLinesShown(hidden.getValue());
    simulation.setAppelThreads(appelThreads.getValue());
}

bool
CrtSimulatorOptions::useVsync() const
{
    return vsync.getValue();
}

bool
CrtSimulatorOptions::isCapture() const
{
    return capture.hasValue();
}

const java::String &
CrtSimulatorOptions::getCaptureFile() const
{
    return capture.getValue();
}

int
CrtSimulatorOptions::getCaptureFrames() const
{
    return frames.getValue();
}
