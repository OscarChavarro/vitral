#include <cstdio>
#include <GLFW/glfw3.h>

#include "animation/AnimationController.h"
#include "gui/KeyboardInteraction.h"
#include "gui/KeyboardRtControlPrinter.h"
#include "model/RaytracingSettings.h"

bool
KeyboardInteraction::onKeyPressed(int key, bool repeated,
    AnimationController &animationController, RaytracingSettings &settings)
{
    if (key == GLFW_KEY_SPACE) {
        animationController.toggleAnimationState();
        return false;
    }
    if (repeated) {
        return false;
    }
    switch (key) {
    case GLFW_KEY_PERIOD:
        return true;
    case GLFW_KEY_1:
        if (settings.bounces > 0) {
            settings.bounces--;
        }
        break;
    case GLFW_KEY_2:
        if (settings.bounces < settings.bouncesLimit) {
            settings.bounces++;
        }
        break;
    case GLFW_KEY_3:
        settings.beerLambertEnabled = !settings.beerLambertEnabled;
        break;
    case GLFW_KEY_4:
        settings.beerLambertDensity -= 0.02f;
        if (settings.beerLambertDensity < 0.0f) {
            settings.beerLambertDensity = 0.0f;
        }
        break;
    case GLFW_KEY_5:
        settings.beerLambertDensity += 0.02f;
        if (settings.beerLambertDensity > 5.0f) {
            settings.beerLambertDensity = 5.0f;
        }
        break;
    case GLFW_KEY_6:
        settings.beerLambertPreset = (settings.beerLambertPreset + 1) % 4;
        break;
    case GLFW_KEY_7:
        settings.resetBeerLambert();
        break;
    case GLFW_KEY_P:
        settings.parametricGeometry = !settings.parametricGeometry;
        break;
    default:
        return false;
    }
    printState(settings);
    return false;
}

void
KeyboardInteraction::printState(const RaytracingSettings &settings)
{
    KeyboardRtControlPrinter::printRtControlsState(settings.bounces,
        settings.bouncesLimit, settings.beerLambertEnabled,
        settings.beerLambertDensity, settings.beerLambertPreset,
        settings.parametricGeometry);
}

bool
KeyboardInteraction::isReservedKey(int key)
{
    return key == GLFW_KEY_P;
}

void
KeyboardInteraction::printUsage()
{
    printf("Keys: ESC quit, SPACE animate, '.' screenshot, 1/2 bounces, "
           "3 Beer-Lambert on/off, 4/5 density, 6 preset, 7 reset, "
           "P meshes / parametric\n");
}
