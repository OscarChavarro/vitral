#ifndef __SCENE_EDITOR_OPTIONS__
#define __SCENE_EDITOR_OPTIONS__

#include "java/lang/String.h"
#include "vsdk/toolkit/common/commandLineOptions/ChoiceOption.h"
#include "vsdk/toolkit/common/commandLineOptions/CommandLineOptionGroup.h"
#include "vsdk/toolkit/common/commandLineOptions/FlagOption.h"
#include "vsdk/toolkit/common/commandLineOptions/IntegerOption.h"
#include "vsdk/toolkit/common/commandLineOptions/StringOption.h"

class CommandLineParser;

/**
The options of the Scene Editor shared by all its variants (Xt, GTK 4, X11
framebuffer and the minimal kernel), so that each feature has the same
option in every variant that offers it. A variant registers only the
features it has (`Feature` flags); its own options (window system options,
video mode, shared memory) are other groups of its `main`.

The environment variables `SCENE_EDITOR_GUI_LANGUAGE` and
`SCENE_EDITOR_GUI_LOCALE` only give the defaults of `--gui-language` and
`--gui-locale`.
*/
class SceneEditorOptions : public CommandLineOptionGroup {
  public:
    /**
    The features that a variant may offer, besides `--gui-language`, which
    every variant has
    */
    enum Feature {
        /// `--gui-locale`: the C library locale of the GUI texts (Xt, GTK)
        GUI_LOCALE = 1,
        /// `--tangible-server`: variants with network
        TANGIBLE_SERVER = 2,
        /// `--automation-service` and `--automation-port`: variants with
        /// the MCP automation service
        AUTOMATION_SERVICE = 4,
        /// `--gpu-raytracing-method`: variants that may be
        /// built with raytracing in the GPU
        GPU_RAYTRACING = 8
    };

    /**
    Who finds the intersections in the GPU: the values of
    `GpuSceneRaytracer::Method`
    */
    enum GpuRaytracingMethod {
        GPU_RAYTRACING_AUTO,
        GPU_RAYTRACING_HARDWARE,
        GPU_RAYTRACING_COMPUTE
    };

  private:
    static const char *const PROGRAM_NAME;
    static const char *const DEFAULT_GUI_LANGUAGE;
    static const char *const GUI_LANGUAGE_VARIABLE;
    static const char *const GUI_LOCALE_VARIABLE;
    static const char *const DEFAULT_TANGIBLE_SERVER_URL;
    static const int DEFAULT_AUTOMATION_PORT = 1234;
    static const int MAXIMUM_PORT = 65535;
    static const int GPU_RAYTRACING_METHOD_COUNT = 3;
    static const CommandLineChoice GPU_RAYTRACING_METHODS[GPU_RAYTRACING_METHOD_COUNT];

    int features;
    StringOption guiLanguage;
    StringOption guiLocale;
    StringOption tangibleServer;
    FlagOption automationService;
    IntegerOption automationPort;
    ChoiceOption gpuRaytracingMethod;

    static const char *environmentValue(const char *variable, const char *fallback);

  public:
    /**
    @param features the `Feature` flags of the variant
    */
    explicit SceneEditorOptions(int features);

    /**
    Declares the command line of the editor on `parser`: this group and
    the description. The variant adds its own groups.
    */
    void configure(CommandLineParser &parser);

    /**
    The name the parser and the messages of every variant use
    */
    static const char *getProgramName();

    /**
    Reports, on the standard error, an argument that no option of the
    editor nor of its window system toolkit takes, as the parser does
    */
    static void reportUnknownOption(const char *argument);

    bool hasFeature(Feature feature) const;

    /**
    The GUI definition of etc/gui to use (`english`, `spanish`...)
    */
    const java::String &getGuiLanguage() const;

    /**
    @return true when `--gui-locale` (or its environment variable) names a
    locale
    */
    bool isGuiLocaleGiven() const;
    const java::String &getGuiLocale() const;

    /**
    The websocket URL of the tangible interface service the editor
    proposes (`ws://127.0.0.1:8090/v1/values` by default)
    */
    const java::String &getTangibleServerUrl() const;

    bool isAutomationServiceRequested() const;
    int getAutomationPort() const;
    GpuRaytracingMethod getGpuRaytracingMethod() const;
};

#endif
