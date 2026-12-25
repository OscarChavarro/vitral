#include "vsdk/toolkit/common/commandLineOptions/CommandLineSampleOptions.h"

const CommandLineChoice SampleGeneralOptions::METHODS[] = {
    CommandLineChoice("ray-casting", 0, "One ray per pixel, no shadows"),
    CommandLineChoice("path-tracing", 1, "Monte Carlo path tracing"),
    CommandLineChoice("gauss-seidel", 2, "Radiosity solved by Gauss-Seidel iterations")
};

const CommandLineChoice SampleGeneralOptions::FEATURES[] = {
    CommandLineChoice("lights", 0, "Light sources"),
    CommandLineChoice("shadows", 1, "Shadows"),
    CommandLineChoice("textures", 2, "Textures")
};
