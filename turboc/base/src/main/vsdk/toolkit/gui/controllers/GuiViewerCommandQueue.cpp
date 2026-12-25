#include "vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.h"

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/gui/controllers/GuiViewerController.h"

GuiViewerCommandQueue::GuiViewerCommandQueue(): pending()
{
}

void
GuiViewerCommandQueue::push(const GuiViewerCommand &command)
{
    pending.add(command);
}

int
GuiViewerCommandQueue::size() const
{
    return (int)pending.size();
}

BOOLEAN
GuiViewerCommandQueue::isEmpty() const
{
    return pending.isEmpty();
}

int
GuiViewerCommandQueue::applyPending(GuiViewerController *controllerRef)
{
    ArrayList<GuiViewerCommand> commands;
    long i;

    if ( pending.isEmpty() ) {
        return 0;
    }
    commands = pending;
    pending.clear();
    for ( i = 0; i < commands.size(); i++ ) {
        commands.get(i).applyTo(controllerRef);
    }
    return (int)commands.size();
}
