#ifndef __SDF_RENDER_MENU__
#define __SDF_RENDER_MENU__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class ApplicationModel;
class Viewport;

/**
The items of raymarching in the menu of a viewport: the modes, whose commands
are `ViewportSetCommands::IDV_RENDER_MODE_CPU_SDF` and `IDV_RENDER_MODE_GPU_SDF`
(only in the editors with a `GpuSceneRaytracer`), and their methods, and
the regions of the constructive solids. As those of
`GpuRaytracingMenu`, they are not in the popups of `etc/gui` because the
editors of the other ports do not have the modes.
*/
class SdfRenderMenu {
public:
    struct Item {
        java::String label;
        java::String command;
        bool checked;
        bool enabled;
    };

    static java::ArrayList<Item> getItems(ApplicationModel* model,
                                          const Viewport* viewport);

    /**
    Executes the command of a method, or that of the regions
    @param outMessage receives a text to show to the user, or nothing
    @return false if it is another command, or the one of a mode that can be
    selected: then the viewport has to process it
    */
    static bool processCommand(ApplicationModel* model,
                               const java::String& command,
                               java::String& outMessage);

private:
    static java::String getLabel(ApplicationModel* model, const char* messageId,
                                 const char* fallback);
    SdfRenderMenu() {}
};

#endif
