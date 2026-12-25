#ifndef __GUI_VIEWER_COMMAND_QUEUE__
#define __GUI_VIEWER_COMMAND_QUEUE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/gui/controllers/GuiViewerCommand.h"

class GuiViewerController;

/**
The commands for a `GuiViewerController` that arrived from a transport
(`GuiViewerCommandFilePoller`) and wait for the code that draws the viewer,
which applies them once per frame with `applyPending`.

C++ port note: Turbo C++ has no threads (and this port no socket receiver),
so the queue is not locked, unlike the Java and C++ ones.
*/
class GuiViewerCommandQueue {
private:
    ArrayList<GuiViewerCommand> pending;

public:
    GuiViewerCommandQueue();

    /** Adds a copy of the command after the ones waiting */
    void push(const GuiViewerCommand &command);

    /** The number of commands waiting */
    int size() const;

    BOOLEAN isEmpty() const;

    /**
    Applies the commands waiting, in the order they were pushed, and removes
    them. Commands pushed while they are applied wait for the next call.
    @return how many commands were applied
    */
    /// BORROW: `controllerRef`: valid during the call; never deleted here.
    int applyPending(GuiViewerController *controllerRef);
};

#endif
