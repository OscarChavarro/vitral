#include "tek4014/Tek4014Options.h"

Tek4014Options::Tek4014Options()
    : CommandLineOptionGroup("tek4014", "Terminal options"),
      highResolution("high-resolution", "Send addresses of 12 bits (4096 x 3120), not of 10 (1024 x 780).", true,
          true),
      bitsPerSecond("bits-per-second", "N", "Draw as slowly as over a serial line of this speed, for example 9600 "
          "(0: without waiting).", 0)
{
    bitsPerSecond.setRange(0, 100000000);
    addOption(highResolution);
    addOption(bitsPerSecond);
}
