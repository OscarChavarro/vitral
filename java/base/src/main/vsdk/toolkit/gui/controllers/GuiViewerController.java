package vsdk.toolkit.gui.controllers;

/**
The commands a host application sends to a viewer about the elements of the
file the viewer shows: when the user selects an element in a view of the host
(a tree of the structure of the file, a view of its bytes), the host tells the
viewer, which may highlight it, describe it and center its camera on it.

Every method does nothing by default, so a host may send any command to any
viewer, and a viewer overrides only the commands it understands. It is an
interface with default methods, so a viewer that already extends a class
(such as a `JPanel`) can implement it; in TypeScript, whose interfaces cannot
carry bodies, it is an abstract class that viewers extend.

Elements are named by paths of segments separated by dots, from the root of
the file to the element, with the index of an element of an array between
brackets, such as `"md2.triangles.triangle[66]"`. The first segment is the
format of the file. Each viewer documents the paths it understands, and
ignores the others.

A host may send commands before the viewer has loaded its file: the viewer
keeps the last one and applies it when the file is loaded. A host in another
process sends the same commands as `GuiViewerCommand` lines.

What the user asks for inside the viewer goes the other way, to the
`GuiViewerListener` of the host.
*/
public interface GuiViewerController
{
    /**
    @param elementName the path of the element the user selected, such as
    `"md2.glCommands.glCommand[5]"`
    @param type the type of the element as the host knows it, such as
    `"Md2GlCommand"` or `"int[][]"`
    */
    default void selectElement(String elementName, String type)
    {
    }

    /** The user selected nothing, or the whole file. */
    default void unselectAllElements()
    {
    }

    /**
    @param listenerRef where the viewer sends the requests of the user, or null
    for none. A viewer that sends no requests ignores it.
    */
    /// BORROW: `listenerRef`: valid during the call.
    default void setGuiViewerListener(GuiViewerListener listenerRef)
    {
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
