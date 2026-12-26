#include "vsdk/toolkit/media/crt/CrtDisplay.h"

#include "vulkan14/Vulkan14Options.h"

// In the order of the presets of PhosphorModel
const CommandLineChoice Vulkan14Options::PHOSPHORS[] = {
    {"p4", 0, "White"},
    {"p31", 1, "Green"},
    {"p7", 2, "Blue flash with a yellow afterglow, as in the TX-2"},
    {"p1", 3, "Green of the storage tubes"},
    {"p7-gray", 4, "As P7, with a gray and shorter afterglow"}
};
const CommandLineChoice Vulkan14Options::ORDERS[] = {
    {"greedy", BeamOrder::GREEDY, "The shortest jumps"},
    {"given", BeamOrder::GIVEN, "That of the drawing"},
    {"interlaced", BeamOrder::INTERLACED, "One of each eight strokes in each pass"},
    {"twinkle", BeamOrder::TWINKLE, "At random, without a visible flicker"}
};

Vulkan14Options::Vulkan14Options()
    : CommandLineOptionGroup("vulkan14", "Display options"),
      phosphor("phosphor", "NAME", "Phosphor of the screen.", PHOSPHORS, 5, 4),
      order("beam-order", "NAME", "Order of the strokes.", ORDERS, 4, BeamOrder::INTERLACED),
      storage("storage", "A direct view storage tube, as that of the Tektronix 4014.", false, false),
      tube("tube", "Show the glass and the optics of the tube.", true, true),
      spotRate("spot-rate", "Draw at the speed of the TX-2: 100000 spots per second. Large drawings flicker.",
          false, false),
      vsync("vsync", "Wait for the display to present a frame.", true, true),
      capture("capture", "Without a window: draw --frames frames of 1/60 of a second each, write the last "
          "one to FILE (PNG) and exit. The size is that of -geometry.", nullptr),
      frames("frames", "N", "Frames of --capture.", DEFAULT_CAPTURE_FRAMES)
{
    frames.setMinimum(1);
    addOption(phosphor);
    addOption(order);
    addOption(storage);
    addOption(tube);
    addOption(spotRate);
    addOption(vsync);
    addOption(capture);
    addOption(frames);
}

void
Vulkan14Options::applyTo(CrtDisplay &display) const
{
    CrtSettings &settings = display.getSettings();
    settings.setSquareFace(true);
    settings.setPhosphorIndex(phosphor.getValue());
    settings.setBeamOrder(static_cast<BeamOrder::Value>(order.getValue()));
    settings.setSpotRateLimited(spotRate.getValue());
    settings.setPlain(!tube.getValue());
    if ( storage.getValue() ) {
        display.setDisplayModel(DisplayModel::STORAGE);
    }
}
