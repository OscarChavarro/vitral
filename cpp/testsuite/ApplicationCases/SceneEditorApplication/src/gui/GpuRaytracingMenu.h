#ifndef __GPU_RAYTRACING_MENU__
#define __GPU_RAYTRACING_MENU__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

class ApplicationModel;
class Viewport;

/**
The items that the menu of a viewport has after its render modes in the
variants with a `GpuSceneRaytracer`: the mode itself and its options. They
are not in the popups of `etc/gui` because the editors of the other ports,
which share them, do not have the mode.
*/
class GpuRaytracingMenu {
public:
    struct Item {
        java::String label;
        java::String command;
        bool checked;
        bool enabled;
    };

    static const char* const COMMAND_POLYGONAL_APPROXIMATION;
    static const char* const COMMAND_METHOD_AUTO;
    static const char* const COMMAND_METHOD_HARDWARE;
    static const char* const COMMAND_METHOD_COMPUTE;

    /**
    @return the items for a viewport, none in an editor without raytracing
    in the GPU. Without a device all of them are disabled, and the first one
    tells the reason.
    */
    static java::ArrayList<Item> getItems(ApplicationModel* model,
                                          const Viewport* viewport);

    /**
    Executes the command of an option, or rejects the one of the mode when
    there is no device.
    @param outMessage receives a text for the status message, or stays empty
    @return false if the command has to be processed as the ones of the
    other render modes
    */
    static bool processCommand(ApplicationModel* model, Viewport* viewport,
                               const java::String& command,
                               java::String& outMessage);

private:
    static java::String getLabel(ApplicationModel* model, const char* messageId,
                                 const char* fallback);
    GpuRaytracingMenu() {}
};

#endif
