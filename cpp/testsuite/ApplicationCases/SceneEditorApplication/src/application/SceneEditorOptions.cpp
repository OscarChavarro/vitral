#include <stdio.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/commandLineOptions/CommandLineParser.h"
#include "application/SceneEditorOptions.h"

const char *const SceneEditorOptions::PROGRAM_NAME = "SceneEditorApplication";
const char *const SceneEditorOptions::DEFAULT_GUI_LANGUAGE = "english";
const char *const SceneEditorOptions::GUI_LANGUAGE_VARIABLE = "SCENE_EDITOR_GUI_LANGUAGE";
const char *const SceneEditorOptions::GUI_LOCALE_VARIABLE = "SCENE_EDITOR_GUI_LOCALE";
const char *const SceneEditorOptions::DEFAULT_TANGIBLE_SERVER_URL = "ws://127.0.0.1:8090/v1/values";

const CommandLineChoice SceneEditorOptions::GPU_RAYTRACING_METHODS[] = {
    {"auto", GPU_RAYTRACING_AUTO, "rtx when a device offers it, gpu-compute otherwise"},
    {"rtx", GPU_RAYTRACING_HARDWARE, "Hardware ray tracing"},
    {"gpu-compute", GPU_RAYTRACING_COMPUTE, "Compute shaders over a software hierarchy"}
};

SceneEditorOptions::SceneEditorOptions(int features):
    CommandLineOptionGroup("scene-editor", "Scene Editor options"),
    features(features),
    guiLanguage("gui-language", "NAME", "GUI definition of etc/gui to use (english, spanish...); the "
        "SCENE_EDITOR_GUI_LANGUAGE environment variable gives the default.",
        environmentValue(GUI_LANGUAGE_VARIABLE, DEFAULT_GUI_LANGUAGE)),
    guiLocale("gui-locale", "NAME", "C library locale of the GUI texts (by default C.UTF-8, or the locale of the "
        "environment); the SCENE_EDITOR_GUI_LOCALE environment variable gives the default.",
        environmentValue(GUI_LOCALE_VARIABLE, nullptr)),
    tangibleServer("tangible-server", "URL", "Websocket URL of the tangible interface service that the Tools > "
        "Tangible interface client dialog proposes.", DEFAULT_TANGIBLE_SERVER_URL),
    automationService("automation-service", "Start the MCP automation service (JSON-RPC over TCP).", false, false),
    automationPort("automation-port", "N", "TCP port of the MCP automation service.", DEFAULT_AUTOMATION_PORT),
    gpuRaytracingMethod("gpu-raytracing-method", "METHOD", "Who finds the intersections in the "
        "\"GPU: Raytracing\" render mode, which the editors built with Vulkan 1.4 have.", GPU_RAYTRACING_METHODS, GPU_RAYTRACING_METHOD_COUNT,
        GPU_RAYTRACING_AUTO)
{
    automationPort.setRange(1, MAXIMUM_PORT);
    addOption(guiLanguage);
    if ( hasFeature(GUI_LOCALE) ) {
        addOption(guiLocale);
    }
    if ( hasFeature(TANGIBLE_SERVER) ) {
        addOption(tangibleServer);
    }
    if ( hasFeature(AUTOMATION_SERVICE) ) {
        addOption(automationService);
        addOption(automationPort);
    }
    if ( hasFeature(GPU_RAYTRACING) ) {
        addOption(gpuRaytracingMethod);
    }
}

const char *
SceneEditorOptions::environmentValue(const char *variable, const char *fallback) {
    const char *value = getenv(variable);
    return value != nullptr && value[0] != '\0' ? value : fallback;
}

void
SceneEditorOptions::configure(CommandLineParser &parser) {
    parser.setDescription("The VITRAL Scene Editor: creates, imports and edits scenes of solids, lights and cameras, "
        "and renders them in its viewports.");
    parser.enablePrintConfiguration();
    parser.addGroup(*this);
}

const char *
SceneEditorOptions::getProgramName() {
    return PROGRAM_NAME;
}

void
SceneEditorOptions::reportUnknownOption(const char *argument) {
    fprintf(stderr, "%s: error: unknown option '%s'\nTry '%s --help'.\n", PROGRAM_NAME, argument, PROGRAM_NAME);
}

bool
SceneEditorOptions::hasFeature(Feature feature) const {
    return (features & feature) != 0;
}

const java::String &
SceneEditorOptions::getGuiLanguage() const {
    return guiLanguage.getValue();
}

bool
SceneEditorOptions::isGuiLocaleGiven() const {
    return hasFeature(GUI_LOCALE) && guiLocale.hasValue();
}

const java::String &
SceneEditorOptions::getGuiLocale() const {
    return guiLocale.getValue();
}

const java::String &
SceneEditorOptions::getTangibleServerUrl() const {
    return tangibleServer.getValue();
}

bool
SceneEditorOptions::isAutomationServiceRequested() const {
    return hasFeature(AUTOMATION_SERVICE) && automationService.getValue();
}

int
SceneEditorOptions::getAutomationPort() const {
    return automationPort.getValue();
}

SceneEditorOptions::GpuRaytracingMethod
SceneEditorOptions::getGpuRaytracingMethod() const {
    return static_cast<GpuRaytracingMethod>(gpuRaytracingMethod.getValue());
}
