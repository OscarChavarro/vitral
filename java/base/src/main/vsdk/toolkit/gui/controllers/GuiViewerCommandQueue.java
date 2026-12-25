package vsdk.toolkit.gui.controllers;

import java.util.ArrayList;

/**
The commands for a `GuiViewerController` that arrived from a transport
(`GuiViewerCommandFilePoller`, `SocketGuiViewerCommandReceiver`) and wait
for the thread that draws the viewer, which applies them once per frame with
`applyPending`. A transport may push from its own thread, so the queue is
locked.
*/
public class GuiViewerCommandQueue
{
    private final ArrayList<GuiViewerCommand> pending = new ArrayList<>();

    /** Adds a command after the ones waiting; null is ignored. */
    public synchronized void push(GuiViewerCommand command)
    {
        if ( command != null ) {
            pending.add(command);
        }
    }

    /** The number of commands waiting. */
    public synchronized int size()
    {
        return pending.size();
    }

    public synchronized boolean isEmpty()
    {
        return pending.isEmpty();
    }

    /**
    Applies the commands waiting, in the order they were pushed, and removes
    them. Commands pushed while they are applied wait for the next call.
    @return how many commands were applied
    */
    /// BORROW: `controllerRef`: valid during the call.
    public int applyPending(GuiViewerController controllerRef)
    {
        ArrayList<GuiViewerCommand> commands;

        synchronized ( this ) {
            if ( pending.isEmpty() ) {
                return 0;
            }
            commands = new ArrayList<>(pending);
            pending.clear();
        }
        /// BORROW: element of `commands`; valid in this loop.
        for ( GuiViewerCommand commandRef : commands ) {
            commandRef.applyTo(controllerRef);
        }
        return commands.size();
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
